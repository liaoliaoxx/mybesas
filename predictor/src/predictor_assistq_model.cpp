#include "el_common.h"
#include "data_manager_module.h"
#include "feedas_defines.h"
#include "feedas_utils.h"
#include "data_prepare.h"
#include "predictor_assistq_model.h"
#include "predictor_api.pb.h"
#include "feedas_ubmonitor.h"
#include "feeduserq_if.pb.h"
#include "ctrx_weight_item.pb.h"
#include "feedas_adv_data.h"
#include "feedas_dict.h"

namespace feed {
namespace feedas {

char ASSISTQ_PARTITION[] = "assistq_partition_dict";

#define CHECK_STATUS(status) \
    do { \
        if (status < 0) { \
            CDEBUG_LOG("model [%s] exit", _model_name.c_str()); \
            return 0; \
        } \
    } while (0)

int PredictorAssistqModel::init(im::gst::GSTransport* gst, bsl::mempool* mempool, 
        const NewSeparateModelConf* model_conf) {
    
    CHECK_STAT_FATAL(model_conf != NULL && mempool != NULL, -1, "model_conf is null or mempool is null");

    _model_conf = model_conf;
    _model_name = _model_conf->model_name().c_str();
    _module_name = _model_conf->module_name().c_str();

    CDEBUG_LOG("ready to init model [%s]", _model_name.c_str());

    CHECK_STAT_FATAL(gst != NULL, -1, "module[%s] gst is NULL!!", _module_name.c_str());
    _channel = new(std::nothrow) im::rpc::GSTRpcChannel(gst, im::GlobalMempool::instance());
    CHECK_STAT_FATAL(_channel != NULL, -1, "models[%s] _channel new failed!!", _model_name.c_str());
    
    SchemaExtractorManager* schema_manager = SchemaExtractorManager::instance();
    _query_condition = schema_manager->find_condition_handler(_model_conf->predict_condition().c_str());
    _ad_condition = schema_manager->find_ad_condition_handler(_model_conf->predict_condition_ad().c_str());
    _pair_reserved_extractor = NULL;

    CHECK_STAT_FATAL(_query_condition != NULL && _ad_condition != NULL, -1,
            "model[%s]'s query_condition[%s] or ad_condition[%s] handler not found",
            _model_name.c_str(), _model_conf->predict_condition().c_str(),
            _model_conf->predict_condition_ad().c_str());

    _request_data = FLAGS_enable_pb3_arena_predictor? nullptr : new(std::nothrow) feed::predictor::api::RequestInnerData;

    if (FLAGS_fix_assistq_for_pcache) {
        _assistq_advlist.clear();
        _adv_list = &_assistq_advlist;
    } else {
        _adv_list = new(std::nothrow) adv_list_t("original_advlist");
        CHECK_STAT_FATAL(FLAGS_enable_pb3_arena_predictor || (_request_data != NULL && _adv_list != NULL), -1,
                "models[%s] _request_data or _adv_list new failed!!", _model_name.c_str());
    }

    _status = g_switches_on(predictor_schema_parallel) ? -1 : 0;
    _model_type = DEFAULT_MODEL;
    _partition_count = 0;
    _succ_num = 0;
    _req_num = 0;
    _assistq_type = 0;
    _antiq_type = 0;
    _vvq_type = 0;
    _model_stage = 0;
    _package_num = 0;
    _package_size = 0;
    _interval = PD()->process_data_conf->predictor_kpi_interval();
    _hit_cache_adv_num = 0;
    _total_adv_num = 0;
    _send_adv_num = 0;
    _succ_adv_num = 0;
    gettimeofday(&update_time, NULL);

    return 0;
}

int PredictorAssistqModel::finalize() {
    clear();
    if (!FLAGS_fix_assistq_for_pcache) {
        if (_adv_list != NULL) {
            delete _adv_list;
            _adv_list = NULL;
        }
    }
    if (!FLAGS_enable_pb3_arena_predictor && _request_data != NULL) {
        delete _request_data;
        _request_data = NULL;
    }
    if (_channel) {
        delete _channel;
        _channel = NULL;
    }
    return 0;
}

void PredictorAssistqHandler::clear() {

    _valid = false;
    _partition = 0;
    if (g_switches_on(fix_assistq_model_controller)) {
        if (_controller) {
            delete _controller;
            _controller = NULL;
        }
    } else {
        _controller = NULL;
    }
    _advlist.clear();
    if (!FLAGS_enable_pb3_arena_predictor) {
        PROTOBUF_CLEAR_PTR(feed::predictor::api::RequestInnerData, _request_data);
        PROTOBUF_CLEAR_PTR(feed::predictor::api::ResponseData, _response_data);
    } else {
        _request_data = nullptr;
        _response_data = nullptr;
    }
}

void PredictorAssistqModel::clear() {
    CDEBUG_LOG("ready to clear model [%s]", _model_name.c_str());
    print_kpi();

    _status = g_switches_on(predictor_schema_parallel) ? -1 : 0;
    _assistq_type = 0;
    _antiq_type = 0;
    _vvq_type = 0;
    _model_stage = 0;
    _package_num = 0;
    _partition_count = 0;
    _model_type = DEFAULT_MODEL;
    _channel->close_channel();

    if (FLAGS_fix_assistq_for_pcache) {
        _assistq_advlist.clear();
        _adv_list = &_assistq_advlist;
    } else {
        if (_adv_list != NULL) {
            _adv_list->clear();
        }
    }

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

    for (int i = 0; i < _assistq_handlers.size(); ++i) {
        if (_assistq_handlers[i]) {
            _assistq_handlers[i]->clear();
        }
    }
    if (!FLAGS_enable_pb3_arena_predictor) {
        PROTOBUF_CLEAR_PTR(feed::predictor::api::RequestInnerData, _request_data);
    } else {
        _request_data = nullptr;
    }
}

bool PredictorAssistqModel::is_need_send() {
    return true;
}

int PredictorAssistqModel::send(im::remix::QueryContext* q_ctx){
    CDEBUG_LOG("PredictorAsssitqModel start send");

    CHECK_STATUS(_status);
    _status = (q_ctx == NULL) ? -1 : 0;
    CHECK_STATUS(_status);

    feed::predictor::api::ApiService_Stub stub(_channel);
    for (int i = 0; i < _assistq_handlers.size(); ++i) {

        if (!_assistq_handlers[i] || !_assistq_handlers[i]->_valid) {
            continue;
        }

        im::rpc::GSTRpcController* controller = NULL;
        if (g_switches_on(fix_assistq_model_controller)) {
            controller = new(std::nothrow)  im::rpc::GSTRpcController;
        } else {
            controller = q_ctx->alloc_rpc_controller();
        }
        CHECK_STAT_FATAL(controller != NULL, -1, "models[%s] controller is NULL!!", _model_name.c_str());

        controller->set_partition(_assistq_handlers[i]->_partition);
        CDEBUG_LOG("model[%s] handlers[%d] set partition[%d]",
                _model_name.c_str(), i, _assistq_handlers[i]->_partition);

        im::gst::GSTController* gst_cntl = controller->get_transport_controller();
        CHECK_STAT_FATAL(gst_cntl != NULL, -1, "models[%s] get_transport_controller failed!!", _model_name.c_str());

        if (FLAGS_qa_distinguish_predictor_playback) {
            uint64_t search_id = _assistq_handlers[i]->_request_data->search_id();
            _assistq_handlers[i]->_request_data->set_search_id(search_id + i);
        }
        CDEBUG_LOG("request_data[%u] %s", i, _assistq_handlers[i]->_request_data->ShortDebugString().c_str());

        ////////// FETE_TRACE_LOG //////////
        if (FLAGS_qa_fete_trace) {
            print_fete_trace_log(TD(q_ctx).aspreq_data.qid_64, (_model_name + "_" + std::to_string(i)).c_str(), 
                    FETE_TRACE_REQUEST, _assistq_handlers[i]->_request_data);
        }
        ////////// FETE_TRACE_LOG //////////

        if (g_switches_on(elastic_framework)
                && g_switches_on(enable_elastic_framework_on_predictor)
                && TD(q_ctx).elastic_manager.elastic_id()) {
            set_remain_time(_channel);
        }
        stub.inference(controller, _assistq_handlers[i]->_request_data, _assistq_handlers[i]->_response_data, NULL);
        _send_adv_num += _assistq_handlers[i]->_request_data->pair_items_size();
        _assistq_handlers[i]->_controller = controller;

        auto* handler = gst_cntl->handler();
        if (handler && _model_name.c_str()) {
            handler->set_sub_service_name(_model_name.c_str());
        }
    }

    return 0;
}

int PredictorAssistqModel::parse_response_data_from_cache(im::remix::QueryContext* q_ctx) {
    if (_qdiff_mode) {
        // qdiff模式下, 不再解析从cache把q值到adv中, 直接使用观星返回的结果
        CDEBUG_LOG("model[%s] is in qdiff mode, skip parse_response_data_from_cache", _model_name.c_str());
        return 0;
    }
    CDEBUG_LOG("ready to parse_response from cache, model [%s]", _model_name.c_str());
    ThreadData& td = TD(q_ctx);
    std::map<uint64_t, redis::PredictorCacheAdvItem*> *model_level_map = nullptr;
    if (td.pcache_info.predictor_cache_read_map.find(_phase_name) != td.pcache_info.predictor_cache_read_map.end()) {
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
                CDEBUG_LOG("adv[%lu] parse cached qvalue[%f]", adv->com_idea_id, quality->q());
                if (quality->q_error_no() != 0) {
                    CWARNING_LOG("failed to parse quality[%s], err[%d]",
                            quality->q_name().c_str(), quality->q_error_no());
                    continue;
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

                parse_adv_response(q_ctx, *quality, *it, true);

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

int PredictorAssistqModel::recv(im::remix::QueryContext* q_ctx, model_time& mt) {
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

int PredictorAssistqModel::handle_response(im::remix::QueryContext* q_ctx, model_time& mt) {
    CHECK_STAT(nullptr != q_ctx, -1, "q_ctx nullptr");
    // 打点predictor cache命中率, 并避免adv_list为空时CHECK_STATUS(_status)返回
    if (g_switches_on(add_predictor_cache_hit_rate_in_notice)) {
        mt.hit_cache_adv_num = _hit_cache_adv_num;
        mt.total_adv_num = _total_adv_num;
    }
    // 先解析命中了predictor cache的部分, 然后在处理没命中的
    if (TD(q_ctx).pcache_info.update_predictor_cache_redis && _use_predictor_cache &&  _hit_cache_adv_num != 0) {
        CHECK_STAT(parse_response_data_from_cache(q_ctx) == 0, -1, "parse response data from cache failed !!");
    }
    CHECK_STATUS(_status);
    CHECK_STAT(nullptr != q_ctx, -1, "q_ctx nullptr");
    int ret = 0;
    int assistq_model_num = 0;
    for (int i = 0; i < _assistq_handlers.size(); ++i) {
        PredictorAssistqHandler* handler = _assistq_handlers[i].get();

        if (!handler){
            break;
        }

        if (!handler->_valid) {
            assistq_model_num += handler->_advlist.size();
            continue;
        }

        if (g_switches_on(add_predictor_rpc_details_in_notice)) {
            mt.remote_sides.emplace_back(handler->_controller->get_downstream_peer_ip());
            mt.talk_succ.emplace_back(!handler->_controller->Failed());
        }

        if (handler->_controller->Failed()) {
            if (g_switches_on(qa_enhance_predictor_talk_info)) {
                CWARNING_LOG("failed to get response model[%s] idx[%d], q_downstream_ip[%s], msg[%s]", 
                    _model_name.c_str(), i, handler->_controller->get_downstream_peer_ip(),
                    handler->_controller->ErrorText().c_str());
            } else {
                CWARNING_LOG("failed to get response model[%s] idx[%d]", _model_name.c_str(), i);
            }
            ret = -1;
            assistq_model_num += handler->_advlist.size();
            continue;
        }
       
        if (g_switches_on(predictor_mri)) {
            parse_mri_trace_data(handler->_response_data, q_ctx);
        }

        if (handler->_response_data->results_size() != handler->_advlist.size()) {
            CWARNING_LOG("%s check results_size failed !! results_size%d but check_size%d",
                    _model_name.c_str(), handler->_response_data->results_size(), handler->_advlist.size());
            ret = -1;
            assistq_model_num += handler->_advlist.size();
            continue;
        }

        CDEBUG_LOG("response_data[%u] %s", i, handler->_response_data->ShortDebugString().c_str());

        ////////// FETE_TRACE_LOG //////////
        if (FLAGS_qa_fete_trace) {
            print_fete_trace_log(TD(q_ctx).aspreq_data.qid_64, (_model_name + "_" + std::to_string(i)).c_str(), 
                    FETE_TRACE_RESPONSE, handler->_response_data);
        }
        ////////// FETE_TRACE_LOG //////////
        
        int r_idx = 0;
        for (adv_list_t::iterator it = handler->_advlist.begin();
                it != handler->_advlist.end(); ++r_idx, ++it) {
            if (handler->_response_data->results(r_idx).instance_error_no() != 0) {
                CWARNING_LOG("[%s] predictor instance error, err[%d]",
                        _model_name.c_str(), handler->_response_data->results(r_idx).instance_error_no());
                ++assistq_model_num;
                continue;
            }
            
            if (TD(q_ctx).pcache_info.update_predictor_cache_redis && _use_predictor_cache) {
                CDEBUG_LOG("model[%s] add adv[com_idea_id=%lu] to _p_cache_map",
                        _model_name.c_str(), (*it)->com_idea_id);
                _p_cache_map[(*it)->com_idea_id] =
                        handler->_response_data->mutable_results(r_idx)->mutable_instance_results();
            }

            ++_succ_adv_num;
            size_t quality_size = handler->_response_data->results(r_idx).instance_results_size();
            for (int q_idx = 0; q_idx < quality_size; ++q_idx) {
                const feed::predictor::api::ResQuality& quality =
                    handler->_response_data->results(r_idx).instance_results(q_idx);

                if (quality.q_error_no() != 0) {
                    CWARNING_LOG("failed to parse quality[%s], err[%d]",
                            quality.q_name().c_str(), quality.q_error_no());
                    continue;
                }
                parse_adv_response(q_ctx, quality, *it, assistq_model_num);
            }
            ++assistq_model_num;
        }
        ++_succ_num;
    }

    CHECK_STAT(ret == 0, -1, "get_response failed !!");
    TD(q_ctx).predictor_status[_model_name] = MODEL_REQUEST_SUCCESS;
    return 0;
}

void PredictorAssistqModel::parse_adv_response(im::remix::QueryContext* q_ctx,
        const feed::predictor::api::ResQuality& quality, advt_data_t* adv, int idx, bool is_cached_adv) {
    if (!is_cached_adv) {
        ubmonitor::monitor_record_q(q_ctx, adv, quality.q_name().c_str(),
                (uint32_t) (quality.q() * Q_FACTOR), _adv_list->size());
    }

    if (g_switches_on(enable_bes_antiq_seek)) {
        if (g_switches_on(enable_bes_vvq_seek) && (_assistq_type >= ASSISTQ_VALUE_SIZE) && 
            (_antiq_type >= ANTIQ_VALUE_SIZE) && (_vvq_type >= VVQ_VALUE_SIZE)) {
            CFATAL_LOG("model[%s]'s assistq_type[%u]/[%u] and antiq_type[%u]/[%u] and vvq_type[%u]/[%u] out of range",
                _model_name.c_str(), _assistq_type, ASSISTQ_VALUE_SIZE, _assistq_type, ANTIQ_VALUE_SIZE, 
                _vvq_type, VVQ_VALUE_SIZE);
            return;
        } else if ((_assistq_type >= ASSISTQ_VALUE_SIZE) && (_antiq_type >= ANTIQ_VALUE_SIZE)) {
            CFATAL_LOG("model[%s]'s assistq_type[%u]/[%u] and antiq_type[%u]/[%u] out of range",
                _model_name.c_str(), _assistq_type, ASSISTQ_VALUE_SIZE, _assistq_type, ANTIQ_VALUE_SIZE);
            return;
        }
        int32_t assistq_req_tag = adv->assistq_req_tag_modelid;
        int32_t assistq_resp_tag = adv->assistq_resp_tag;
        CDEBUG_LOG("besassistq parse response start:userid[%d]; assistq_req_tag:[%d]; assistq_resp_tag[%d]", 
                        adv->user_id, assistq_req_tag, assistq_resp_tag);
        // 存在assitq请求, 且未赋返回q值 -> 赋予助攻Q
        if ((assistq_req_tag & ASSISTQ_REQ_TAG_ASSISTQ) 
                && !(assistq_resp_tag & ASSISTQ_REQ_TAG_ASSISTQ)) {
            adv->assistq_value[_assistq_type].valid = true;
            adv->assistq_value[_assistq_type].qvalue = (uint32_t) (quality.q() * Q_FACTOR);
            // 保存至bes_assistq字段
            adv->bes_assistq = adv->assistq_value[_assistq_type].qvalue;
            CDEBUG_LOG("userid[%u]_adv[%lu] set assistq[%u] with value[%u]",
                            adv->user_id, adv->winfo_id, _assistq_type, adv->assistq_value[_assistq_type].qvalue);
            uint32_t cur_modelid = adv->assistq_value[_assistq_type].model_id;
            // 返回值从modelid打平到ad维度
            if (g_switches_on(enable_modelid_request)) {
                if (!g_switches_on(enable_bes_assistq_dedup_subkey)) {
                    ThreadData& cur_td = TD(q_ctx);
                    if (cur_td.modelid2advlist.find(cur_modelid) != cur_td.modelid2advlist.end()) {
                        vector<advt_data_t*>& advlist = cur_td.modelid2advlist[cur_modelid];
                        CDEBUG_LOG("modelid=[%u] is found, adv size=[%u]", cur_modelid, advlist.size());
                        for (std::vector<advt_data_t*>::iterator iter = advlist.begin(); iter != advlist.end(); ++iter) {
                            advt_data_t* cur_adv = *iter; 
                            if (cur_adv) {
                                cur_adv->assistq_value[_assistq_type].valid = true;
                                cur_adv->assistq_value[_assistq_type].qvalue = adv->assistq_value[_assistq_type].qvalue;
                                cur_adv->bes_assistq = adv->bes_assistq;
                                CDEBUG_LOG("modelid[%u], assistq value of userid[%u]_adv[%lu]: [%u]; bes_assistq[%u]", 
                                                cur_modelid, cur_adv->user_id, cur_adv->unit_id, 
                                                cur_adv->assistq_value[_assistq_type].qvalue, cur_adv->bes_assistq);
                                // 赋予助攻q返回标志位
                                cur_adv->assistq_resp_tag |= ASSISTQ_REQ_TAG_ASSISTQ;
                            }
                        }
                    }      
                // 支持subkey去重, 打平至dedupkey维度
                } else {
                    std::string subkey_value = get_subkey_value(adv, ASSISTQ_REQ_TAG_ASSISTQ);
                    CDEBUG_LOG("response assistq modelid:[%d], subkey_value:[%s]", cur_modelid, subkey_value.c_str());
                    std::string dedup_key = std::to_string(cur_modelid) + "_" + subkey_value;
                    ThreadData& cur_td = TD(q_ctx);
                    if (cur_td.modelid_subkey2advlist.find(dedup_key) != cur_td.modelid_subkey2advlist.end()) {
                        vector<advt_data_t*>& advlist = cur_td.modelid_subkey2advlist[dedup_key];
                        CDEBUG_LOG("dedup_key=[%s] is found, adv size=[%u]", dedup_key.c_str(), advlist.size());
                        for (std::vector<advt_data_t*>::iterator iter = advlist.begin(); iter != advlist.end(); ++iter) {
                            advt_data_t* cur_adv = *iter;
                            if (cur_adv) {
                                cur_adv->assistq_value[_assistq_type].valid = true;
                                cur_adv->assistq_value[_assistq_type].qvalue = adv->assistq_value[_assistq_type].qvalue;
                                cur_adv->bes_assistq = adv->bes_assistq;
                                CDEBUG_LOG("dedup_key[%s], assistq value of userid[%u]_adv[%lu]: [%u]; bes_assistq[%u]", 
                                                dedup_key.c_str(), cur_adv->user_id, cur_adv->unit_id, 
                                                cur_adv->assistq_value[_assistq_type].qvalue, cur_adv->bes_assistq);
                                // 赋予助攻q返回标志位
                                cur_adv->assistq_resp_tag |= ASSISTQ_REQ_TAG_ASSISTQ;
                            }
                        }
                    }
                }
            }
        // 存在antiq请求, 且未赋返回q值 -> 赋予antiQ
        } else if((assistq_req_tag & ASSISTQ_REQ_TAG_ANTIQ) 
                && !(assistq_resp_tag & ASSISTQ_REQ_TAG_ANTIQ)) {
            adv->antiq_value[_antiq_type].valid = true;
            adv->antiq_value[_antiq_type].qvalue = (uint32_t) (quality.q() * Q_FACTOR);
            // 保存至bes_antiq字段
            adv->bes_antiq = adv->antiq_value[_antiq_type].qvalue;
            CDEBUG_LOG("userid[%u]_adv[%lu] set antiq[%u] with value[%u]",
                            adv->user_id, adv->winfo_id, _antiq_type, adv->antiq_value[_antiq_type].qvalue);
            uint32_t cur_modelid = adv->antiq_value[_antiq_type].model_id;
            // 返回值从modelid打平到ad维度
            if (g_switches_on(enable_modelid_request)) {
                if (!g_switches_on(enable_bes_assistq_dedup_subkey)) {
                    ThreadData& cur_td = TD(q_ctx);
                    if (cur_td.modelid2advlist.find(cur_modelid) != cur_td.modelid2advlist.end()) {
                        vector<advt_data_t*>& advlist = cur_td.modelid2advlist[cur_modelid];
                        CDEBUG_LOG("antiq modelid=[%u] is found, adv size=[%u]", cur_modelid, advlist.size());
                        for (std::vector<advt_data_t*>::iterator iter = advlist.begin(); iter != advlist.end(); ++iter) {
                            advt_data_t* cur_adv = *iter; 
                            if (cur_adv) {
                                cur_adv->antiq_value[_antiq_type].valid = true;
                                cur_adv->antiq_value[_antiq_type].qvalue = adv->antiq_value[_antiq_type].qvalue;
                                cur_adv->bes_antiq = adv->bes_antiq;
                                CDEBUG_LOG("antiq modelid[%u], antiq value of userid[%u]_adv[%lu]: [%u]; bes_antiq[%u]", 
                                                cur_modelid, cur_adv->user_id, cur_adv->unit_id, 
                                                cur_adv->antiq_value[_antiq_type].qvalue, cur_adv->bes_antiq);
                                // 赋予作弊Q返回标志位
                                cur_adv->assistq_resp_tag |= ASSISTQ_REQ_TAG_ANTIQ;
                            }
                        }
                    }
                // 支持subkey去重, 打平至dedupkey维度
                } else {
                    std::string subkey_value = get_subkey_value(adv, ASSISTQ_REQ_TAG_ANTIQ);
                    CDEBUG_LOG("response antiq modelid:[%d], subkey_value:[%s]", cur_modelid, subkey_value.c_str());
                    std::string dedup_key = std::to_string(cur_modelid) + "_" + subkey_value;
                    ThreadData& cur_td = TD(q_ctx);
                    if (cur_td.modelid_subkey2advlist.find(dedup_key) != cur_td.modelid_subkey2advlist.end()) {
                        vector<advt_data_t*>& advlist = cur_td.modelid_subkey2advlist[dedup_key];
                        CDEBUG_LOG("antiq dedup_key=[%s] is found, adv size=[%u]", dedup_key.c_str(), advlist.size());
                        for (std::vector<advt_data_t*>::iterator iter = advlist.begin(); iter != advlist.end(); ++iter) {
                            advt_data_t* cur_adv = *iter;
                            if (cur_adv) {
                                cur_adv->antiq_value[_antiq_type].valid = true;
                                cur_adv->antiq_value[_antiq_type].qvalue = adv->antiq_value[_antiq_type].qvalue;
                                cur_adv->bes_antiq = adv->bes_antiq;
                                CDEBUG_LOG("antiq dedup_key[%s], antiq value of userid[%u]_adv[%lu]: [%u]; bes_antiq[%u]", 
                                                dedup_key.c_str(), cur_adv->user_id, cur_adv->unit_id, 
                                                cur_adv->antiq_value[_antiq_type].qvalue, cur_adv->bes_antiq);
                                // 赋予作弊Q返回标志位
                                cur_adv->assistq_resp_tag |= ASSISTQ_REQ_TAG_ANTIQ;
                            }
                        }
                    }
                }
            }
        // 存在vvq请求，且未赋予返回q值 -> 赋予vvQ
        } else if (g_switches_on(enable_bes_vvq_seek) && 
                (assistq_req_tag & ASSISTQ_REQ_TAG_VVQ) && 
                !(assistq_resp_tag & ASSISTQ_REQ_TAG_VVQ)) {
            adv->vvq_value[_vvq_type].valid = true;
            adv->vvq_value[_vvq_type].qvalue = (uint32_t) (quality.q() * Q_FACTOR);
            // 保存至bes_vvq字段
            adv->bes_vvq = adv->vvq_value[_vvq_type].qvalue;
            CDEBUG_LOG("userid[%u]_adv[%lu] set vvq[%u] with value[%u]",
                            adv->user_id, adv->winfo_id, _vvq_type, adv->vvq_value[_vvq_type].qvalue);
            uint32_t cur_modelid = adv->vvq_value[_vvq_type].model_id;
            // 返回值从modelid打平到ad维度
            if (g_switches_on(enable_modelid_request)) {
                if (!g_switches_on(enable_bes_assistq_dedup_subkey)) {
                    ThreadData& cur_td = TD(q_ctx);
                    if (cur_td.modelid2advlist.find(cur_modelid) != cur_td.modelid2advlist.end()) {
                        vector<advt_data_t*>& advlist = cur_td.modelid2advlist[cur_modelid];
                        CDEBUG_LOG("vvq modelid=[%u] is found, adv size=[%u]", cur_modelid, advlist.size());
                        for (std::vector<advt_data_t*>::iterator iter = advlist.begin(); iter != advlist.end(); ++iter) {
                            advt_data_t* cur_adv = *iter; 
                            if (cur_adv) {
                                cur_adv->vvq_value[_vvq_type].valid = true;
                                cur_adv->vvq_value[_vvq_type].qvalue = adv->vvq_value[_vvq_type].qvalue;
                                cur_adv->bes_vvq = adv->bes_vvq;
                                CDEBUG_LOG("vvq modelid[%u], vvq value of userid[%u]_adv[%lu]: [%u]; bes_vvq[%u]", 
                                                cur_modelid, cur_adv->user_id, cur_adv->unit_id, 
                                                cur_adv->vvq_value[_vvq_type].qvalue, cur_adv->bes_vvq);
                                // 赋予质量分Q返回标志位
                                cur_adv->assistq_resp_tag |= ASSISTQ_REQ_TAG_VVQ;
                            }
                        }
                    }
                // 支持subkey去重, 打平至dedupkey维度
                } else {
                    std::string subkey_value = get_subkey_value(adv, ASSISTQ_REQ_TAG_VVQ);
                    CDEBUG_LOG("response vvq modelid:[%d], subkey_value:[%s]", cur_modelid, subkey_value.c_str());
                    std::string dedup_key = std::to_string(cur_modelid) + "_" + subkey_value;
                    ThreadData& cur_td = TD(q_ctx);
                    if (cur_td.modelid_subkey2advlist.find(dedup_key) != cur_td.modelid_subkey2advlist.end()) {
                        vector<advt_data_t*>& advlist = cur_td.modelid_subkey2advlist[dedup_key];
                        CDEBUG_LOG("vvq dedup_key=[%s] is found, adv size=[%u]", dedup_key.c_str(), advlist.size());
                        for (std::vector<advt_data_t*>::iterator iter = advlist.begin(); iter != advlist.end(); ++iter) {
                            advt_data_t* cur_adv = *iter;
                            if (cur_adv) {
                                cur_adv->vvq_value[_vvq_type].valid = true;
                                cur_adv->vvq_value[_vvq_type].qvalue = adv->vvq_value[_vvq_type].qvalue;
                                cur_adv->bes_vvq = adv->bes_vvq;
                                CDEBUG_LOG("vvq dedup_key[%s], vvq value of userid[%u]_adv[%lu]: [%u]; bes_vvq[%u]", 
                                                dedup_key.c_str(), cur_adv->user_id, cur_adv->unit_id, 
                                                cur_adv->vvq_value[_vvq_type].qvalue, cur_adv->bes_vvq);
                                // 赋予质量分Q返回标志位
                                cur_adv->assistq_resp_tag |= ASSISTQ_REQ_TAG_VVQ;
                            }
                        }
                    }
                }
            }
        }
    } else {
        if (_assistq_type >= ASSISTQ_VALUE_SIZE) {
            CFATAL_LOG("model[%s]'s assistq_type[%u] out of range[%u]",
                    _model_name.c_str(), _assistq_type, ASSISTQ_VALUE_SIZE);
            return;
        }

        adv->assistq_value[_assistq_type].valid = true;
        adv->assistq_value[_assistq_type].qvalue = (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("adv[%lu] set assistq[%u] with value[%u]",
            adv->winfo_id, _assistq_type, adv->assistq_value[_assistq_type].qvalue);

        uint32_t cur_modelid = adv->assistq_value[_assistq_type].model_id;
        if (_model_stage == USER_EMBEDDING_STAGE) {
            if (g_switches_on(enable_assistq_on_user_embedding)) {
                ThreadData& td = TD(q_ctx);
                if(td.model_id_info.find(cur_modelid) == td.model_id_info.end()) {
                    besFullAssistq assistq_item = besFullAssistq(cur_modelid);
                    assistq_item.model_id = adv->assistq_value[_assistq_type].model_id;
                    assistq_item.valid = adv->assistq_value[_assistq_type].valid;
                    assistq_item.qvalue = adv->assistq_value[_assistq_type].qvalue;
                    assistq_item.assistq_type = _assistq_type;
                    td.model_id_info[cur_modelid] = assistq_item;
                    CDEBUG_LOG("user_embedding model_id[%u] qvalue[%u] assistq_type[%u]", 
                            assistq_item.model_id, assistq_item.qvalue, assistq_item.assistq_type);
                }
            }
        } else {
            if (g_switches_on(enable_modelid_request)) {
                ThreadData& cur_td = TD(q_ctx);
                if (cur_td.modelid2advlist.find(cur_modelid) != cur_td.modelid2advlist.end()) {
                    vector<advt_data_t*>& advlist = cur_td.modelid2advlist[cur_modelid];
                    CDEBUG_LOG("modelid=[%u] is found, adv size=[%u]", cur_modelid, advlist.size());
                    for (std::vector<advt_data_t*>::iterator iter = advlist.begin(); iter != advlist.end(); ++iter) {
                        advt_data_t* cur_adv = *iter; 
                        cur_adv->assistq_value[_assistq_type].valid = true;
                        cur_adv->assistq_value[_assistq_type].qvalue = adv->assistq_value[_assistq_type].qvalue;
                        CDEBUG_LOG("modelid=[%u] is found, assistq value of adv[%lu] is [%u]", cur_modelid, 
                                                    cur_adv->unit_id, cur_adv->assistq_value[_assistq_type].qvalue);
                    }
                }
            }
        }

        if (g_switches_on(allow_assistq_both_stage)) {
            ThreadData& td = TD(q_ctx);
            if (_model_stage == USER_EMBEDDING_STAGE) {
                besFullAssistq assistq_item = besFullAssistq(adv->assistq_value[_assistq_type].model_id);
                assistq_item.model_id = adv->assistq_value[_assistq_type].model_id;
                assistq_item.valid = adv->assistq_value[_assistq_type].valid;
                assistq_item.qvalue = adv->assistq_value[_assistq_type].qvalue;
                assistq_item.assistq_type = _assistq_type;
                td.bes_full_assistq.emplace_back(assistq_item);
                CDEBUG_LOG("user_embedding model_id[%u] qvalue[%u] assistq_type[%u]", assistq_item.model_id, 
                    assistq_item.qvalue, assistq_item.assistq_type);
            }
        } else if (g_switches_on(bes_new_pv_assistq)) {
            ThreadData& td = TD(q_ctx);
            CDEBUG_LOG("adv qvalue to bes_full_assistq qvalue");
            td.bes_full_assistq[idx].model_id = adv->assistq_value[_assistq_type].model_id;
            td.bes_full_assistq[idx].valid = adv->assistq_value[_assistq_type].valid;
            td.bes_full_assistq[idx].qvalue = adv->assistq_value[_assistq_type].qvalue;
            td.bes_full_assistq[idx].assistq_type = _assistq_type;
            CDEBUG_LOG("model_id[%u], qvalue[%u], assistq_type[%u]", td.bes_full_assistq[idx].model_id, td.bes_full_assistq[idx].qvalue, td.bes_full_assistq[idx].assistq_type);
        }
    }
}

int PredictorAssistqModel::make_pair_schema_value_single(
        im::remix::QueryContext* q_ctx, PredictorAssistqHandler* handler) {
    CDEBUG_LOG("ready to make_pair_schema_value model [%s]", _model_name.c_str());

    if (handler->_advlist.size() == 0) {
        return 0;
    }

    handler->_request_data->CopyFrom(*_request_data);
    for (adv_list_t::iterator it = handler->_advlist.begin(); it != handler->_advlist.end(); ++it) {
        (*it)->cur_assistq_type = _assistq_type;
        if (g_switches_on(enable_bes_antiq_seek)) {
            (*it)->cur_antiq_type = _antiq_type;
            CDEBUG_LOG("cur_assistq_type:[%d], cur_antiq_type[%d]", _assistq_type, _antiq_type);
        }
        if (g_switches_on(enable_bes_vvq_seek)) {
            (*it)->cur_vvq_type = _vvq_type;
            CDEBUG_LOG("cur_vvq_type[%d]", _vvq_type);
        }

        feed::predictor::api::ReqInnerPairLevel* req_pair = handler->_request_data->add_pair_items();
        CHECK_STAT_FATAL(req_pair != NULL, -1, "faied to add ReqPairLevel item");
        size_t schema_size = _pair_extractors.size();
        for (size_t s_idx = 0; s_idx < schema_size; ++s_idx) {
            const char* schema_value = _pair_extractors[s_idx].extractor(q_ctx, *it);
            CHECK_STAT_FATAL(schema_value != NULL, -1, "extract query-schema[%s] failed", 
                    _pair_extractors[s_idx].schema_name);
            req_pair->add_values(schema_value);
        }
        CDEBUG_LOG("adv[%lu] type[%d] %s", (*it)->unit_id, _assistq_type, req_pair->ShortDebugString().c_str());
        if (g_switches_on(enable_bes_antiq_seek)) {
            CDEBUG_LOG("adv[%lu] antiq type[%d] %s", (*it)->unit_id, _antiq_type, 
                                req_pair->ShortDebugString().c_str());
        }
        if (g_switches_on(enable_bes_vvq_seek)) {
            CDEBUG_LOG("adv[%lu] vvq type[%d] %s", (*it)->unit_id, _vvq_type, 
                                req_pair->ShortDebugString().c_str());
        }

        // pair_reserved
        if (_pair_reserved_extractor != NULL) {
            std::string pair_reserved_value;
            uint32_t str_size = 0;
            CDEBUG_LOG("make_pair_schema_key(): pair_reserved_extractor is running...");
            uint32_t ret = _pair_reserved_extractor(q_ctx, *it, pair_reserved_value, str_size);
            CDEBUG_LOG("make_pair_schema_key(): pair_reserved_value length[%u] ret[%u]", str_size, ret);
            if (0 == ret) {
                req_pair->set_reserved((void*)(pair_reserved_value.data()), str_size);
                CDEBUG_LOG("make_pair_schema_key(): pair_reserved_value length[%u]", 
                        str_size);
            } else {
                CDEBUG_LOG("make_pair_schema_key(): extract pair_reserved_schema failed");
            }
        }
    }
    handler->_valid = true;
    ++_req_num;
    return 0;
}

int PredictorAssistqModel::make_pair_schema_value_single(
        im::remix::QueryContext* q_ctx, adv_list_t* advlist, PredictorAssistqHandler* handler) {
    CDEBUG_LOG("ready to make_pair_schema_value_single model [%s]", _model_name.c_str());

    handler->_request_data->CopyFrom(*_request_data);
    for (adv_list_t::iterator it = advlist->begin(); it != advlist->end(); ++it) {
        handler->_advlist.insert_adv(*it);
        (*it)->cur_assistq_type = _assistq_type;
        if (g_switches_on(enable_bes_antiq_seek)) {
            (*it)->cur_antiq_type = _antiq_type;
            CDEBUG_LOG("cur_assistq_type:[%d], cur_antiq_type[%d]", _assistq_type, _antiq_type);
        }
        if (g_switches_on(enable_bes_vvq_seek)) {
            (*it)->cur_vvq_type = _vvq_type;
            CDEBUG_LOG("cur_vvq_type[%d]",  _vvq_type);
        }

        feed::predictor::api::ReqInnerPairLevel* req_pair = handler->_request_data->add_pair_items();
        CHECK_STAT_FATAL(req_pair != NULL, -1, "faied to add ReqPairLevel item");

        size_t schema_size = _pair_extractors.size();
        for (size_t s_idx = 0; s_idx < schema_size; ++s_idx) {
            const char* schema_value = _pair_extractors[s_idx].extractor(q_ctx, *it);
            CHECK_STAT_FATAL(schema_value != NULL, -1, "extract query-schema[%s] failed",
                    _pair_extractors[s_idx].schema_name);
            req_pair->add_values(schema_value);
        }
        CDEBUG_LOG("adv[%lu] type[%d] %s", (*it)->unit_id, _assistq_type, req_pair->ShortDebugString().c_str());
        if (g_switches_on(enable_bes_antiq_seek)) {
            CDEBUG_LOG("adv[%lu] antiq type[%d] %s", (*it)->unit_id, _antiq_type, 
                                req_pair->ShortDebugString().c_str());
        }
        if (g_switches_on(enable_bes_vvq_seek)) {
            CDEBUG_LOG("adv[%lu] vvq type[%d] %s", (*it)->unit_id, _vvq_type, 
                                req_pair->ShortDebugString().c_str());
        }

        // pair_reserved
        if (_pair_reserved_extractor) {
            std::string pair_reserved_value;
            uint32_t str_size = 0;
            CDEBUG_LOG("make_pair_schema_key(): pair_reserved_extractor is running...");
            uint32_t ret = _pair_reserved_extractor(q_ctx, *it, pair_reserved_value, str_size);
            CDEBUG_LOG("make_pair_schema_key(): pair_reserved_value length[%u] ret[%u]", str_size, ret);
            if (0 == ret) {
                req_pair->set_reserved((void*)(pair_reserved_value.data()), str_size);
                CDEBUG_LOG("make_pair_schema_key(): pair_reserved_value length[%u]", 
                        str_size);
            } else {
                CDEBUG_LOG("make_pair_schema_key(): extract pair_reserved_schema failed");
            }
        }
    }
    handler->_valid = true;
    ++_req_num;
    return 0;
}

int PredictorAssistqModel::make_pair_schema_value(im::remix::QueryContext* q_ctx) {

    // 拆分分库广告队列
    typedef std::vector<advt_data_t*> partition_advlist;
    partition_advlist advlist[_partition_count];
    for (adv_list_t::iterator it = _adv_list->begin(); it != _adv_list->end(); ++it) {
        int32_t model_id = (*it)->assistq_value[_assistq_type].model_id;
        const feed::feedas::new_dict::z::AssistQPartitionDict::V* result_ptr =
            AssistQPartitionDict::seek(_assistq_type, model_id);
        if (result_ptr == NULL || !result_ptr->is_used()) {
            CWARNING_LOG("model[%s] adv[%lu] model_id[%d] without partition",
                    _model_name.c_str(), (*it)->winfo_id, model_id);
            if (!g_switches_on(enable_bes_antiq_seek)) {
                continue;
            } else {
                int32_t model_id_antiq = (*it)->antiq_value[_antiq_type].model_id;
                result_ptr = AssistQPartitionDict::seek(_antiq_type, model_id_antiq);
                if (result_ptr == NULL || !result_ptr->is_used()) {
                    CDEBUG_LOG("model[%s] adv[%lu] antiq model_id[%d] without partition",
                        _model_name.c_str(), (*it)->winfo_id, model_id_antiq);
                    if (g_switches_on(enable_bes_vvq_seek)) {
                        int32_t model_id_vvq = (*it)->vvq_value[_vvq_type].model_id;
                        result_ptr = AssistQPartitionDict::seek(_vvq_type, model_id_vvq);
                        if (result_ptr == NULL || !result_ptr->is_used()) {
                            CDEBUG_LOG("model[%s] adv[%lu] vvq model_id[%d] without partition",
                                _model_name.c_str(), (*it)->winfo_id, model_id_vvq);
                            continue;
                        }
                    } else {
                        continue;
                    }
                }
            }
        }
        uint32_t partition = result_ptr->partition();
        if (partition >= _partition_count) {
            CFATAL_LOG("model[%s] adv[%lu] has error partition[%u]", _model_name.c_str(), (*it)->winfo_id, partition);
            continue;
        }
        advlist[partition].push_back(*it);
        CDEBUG_LOG("model[%s] adv[%lu] with partition[%u]", _model_name.c_str(), (*it)->winfo_id, partition);
    }

    CHECK_STAT(_package_size != 0, -1, "%s _package_size == 0 ", _model_name.c_str());

    // 计算目标分包数
    _package_num = 0;
    for (int i = 0; i < _partition_count; ++i) {
        _package_num += std::max((int((advlist[i].size() + _package_size - 1) / _package_size)), 1);
        if (g_switches_on(enable_bes_vvq_seek)) {
            CDEBUG_LOG("bes assistq pkg size debug: package_size[%d], _partition_count[%d], adv_list[%i]_size[%d], package_num[%d]", 
                _package_size, _partition_count, i, advlist[i].size(), _package_num);
        }
    }
    CDEBUG_LOG("model[%s] package_num[%zu]", _model_name.c_str(), _package_num);

    if (_package_num == 0) {
        CFATAL_LOG("model[%s] package_num is zero", _model_name.c_str());
        return 0;
    }

    // 初始化handlers
    _assistq_handlers.resize(_package_num);
    auto* arena = bes::proxy::get_arena(TD(q_ctx).besproxy_nanosvr_qctx.context());
    for (int i = 0; i < _assistq_handlers.size(); ++i) {
        if (_assistq_handlers[i] == NULL) {
            _assistq_handlers[i] = std::make_unique<PredictorAssistqHandler>();
        }
        _assistq_handlers[i]->_request_data = FLAGS_enable_pb3_arena_predictor? 
            google::protobuf::Arena::CreateMessage<feed::predictor::api::RequestInnerData>(arena) :
            new feed::predictor::api::RequestInnerData;
        _assistq_handlers[i]->_response_data = FLAGS_enable_pb3_arena_predictor?
            google::protobuf::Arena::CreateMessage<feed::predictor::api::ResponseData>(arena) :
            new feed::predictor::api::ResponseData;
    }

    uint32_t handler_idx = 0;
    for (int partition_idx = 0; partition_idx < _partition_count; ++partition_idx, ++handler_idx) {
        CDEBUG_LOG("model[%s] partition[%d] size[%u]",
                _model_name.c_str(), partition_idx, advlist[partition_idx].size());

        for (int i = 0; i < advlist[partition_idx].size(); ++i) {
            if (_assistq_handlers[handler_idx]->_advlist.size() >= _package_size) {
                ++handler_idx;
                CHECK_STAT(handler_idx < _package_num, -1,
                        "model[%s] package_num[%zu] is wrong", _model_name.c_str(), _package_num);
            }

            _assistq_handlers[handler_idx]->_partition = partition_idx;
            _assistq_handlers[handler_idx]->_advlist.insert_adv(advlist[partition_idx][i]);
        }
    }

    // make package request
    for (int i = 0; i < _package_num; ++i) {
        make_pair_schema_value_single(q_ctx, _assistq_handlers[i].get());
    }

    return 0;
}

// 拆分adv_list, 分为命中predictor cache部分, 和不命中部分
int PredictorAssistqModel::split_adv_list(im::remix::QueryContext* q_ctx, adv_list_t* adv_list) {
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
    std::map<uint64_t, redis::PredictorCacheAdvItem* > *model_level_map = nullptr;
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
            CDEBUG_LOG("adv[%lu] assistq hit pcache", adv->com_idea_id);
            _cached_adv_list.insert_adv(adv);
            if (!_qdiff_mode) {
                adv->cache_adv_type |= PREDICTOR_CACHE_TYPE;
            } else {
                // qdiff模式下, 所有广告仍然需要发送给观星
                _need_send_predictor_adv_list.insert_adv(adv);
            }
        } else {
            _need_send_predictor_adv_list.insert_adv(adv);
            CDEBUG_LOG("assistq miss pcache");
        }
    }
    return 0;
}

std::string PredictorAssistqModel::get_subkey_value(const advt_data_t* adv, int model_tag) {
    const char* subkey_name;
    std::string subkey_value;
    if (adv) {
        if (model_tag == ASSISTQ_REQ_TAG_ASSISTQ) {
            subkey_name = adv->bes_assistq_dedup_subkey;
        } else if (model_tag == ASSISTQ_REQ_TAG_ANTIQ) {
            subkey_name = adv->bes_antiq_dedup_subkey;
        } else if (model_tag == ASSISTQ_REQ_TAG_VVQ) {
            subkey_name = adv->bes_vvq_dedup_subkey;
        } else {
            subkey_name = "-";
        }
        // modelid + 主体维度去重
        if ((subkey_name != nullptr) && (strcmp(subkey_name, "subject") == 0)) {
            subkey_value = adv->subject;
        // modelid + apkname维度去重
        } else if ((subkey_name != nullptr) && (strcmp(subkey_name, "apkname") == 0)) {
            subkey_value = adv->apkname_from_json;
        // modelid + trade2维度去重
        } else if ((subkey_name != nullptr) && (strcmp(subkey_name, "trade2") == 0)) {
            subkey_value = adv->_appsid_property.trade2;
        // modelid维度去重
        } else {
            subkey_value = "-";
        }
        if (subkey_value.size() == 0 || subkey_value == "") {
            subkey_value = "-";
        }
        CDEBUG_LOG("model_tag:[%d], subkey_name:[%s], subkey_value:[%s]", 
                            model_tag, subkey_name, subkey_value.c_str());
        return subkey_value;
    } else {
        return "-";
    }
}
/* !!注意!!注意!!注意!!注意!!
 * 构造请求
 * 因为不同model的make_request在bthread中并行执行, 为了避免数据的crash, 进而引发core的风险,
 * 在函数make_request及其调用函数中, 禁止对q_ctx, td, adv 中的同一线程变量进行写操作, 仅允许修改model自己的成员
 * !!注意!!注意!!注意!!注意!!
 */
int PredictorAssistqModel::make_request(im::remix::QueryContext* q_ctx, const NewPredictPhase* phases_conf) {
    CDEBUG_LOG("ready to make_request_data model [%s]", _model_name.c_str());
    _status = (q_ctx == NULL) ? -1 : 0;
    CHECK_STATUS(_status);
    ThreadData& td = TD(q_ctx);

    auto* arena = bes::proxy::get_arena(TD(q_ctx).besproxy_nanosvr_qctx.context());
    _request_data = FLAGS_enable_pb3_arena_predictor? 
            ::google::protobuf::Arena::CreateMessage<feed::predictor::api::RequestInnerData>(arena) :
            _request_data;
    CHECK_STAT(_request_data, -1, "RequestInnerData is null");

    // merge实验参数
    _status = (phases_conf == NULL) ? -1 : 0;
    CHECK_STATUS(_status);
    _model_conf = phases_conf->get_models_by_key(_model_name);
    _status = (_model_conf == NULL) ? -1 : 0;

    // 判断是否执行
    _status = (_model_conf->enabled() == 0) ? -1 : 0;
    CHECK_STATUS(_status);

    _status = (_query_condition(q_ctx)) ? 0 : -1;
    CHECK_STATUS(_status);
    if (g_switches_on(enable_bes_vvq_seek) && g_switches_on(enable_bes_antiq_seek)) {
        if (!_model_conf->has_assistq_type() && !_model_conf->has_antiq_type() && !_model_conf->has_vvq_type()) {
            CFATAL_LOG("model[%s] without assistq_type and antiq_type and vvq_type", _model_name.c_str());
            _status = -1;
            return -1;
        }
    } else if (g_switches_on(enable_bes_antiq_seek)) {
        if (!_model_conf->has_assistq_type() && !_model_conf->has_antiq_type()) {
            CFATAL_LOG("model[%s] without assistq_type and antiq_type", _model_name.c_str());
            _status = -1;
            return -1;
        }
    } else {
        if (!_model_conf->has_assistq_type()) {
            CFATAL_LOG("model[%s] without assistq_type", _model_name.c_str());
            _status = -1;
            return -1;
        }
    }
    
    if (_model_conf->has_model_stage()) {
        _model_stage = _model_conf->model_stage();
    }

    _status = ovlexp_route(q_ctx);
    CHECK_STATUS(_status);

    _partition_count = _channel->get_partition_count();
    _status = (_partition_count == 0 ? -1 : 0);
    CHECK_STAT(_status == 0, -1, "%s _partition_count == 0 ", _model_name.c_str());

    CDEBUG_LOG("model_name[%s] partition_count[%u]",  _model_name.c_str(), _partition_count);

    _package_size = _model_conf->package_size();
    if (g_switches_on(enable_bes_vvq_seek)) {
        CDEBUG_LOG("bes assistq pkg size debug: package_size[%d]", _package_size);
    }
    uint32_t pack_adv = td.elastic_manager.adv_per_pack();
    if (g_switches_on(enable_truncate_advlist) && pack_adv) {
        _package_size = pack_adv;
    }
    _status = (_package_size == 0) ? -1 : 0;
    CHECK_STAT(_status == 0, -1, "%s _package_size == 0 ", _model_name.c_str());
    if (g_switches_on(enable_bes_vvq_seek) && g_switches_on(enable_bes_antiq_seek)) {
        uint32_t max_assistq_type = std::min(ASSISTQ_VALUE_SIZE, PD()->global_params_conf->assistq_num());
        uint32_t max_antiq_type = std::min(ANTIQ_VALUE_SIZE, PD()->global_params_conf->antiq_num());
        uint32_t max_vvq_type = std::min(VVQ_VALUE_SIZE, PD()->global_params_conf->vvq_num());
        _assistq_type = _model_conf->assistq_type();
        _antiq_type = _model_conf->antiq_type();
        _vvq_type = _model_conf->vvq_type();
        _status = ((_assistq_type < max_assistq_type) && (_antiq_type < max_antiq_type) && (_vvq_type < max_vvq_type)) ? 0 : -1;
    } else if (g_switches_on(enable_bes_antiq_seek)) {
        uint32_t max_assistq_type = std::min(ASSISTQ_VALUE_SIZE, PD()->global_params_conf->assistq_num());
        uint32_t max_antiq_type = std::min(ANTIQ_VALUE_SIZE, PD()->global_params_conf->antiq_num());
        _assistq_type = _model_conf->assistq_type();
        _antiq_type = _model_conf->antiq_type();
        _status = ((_assistq_type < max_assistq_type) && (_antiq_type < max_antiq_type)) ? 0 : -1;
    } else {
        uint32_t max_assistq_type = std::min(ASSISTQ_VALUE_SIZE, PD()->global_params_conf->assistq_num());
        _assistq_type = _model_conf->assistq_type();
        _status = (_assistq_type < max_assistq_type) ? 0 : -1;
    }
    
    CHECK_STATUS(_status);
    
    if (g_switches_on(allow_assistq_both_stage)) {
        if (_model_stage == USER_EMBEDDING_STAGE) {
            
            adv_list_t* pv_assistq_advlist = td.predictor_advlists["pv_assistq"];
            CHECK_STAT(pv_assistq_advlist != NULL, -1, " predictor advlist error!!!");
            for (adv_list_t::iterator it = pv_assistq_advlist->begin(); it != pv_assistq_advlist->end(); ++it) {
                advt_data_t* adv = *it;
                if (!adv) {
                    return -1;
                }
                if (adv->assistq_value[_assistq_type].model_id != -1) {
                    CDEBUG_LOG("user_embedding assistq model_id[%u]", adv->assistq_value[_assistq_type].model_id);
                    _adv_list->insert_adv(adv);
                }
            }
            CDEBUG_LOG("user_embedding assistq original_advlist size[%u]", _adv_list->size());
        } else {
            adv_list_t* adv_list = &(TD(q_ctx).original_advlist);
            for (adv_list_t::iterator it = adv_list->begin(); it != adv_list->end(); ++it) {
                if (_ad_condition(q_ctx, *it, _model_conf)) {
                    _adv_list->insert_adv(*it);
                }
            }
            CDEBUG_LOG("original_advlist size[%u]", _adv_list->size());
        }

    } else if (!g_switches_on(bes_new_pv_assistq)) {

        if (_model_stage == USER_EMBEDDING_STAGE) {
            if (g_switches_on(enable_assistq_on_user_embedding)){

                if (PD()->global_params_conf->model_ids_on_userembedding_size() > 0) {
                    int src_id = td.aspreq_data.src_id[0];
                    std::vector<uint32_t> model_ids;
                    for (int sid_i = 0; sid_i < PD()->global_params_conf->model_ids_on_userembedding_size(); ++sid_i) {
                        if (src_id == PD()->global_params_conf->model_ids_on_userembedding(sid_i).src_id()) {
                            const std::string& model_id_str = PD()->global_params_conf->model_ids_on_userembedding(sid_i).model_ids();
                            CDEBUG_LOG("user_embedding assistq adv model_id_str, [%s]"
                                , model_id_str.c_str());
                            parse_string_to_list(model_id_str, model_ids);
                        }
                    }
                    CDEBUG_LOG("user_embedding assistq adv model_id size, [%u]"
                                , model_ids.size());
                    if (model_ids.size()>0){
                        std::set<uint32_t> modelid_set;
                        for (auto model_id : model_ids) {
                            if (modelid_set.find(model_id) != modelid_set.end()) {
                                continue;
                            }
                            advt_data_t* adv = td.adv_pool.allocate();
                            if (adv == NULL) {
                                CFATAL_LOG("adv pool allocate return null");
                                return im::remix::REMIX_ERROR;;
                            }
                            modelid_set.insert(model_id);
                            adv->assistq_value[_assistq_type].model_id = model_id;
                            uint64_t cache_key = _assistq_type << 32 | model_id;
                            adv->com_idea_id = cache_key;
                            CDEBUG_LOG("user_embedding assistq adv assistq_type[%u] model_id[%u]", 
                                _assistq_type, model_id);
                            _adv_list->insert_adv(adv);
                            
                        }
                    }
                
                }
            }
        } else {
            // 拉取请求广告队列
            adv_list_t* adv_list = &(TD(q_ctx).original_advlist);
            std::set<uint32_t> modelid_set;
            std::set<std::string> modelid_subkey_set;
            for (adv_list_t::iterator it = adv_list->begin(); it != adv_list->end(); ++it) {
                if (_ad_condition(q_ctx, *it, _model_conf)) {
                    if (!g_switches_on(enable_modelid_request)) {
                        _adv_list->insert_adv(*it);
                    } else {
                        if (!g_switches_on(enable_bes_antiq_seek)) {
                            uint32_t modelid = (*it)->assistq_value[_assistq_type].model_id;

                            if (g_switches_on(enable_assistq_on_user_embedding)) {
                                std::map<uint32_t, besFullAssistq>::iterator model_info_it = td.model_id_info.find(modelid);
                                if (model_info_it != td.model_id_info.end()) {
                                    const besFullAssistq &item = model_info_it->second;
                                    if (item.valid)
                                    {
                                        (*it)->assistq_value[_assistq_type].valid = true;
                                        (*it)->assistq_value[_assistq_type].qvalue = item.qvalue;
                                        CDEBUG_LOG("adv[%lu], modelid=[%u] is received, qvalue=[%u]", 
                                                (*it)->unit_id, modelid, (*it)->assistq_value[_assistq_type].qvalue);
                                        continue;
                                    }
                                }
                            }
                            // modelid维度去重   
                            if (!g_switches_on(enable_bes_assistq_dedup_subkey)) {
                                if (modelid_set.find(modelid) == modelid_set.end()) {
                                    modelid_set.insert(modelid);
                                    _adv_list->insert_adv(*it);
                                    std::vector<advt_data_t*> tmp_list;
                                    tmp_list.emplace_back(*it);
                                    TD(q_ctx).modelid2advlist[modelid] = tmp_list;
                                    CDEBUG_LOG("modelid=[%u] insert firstly, adv size=[%u]", 
                                                    modelid, TD(q_ctx).modelid2advlist[modelid].size());
                                } else { 
                                    TD(q_ctx).modelid2advlist[modelid].emplace_back(*it);
                                    CDEBUG_LOG("modelid=[%u] insert, adv size=[%u]", 
                                                    modelid, TD(q_ctx).modelid2advlist[modelid].size());
                                }
                            // modelid + subkey维度去重
                            } else {
                                std::string subkey_value = get_subkey_value(*it, ASSISTQ_REQ_TAG_ASSISTQ);
                                CDEBUG_LOG("modelid:[%d], subkey_value:[%s]", modelid, subkey_value.c_str());
                                std::string dedup_key = std::to_string(modelid) + "_" + subkey_value;
                                if (modelid_subkey_set.find(dedup_key) == modelid_subkey_set.end()) {
                                    modelid_subkey_set.insert(dedup_key);
                                    _adv_list->insert_adv(*it);
                                    std::vector<advt_data_t*> tmp_list;
                                    tmp_list.emplace_back(*it);
                                    TD(q_ctx).modelid_subkey2advlist[dedup_key] = tmp_list;
                                    CDEBUG_LOG("dedup_key=[%s] insert firstly, adv size=[%u]", 
                                                    dedup_key.c_str(), TD(q_ctx).modelid_subkey2advlist[dedup_key].size());
                                } else { 
                                    TD(q_ctx).modelid_subkey2advlist[dedup_key].emplace_back(*it);
                                    CDEBUG_LOG("dedup_key=[%s] insert, adv size=[%u]", 
                                                    dedup_key.c_str(), TD(q_ctx).modelid_subkey2advlist[dedup_key].size());
                                }
                            }
                        } else {
                            CDEBUG_LOG("besassistq start get adv list: user_id[%u], assistq_modelid[%d], antiq_modelid[%d]", 
                                (*it)->user_id, (*it)->assistq_value[_assistq_type].model_id, (*it)->antiq_value[_antiq_type].model_id);
                            if (g_switches_on(enable_bes_vvq_seek)) {
                                CDEBUG_LOG("vvq_modelid[%d]", (*it)->vvq_value[_vvq_type].model_id);
                            }
                            // 助攻Q
                            if (_assistq_type >= 0 && ((*it)->assistq_value[_assistq_type].model_id != -1)) {
                                uint32_t modelid_assistq = (*it)->assistq_value[_assistq_type].model_id;
                                if (!g_switches_on(enable_bes_assistq_dedup_subkey)) {
                                    if (modelid_set.find(modelid_assistq) == modelid_set.end()) {
                                        modelid_set.insert(modelid_assistq);
                                        _adv_list->insert_adv(*it);
                                        std::vector<advt_data_t*> tmp_list;
                                        tmp_list.emplace_back(*it);
                                        TD(q_ctx).modelid2advlist[modelid_assistq] = tmp_list;
                                        CDEBUG_LOG("modelid=[%u] insert firstly, adv size=[%u]", 
                                                    modelid_assistq, TD(q_ctx).modelid2advlist[modelid_assistq].size());
                                    } else { 
                                        // 由于后续会被去重，不再能修改标志位，因此在此处修改请求标志位
                                        const_cast<advt_data_t*>(*it)->update_assistq_req_tag_modelid(ASSISTQ_REQ_TAG_ASSISTQ);
                                        const_cast<advt_data_t*>(*it)->update_assistq_req_tag_modelversion(ASSISTQ_REQ_TAG_ASSISTQ);
                                        TD(q_ctx).modelid2advlist[modelid_assistq].emplace_back(*it);
                                        CDEBUG_LOG("modelid=[%u] insert, adv size=[%u]", 
                                                    modelid_assistq, TD(q_ctx).modelid2advlist[modelid_assistq].size());
                                    }
                                // 开启modelid + subkey维度去重
                                } else {
                                    std::string subkey_value = get_subkey_value(*it, ASSISTQ_REQ_TAG_ASSISTQ);
                                    CDEBUG_LOG("assistq modelid:[%d], subkey_value:[%s]", modelid_assistq, subkey_value.c_str());
                                    std::string dedup_key = std::to_string(modelid_assistq) + "_" + subkey_value;
                                    if (modelid_subkey_set.find(dedup_key) == modelid_subkey_set.end()) {
                                        modelid_subkey_set.insert(dedup_key);
                                        _adv_list->insert_adv(*it);
                                        std::vector<advt_data_t*> tmp_list;
                                        tmp_list.emplace_back(*it);
                                        TD(q_ctx).modelid_subkey2advlist[dedup_key] = tmp_list;
                                        CDEBUG_LOG("dedup_key=[%s] insert firstly, adv size=[%u]", 
                                                    dedup_key.c_str(), TD(q_ctx).modelid_subkey2advlist[dedup_key].size());
                                    } else { 
                                        // 由于后续会被去重，不再能修改标志位，因此在此处修改请求标志位
                                        const_cast<advt_data_t*>(*it)->update_assistq_req_tag_modelid(ASSISTQ_REQ_TAG_ASSISTQ);
                                        const_cast<advt_data_t*>(*it)->update_assistq_req_tag_modelversion(ASSISTQ_REQ_TAG_ASSISTQ);
                                        TD(q_ctx).modelid_subkey2advlist[dedup_key].emplace_back(*it);
                                        CDEBUG_LOG("dedup_key=[%s] insert, adv size=[%u]", 
                                                    dedup_key.c_str(), TD(q_ctx).modelid_subkey2advlist[dedup_key].size());
                                    }
                                }
                            }
                            // 作弊Q
                            if (_antiq_type >= 0 && ((*it)->antiq_value[_antiq_type].model_id != -1)) {
                                uint32_t modelid_antiq = (*it)->antiq_value[_antiq_type].model_id;
                                if (!g_switches_on(enable_bes_assistq_dedup_subkey)) {
                                    // 插入至观星预估队列
                                    if (modelid_set.find(modelid_antiq) == modelid_set.end()) {
                                        modelid_set.insert(modelid_antiq);
                                        // 插入当前广告到预估队列,用于获取antiq
                                        _adv_list->insert_adv(*it);
                                        std::vector<advt_data_t*> tmp_list;
                                        tmp_list.emplace_back(*it);
                                        TD(q_ctx).modelid2advlist[modelid_antiq] = tmp_list;
                                        CDEBUG_LOG("modelid_antiq=[%u] insert firstly, adv size=[%u]", 
                                                    modelid_antiq, TD(q_ctx).modelid2advlist[modelid_antiq].size());
                                    } else { 
                                        // 由于后续会被去重，不再能修改标志位，因此在此处修改请求标志位
                                        const_cast<advt_data_t*>(*it)->update_assistq_req_tag_modelid(ASSISTQ_REQ_TAG_ANTIQ);
                                        const_cast<advt_data_t*>(*it)->update_assistq_req_tag_modelversion(ASSISTQ_REQ_TAG_ANTIQ);
                                        TD(q_ctx).modelid2advlist[modelid_antiq].emplace_back(*it);
                                        CDEBUG_LOG("modelid_antiq=[%u] insert, adv size=[%u]", 
                                                    modelid_antiq, TD(q_ctx).modelid2advlist[modelid_antiq].size());
                                    }
                                // 开启modelid + subkey维度去重
                                } else {
                                    std::string subkey_value = get_subkey_value(*it, ASSISTQ_REQ_TAG_ANTIQ);
                                    CDEBUG_LOG("antiq modelid:[%d], subkey_value:[%s]", modelid_antiq, subkey_value.c_str());
                                    std::string dedup_key = std::to_string(modelid_antiq) + "_" + subkey_value;
                                    // 插入至观星预估队列
                                    if (modelid_subkey_set.find(dedup_key) == modelid_subkey_set.end()) {
                                        modelid_subkey_set.insert(dedup_key);
                                        // 插入当前广告到预估队列,用于获取antiq
                                        _adv_list->insert_adv(*it);
                                        std::vector<advt_data_t*> tmp_list;
                                        tmp_list.emplace_back(*it);
                                        TD(q_ctx).modelid_subkey2advlist[dedup_key] = tmp_list;
                                        CDEBUG_LOG("dedup_key=[%s] insert firstly, adv size=[%u]", 
                                                    dedup_key.c_str(), TD(q_ctx).modelid_subkey2advlist[dedup_key].size());
                                    } else { 
                                        // 由于后续会被去重，不再能修改标志位，因此在此处修改请求标志位
                                        const_cast<advt_data_t*>(*it)->update_assistq_req_tag_modelid(ASSISTQ_REQ_TAG_ANTIQ);
                                        const_cast<advt_data_t*>(*it)->update_assistq_req_tag_modelversion(ASSISTQ_REQ_TAG_ANTIQ);
                                        TD(q_ctx).modelid_subkey2advlist[dedup_key].emplace_back(*it);
                                        CDEBUG_LOG("dedup_key=[%s] insert, adv size=[%u]", 
                                                    dedup_key.c_str(), TD(q_ctx).modelid_subkey2advlist[dedup_key].size());
                                    }
                                }
                            }
                            // 质量分Q
                            if (g_switches_on(enable_bes_vvq_seek) && 
                                _vvq_type >= 0 && ((*it)->vvq_value[_vvq_type].model_id != -1)) {
                                uint32_t modelid_vvq = (*it)->vvq_value[_vvq_type].model_id;
                                if (!g_switches_on(enable_bes_assistq_dedup_subkey)) {
                                    // 插入至观星预估队列
                                    if (modelid_set.find(modelid_vvq) == modelid_set.end()) {
                                        modelid_set.insert(modelid_vvq);
                                        // 插入当前广告到预估队列,用于获取vvq
                                        _adv_list->insert_adv(*it);
                                        std::vector<advt_data_t*> tmp_list;
                                        tmp_list.emplace_back(*it);
                                        TD(q_ctx).modelid2advlist[modelid_vvq] = tmp_list;
                                        CDEBUG_LOG("modelid_vvq=[%u] insert firstly, adv size=[%u]", 
                                                    modelid_vvq, TD(q_ctx).modelid2advlist[modelid_vvq].size());
                                    } else { 
                                        // 由于后续会被去重，不再能修改标志位，因此在此处修改请求标志位
                                        const_cast<advt_data_t*>(*it)->update_assistq_req_tag_modelid(ASSISTQ_REQ_TAG_VVQ);
                                        const_cast<advt_data_t*>(*it)->update_assistq_req_tag_modelversion(ASSISTQ_REQ_TAG_VVQ);
                                        TD(q_ctx).modelid2advlist[modelid_vvq].emplace_back(*it);
                                        CDEBUG_LOG("modelid_vvq=[%u] insert, adv size=[%u]", 
                                                    modelid_vvq, TD(q_ctx).modelid2advlist[modelid_vvq].size());
                                    }  
                                // 开启modelid + subkey维度去重                            
                                } else {
                                    std::string subkey_value = get_subkey_value(*it, ASSISTQ_REQ_TAG_VVQ);
                                    CDEBUG_LOG("vvq modelid:[%d], subkey_value:[%s]", modelid_vvq, subkey_value.c_str());
                                    std::string dedup_key = std::to_string(modelid_vvq) + "_" + subkey_value;
                                    // 插入至观星预估队列
                                    if (modelid_subkey_set.find(dedup_key) == modelid_subkey_set.end()) {
                                        modelid_subkey_set.insert(dedup_key);
                                        // 插入当前广告到预估队列,用于获取vvq
                                        _adv_list->insert_adv(*it);
                                        std::vector<advt_data_t*> tmp_list;
                                        tmp_list.emplace_back(*it);
                                        TD(q_ctx).modelid_subkey2advlist[dedup_key] = tmp_list;
                                        CDEBUG_LOG("dedup_key=[%s] insert firstly, adv size=[%u]", 
                                                    dedup_key.c_str(), TD(q_ctx).modelid_subkey2advlist[dedup_key].size());
                                    } else { 
                                        // 由于后续会被去重，不再能修改标志位，因此在此处修改请求标志位
                                        const_cast<advt_data_t*>(*it)->update_assistq_req_tag_modelid(ASSISTQ_REQ_TAG_VVQ);
                                        const_cast<advt_data_t*>(*it)->update_assistq_req_tag_modelversion(ASSISTQ_REQ_TAG_VVQ);
                                        TD(q_ctx).modelid_subkey2advlist[dedup_key].emplace_back(*it);
                                        CDEBUG_LOG("dedup_key=[%s] insert, adv size=[%u]", 
                                                    dedup_key.c_str(), TD(q_ctx).modelid_subkey2advlist[dedup_key].size());
                                    }
                                }

                            }

                        }

                    }
                }
            }
        }
        CDEBUG_LOG("original_advlist size[%u]", _adv_list->size());
    } else {
        for (int i = 0; i<td.bes_full_assistq.size();++i) {
            CDEBUG_LOG("bes_full_assistq size[%u]",td.bes_full_assistq.size());
            advt_data_t* adv = td.adv_pool.allocate();
            if (adv == NULL) {
                CFATAL_LOG("adv pool allocate return null");
                return -1;
            }
            adv->assistq_value[_assistq_type].model_id = td.bes_full_assistq[i].model_id;
            CDEBUG_LOG("adv model_id is %u", adv->assistq_value[_assistq_type].model_id);
            _adv_list->insert_adv(adv);
        }
        CDEBUG_LOG("bes_new_pv_assistq original_advlist size[%u]", _adv_list->size());
    }

    // 根据请求信息判断是否请求q
    if (_adv_list->size() == 0) {
        CDEBUG_LOG("_adv_list is NULL");
        _status = -1;
        return 0;
    }

    TD(q_ctx).predictor_status[_model_name] = MODEL_REQUEST_FAILED;
    // 拆分广告队列
    _total_adv_num = _adv_list->size();
    // 当次pv, 当前模型是否需要使用pcache, 需要则拆分广告队列.
    // 由于src在pv中, 所以_qdiff_mode和_use_predictor_cache需要在pv来的时候确认
    if (td.pcache_info.update_predictor_cache_redis) {
        int src_id = td.aspreq_data.src_id[0];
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

    // 构造请求
    _status = make_query_schema(q_ctx);
    CHECK_STAT(_status == 0, -1, "%s make_query_schema failed!!", _model_name.c_str());

    _status = make_extra_pair_schema(q_ctx);
    CHECK_STAT(_status == 0, -1, "%s extra_pair_schema failed!!", _model_name.c_str());

    _status = make_pair_schema();
    CHECK_STAT(_status == 0, -1, "%s make_pair_schema failed!!", _model_name.c_str());

    // 获取实验参数
    _status = set_ovlexp(q_ctx);
    CHECK_STATUS(_status);

    _status = make_pair_schema_value(q_ctx);
    CHECK_STAT(_status == 0, -1, "%s make_pair_schema_value failed!!", _model_name.c_str());

    const QNameSet& q_name_set = _model_conf->q_name_set();
    _q_names.reserve(q_name_set.name_size());
    for (int i = 0; i < q_name_set.name_size(); i++) {
        _q_names.emplace_back(q_name_set.name(i));
    }
    if (_q_names.size() != 0) {
        ubmonitor::monitor_record_q_advlist(q_ctx, _q_names, _adv_list->size());
    }

    CDEBUG_LOG("PredictorAssistq make_request end");

    return 0;
}

} // namespace feedas
} // namespace feed
