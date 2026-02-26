// Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved

#include "feedas_defines.h"
#include "feedas_utils.h"
#include "user_embedding_process_module.h"
#include "kaiwu_process_module.h"
#include "upin_process_module.h"
#include "usercenter_process_module.h"
#include "req_process_module.h"
#include "common_data_struct.h"
#include "im_ipmap.h"
#include "im_query_filter.h"
#include "feedas_ubmonitor.h"
#include "el_string.h"
#include "feedas_gflags.h"
#include "feedas_debugpf_api.h"
#include "predictor_sdk.h"
#include <xbuiltin/DictV2.h>
#include <ctime>
#include <string>
#include "ums_process_module.h"
#include "mcpack/mcpack2pb.h"
#include "predictor_gst.h"
#include "feeduserq_if.pb.h"
#include "item_to_item.pb.h"
#include <set>

using baidu::paddle_serving::sdk_cpp::Predictor;
using baidu::paddle_serving::sdk_cpp::PredictorApi;

const std::string MOD_NAME = "UserEmbeddingProcessModule";
namespace feed {
namespace feedas {

static const int MAX_QUERY_SIZE = 128;
static const char* PREDICTOR_SESSION_NAME = "user-session-embedding"; 

MODULE_REGISTER(UserEmbeddingProcessModule)

int UserEmbeddingProcessProcData::initialize(const im::remix::RemixConfUnit *module_conf_unit) {
    if (FLAGS_enable_item2item) {
        if (module_conf_unit->get_conf_cstr("item_to_item_ad_vec",
                _conf_item_to_item_advec, sizeof(_conf_item_to_item_advec))
                != 0) {
            CWARNING_LOG("failed to load search_item_to_item_advec");
            return -1;
        }
    }
    return im::remix::REMIX_GO_ON;
}

UserEmbeddingProcessQueryCtx::UserEmbeddingProcessQueryCtx() {
    clear();
}

UserEmbeddingProcessQueryCtx::~UserEmbeddingProcessQueryCtx() {
}

int UserEmbeddingProcessQueryCtx::init_context() {

    clear();
    return 0;
}


int UserEmbeddingProcessQueryCtx::clear() {
    im::remix::ModBaseQueryContext::clear();
    _predictor_wait_time.clear();
    _ann_search_query.clear();
    PROTOBUF_CLEAR(baidu::paddle_serving::predictor::dnn::RequestData, _sess_embd_req);
    PROTOBUF_CLEAR(baidu::paddle_serving::predictor::dnn::ResponseData, _sess_embd_res);
    _predictor_itp_header_buff[0] = '\0';
    _is_sess_embed_effected = false;
    _sess_embd_prep_ret = im::remix::REMIX_ERROR;
    _predictor = nullptr;

    return 0;
}

// 打印notice日志
void UserEmbeddingProcessQueryCtx::record_notice_log(im::remix::QueryContext* qctx) {
    CHECK_NULL_VOID(qctx);

    // 在此添加需要的notice日志 
    bsl::string& notice_log = TD(qctx).notice_log_buffer;

    return;
}


// 添加监控项
void UserEmbeddingProcessQueryCtx::record_monitor_items(im::remix::QueryContext* qctx) {
    CHECK_NULL_VOID(qctx);
    FEEDAS_ADD_MONITOR(ubmonitor::USER_EMBEDDING_PROCESS_TIME, _mod_query_time.usec_elapsed());

    int src_id = TD(qctx).aspreq_data.src_id[0];
    return;
}

im::remix::remix_ret_t UserEmbeddingProcessModule::register_conf() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t UserEmbeddingProcessModule::register_dict() {
    return im::remix::REMIX_GO_ON;
}

bool UserEmbeddingProcessModule::need_ann_search_process(
        im::remix::QueryContext *q_ctx,
        const conf::AnnSrcConfig* &ann_src_config) {
    if (!FLAGS_ann_search || !g_switches_on(ann_search) || NULL == q_ctx) {
        CDEBUG_LOG("FLAGS_ann_search is off no need ann search");
        return false;
    }
    ThreadData& td = TD(q_ctx);
    yacl::YaclConfPtr<conf::AnnSearchConf>& ann_search_conf
        = PD()->ann_search_conf;
    for (int i = 0; i < td.aspreq_data.src_num && ann_src_config == NULL; ++i) {
        for (int j = 0; j < ann_search_conf->ann_src_config_size(); j++) {
            if (ann_search_conf->ann_src_config(j).src_id() == td.aspreq_data.src_id[i]) {
                ann_src_config = &(ann_search_conf->ann_src_config(j));
                break;
            }
        }
    }

    if (ann_src_config == NULL) {
        CDEBUG_LOG("src config is null, skip ann search");
        return false;
    }
    return true;
}

int UserEmbeddingProcessModule::get_content_title_keys(
        im::remix::QueryContext *q_ctx,
        const conf::SearchSelector* search_selector_conf,
        std::vector<std::string>& key_list) {
    CHECK_WARNING_RETURN(q_ctx);
    const aspreq_data_t* asp_request = &TD(q_ctx).aspreq_data;
    std::string key;
    if (asp_request->content_title[0] == '\0' &&
            asp_request->video_title[0] == '\0') {
        CDEBUG_LOG("not content title");
        return 0;
    }

    if (asp_request->content_title[0] != '\0') {
        key = std::string(asp_request->content_title);
    } else {
        key = std::string(asp_request->video_title);
    }
    key_list.push_back(key);
    CDEBUG_LOG("add content title: %s", key.c_str());
    return 0;
}

bool UserEmbeddingProcessModule::check_query_str(std::string query){
    std::string query_tmp = query;
    char encode_query[FEEDAS_LINE_SIZE];
    ctrstat_encode(encode_query, sizeof(encode_query), query_tmp.c_str());
    bool is_valid_query = true;
    if (query_tmp == "session_first" || query_tmp == "sion_first") {
        CDEBUG_LOG("query[%s] is invalid", query_tmp.c_str());
        is_valid_query = false;
    }
    uint32_t query_len = strlen(encode_query);
    if (query_len == 0) {
        CDEBUG_LOG("query[%s] encode len[%u] is not valid", query_tmp.c_str(), query_len);
        is_valid_query = false;
    }
    if (query_len > MAX_QUERY_SIZE) {
        CWARNING_LOG("query[%s] len[%u] more than %u", query_tmp.c_str(), query_len,
MAX_QUERY_SIZE);
        is_valid_query = false;
    }
    return is_valid_query;
}

int UserEmbeddingProcessModule::get_session_query_keys(
        im::remix::QueryContext *q_ctx,
        const conf::SearchSelector* search_selector_conf,
        std::vector<std::string>& key_list) {
    CHECK_WARNING_RETURN(q_ctx);
    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    CHECK_WARNING_RETURN(upin_ctx != NULL);
    uint32_t max_key_num = search_selector_conf->max_key_num();

    uint32_t count = 0;
    std::vector<std::string> query_list;
    // fill with seven_history_query
    if (upin_ctx->get_history_search_query().size() > 0) {
        for (int i = 0; i < upin_ctx->get_history_search_query().size() && count < max_key_num;
i++) {
            key_list.push_back(upin_ctx->get_history_search_query().at(i));
            count++;
            CDEBUG_LOG("user_embedding history_search_query curr_search_word[%s] index[%u] push into key_list",
                       upin_ctx->get_history_search_query().at(i).c_str(), i);
        }
    } else {
        CDEBUG_LOG("upin get_history_search_query size == 0");
    }

    CDEBUG_LOG("add [%u] session query keys", count);
    return 0;
}

int UserEmbeddingProcessModule::get_query_list(im::remix::QueryContext *q_ctx,
        const conf::SearchSelector* search_selector_conf) {
    CHECK_WARNING_RETURN(q_ctx && search_selector_conf);
    UserEmbeddingProcessQueryCtx* curr_ctx = dynamic_cast<UserEmbeddingProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN(curr_ctx != NULL);

    int32_t key_type = search_selector_conf->key_type();
    std::vector<std::string> key_list;
    switch (key_type) {
        case ANN_CONTENT_TITLE:
            {
                if (get_content_title_keys(q_ctx, search_selector_conf, key_list) < 0) 
                {
                    CDEBUG_LOG("get content title keys failed");
                    return -1;
                }
            }
            break;
        case ANN_SEARCH_SESSION:
            {
                if (get_session_query_keys(q_ctx, search_selector_conf, key_list) < 0)
                {
                    CDEBUG_LOG("get session keys failed");
                    return -1;
                }
            }
            break;
        case ANN_FEED_SESSION:
            break;
        default:
            CWARNING_LOG("no key_type match");
            return -1;
    }

    std::vector<ann_search_query>& _ann_search_query = curr_ctx->_ann_search_query;
    for (uint32_t i = 0; i < key_list.size() && 
            i < search_selector_conf->max_key_num(); i++) {
        ann_search_query item;
        item.query = key_list[i];
        item.branch = search_selector_conf->branch();

       if (g_switches_on(ann_search_query_fix)) {
            std::string query_tmp = item.query;

            char encode_query[FEEDAS_LINE_SIZE];
            ctrstat_encode(encode_query, sizeof(encode_query), query_tmp.c_str());
            bool is_valid_query = true; 
            if (query_tmp == "session_first" || query_tmp == "sion_first") {
                CDEBUG_LOG("query[%s] is invalid", query_tmp.c_str());
                is_valid_query = false;  
            }       

            uint32_t query_len = strlen(encode_query);

            if (query_len == 0) { 
                CDEBUG_LOG("query[%s] encode len[%u] is not valid", query_tmp.c_str(), query_len);
                is_valid_query = false;  
            }       

            if (query_len > MAX_QUERY_SIZE) {
                CWARNING_LOG("query[%s] len[%u] more than %u", query_tmp.c_str(), query_len, MAX_QUERY_SIZE);
                is_valid_query = false;
            }

            if (!is_valid_query) {
                continue;
            }
        } 
        
        _ann_search_query.push_back(item);
        CDEBUG_LOG("_ann_search_query add key_type[%d] query[%s] branch[%d]", 
                key_type, item.query.c_str(), item.branch);
    }
    TD(q_ctx).key_list_size = key_list.size();
    TD(q_ctx).ann_search_query_size = _ann_search_query.size();
    CDEBUG_LOG("size of key_list is [%u], size of ann_search_query is [%u]",
                key_list.size(), _ann_search_query.size());
    return 0;
}

int UserEmbeddingProcessModule::fill_emb_query(im::remix::QueryContext *q_ctx, 
        const conf::AnnSrcConfig* ann_src_config) {
    yacl::YaclConfPtr<conf::AnnSearchConf>& ann_search_conf
        = PD()->ann_search_conf;
    for (int i = 0; i < ann_src_config->selector_size(); i++) {
        for (int j = 0; j < ann_search_conf->ann_selector_size(); j++) {
            if (ann_src_config->selector(i) == ann_search_conf->ann_selector(j).id()) {
                const conf::SearchSelector* search_selector_conf = 
                    &(ann_search_conf->ann_selector(j));
                CHECK_WARNING_RETURN(search_selector_conf != NULL);
                if (get_query_list(q_ctx, search_selector_conf) < 0) {
                    CWARNING_LOG("srcid[%d] selector[%d] get query list failed",
                            ann_src_config->src_id(), ann_src_config->selector(i));
                    return -1;
                }
            }
        }
    }
    return 0;
}

int UserEmbeddingProcessModule::get_ann_data(
        im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    const conf::AnnSrcConfig* ann_src_config = NULL;
    if (!need_ann_search_process(q_ctx, ann_src_config)) {
        CDEBUG_LOG("no need ann search");
        return -1;
    }
    CHECK_WARNING_RETURN_REMIX(ann_src_config != NULL);
    CDEBUG_LOG("src_id[%d] need ann search", ann_src_config->src_id());

    int ret = fill_emb_query(q_ctx, ann_src_config);
    if (ret < 0) {
        CWARNING_LOG("fill emb query failed");
        return -1;
    }
    return 0;
}

im::remix::remix_ret_t UserEmbeddingProcessModule::pack_itp_header(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {

    CHECK_FATAL_RETURN_REMIX(q_ctx != NULL);
    CHECK_FATAL_RETURN_REMIX(env != NULL);
    UserEmbeddingProcessQueryCtx* curr_ctx =
        dynamic_cast<UserEmbeddingProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_FATAL_RETURN_REMIX(curr_ctx != NULL);
    baidu::rpc::ItpRequestHeader* pb_itp_header =
        curr_ctx->_sess_embd_req.mutable_itp_request_header();
    CHECK_FATAL_RETURN_REMIX(pb_itp_header != NULL);
    ThreadData& td = TD(q_ctx);

    control_header::itp_req_t itp_header(im::GlobalMempool::instance());
    itp_header.set_flow_properties("bu=ps");
    if (td.lvlexp_info != NULL) {
        itp_header.mutable_lvlexp()->assign(*(td.lvlexp_info));
    }
    if (td.ovlexp_info != NULL) {
        itp_header.mutable_ovlexp()->assign(*(td.ovlexp_info));
    }

    size_t itp_header_size = itp_header.save(curr_ctx->_predictor_itp_header_buff,
                         sizeof(curr_ctx->_predictor_itp_header_buff));
    mcpack::MessageHandler idl2pb_itp_handler = mcpack::find_message_handler("baidu.rpc.ItpRequestHeader");
    CHECK_FATAL_RETURN_REMIX(idl2pb_itp_handler.parse != NULL);
    idl2pb_itp_handler.parse_from_array(pb_itp_header,
        (void*) &(curr_ctx->_predictor_itp_header_buff), itp_header_size);
    CDEBUG_LOG("%s", pb_itp_header->DebugString().c_str());
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t UserEmbeddingProcessModule::pack_sess_request_data(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    CHECK_FATAL_RETURN_REMIX(env != NULL);
    CHECK_FATAL_RETURN_REMIX(q_ctx != NULL);
    UserEmbeddingProcessQueryCtx* curr_ctx = dynamic_cast<UserEmbeddingProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_FATAL_RETURN_REMIX(curr_ctx != NULL);

    UmsProcessQueryCtx* ums_ctx =
        dynamic_cast<UmsProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UmsProcessModule));
    CHECK_FATAL_RETURN_REMIX(ums_ctx != NULL);

    CHECK_WARNING_RETURN_REMIX(pack_itp_header(env, q_ctx) == im::remix::REMIX_GO_ON);

    const ums_attr_t& ums_attr = ums_ctx->get_ums_attr_t();

    // 将upin结果copy到请求结构体中
    baidu::paddle_serving::predictor::dnn::RequestInfo* request_info =
        curr_ctx->_sess_embd_req.mutable_request_info();
    CHECK_FATAL_RETURN_REMIX(request_info != NULL);

    // ums related
    // 直接拿pb 的string 进行+=操作，减少一次使用临时字符串复制的时间
#define UMS_FILL_PB(name) \
    do { \
        std::string& pb_##name = *(request_info->mutable_##name()); \
        for (size_t i = 0; i < ums_attr.name.size(); ++i) { \
            if (ums_attr.name[i].term[0] == '\0') { \
                continue; \
            } \
            if (0 != i) { \
                pb_##name += "\x02"; \
            } \
            pb_##name += ums_attr.name[i].term; \
        } \
    } while (0); \

    UMS_FILL_PB(ums_primary_category_list);
    UMS_FILL_PB(ums_secondary_category_list);
    UMS_FILL_PB(ums_news_style_super_list);
    UMS_FILL_PB(ums_attention_dislike_list);
    UMS_FILL_PB(ums_attention_video_list);
    UMS_FILL_PB(ums_video_category_list);
    UMS_FILL_PB(ums_video_sub_category_list);
    UMS_FILL_PB(ums_attention_short_attentions_list);
    UMS_FILL_PB(ums_attention_statics_click_show_list);

#undef UMS_FILL_PB

    curr_ctx->_sess_embd_req.set_search_id(TD(q_ctx).aspreq_data.qid_64);
    curr_ctx->_sess_embd_req.set_src_id(TD(q_ctx).aspreq_data.src_id[0]);
    curr_ctx->_sess_embd_req.set_cmd(PREDICTOR_SESSION_NAME);

    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t UserEmbeddingProcessModule::prepare_session_embed_req(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx,
        Predictor* predictor) {
    CHECK_FATAL_RETURN_REMIX(env != NULL);
    CHECK_FATAL_RETURN_REMIX(q_ctx != NULL);
    CHECK_FATAL_RETURN_REMIX(predictor != NULL);
    UserEmbeddingProcessQueryCtx* curr_ctx = dynamic_cast<UserEmbeddingProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);
    CDEBUG_LOG("begin to prepare session embedding request");
    // pack request data
    im::remix::remix_ret_t ret = pack_sess_request_data(env, q_ctx);
    if (ret != im::remix::REMIX_GO_ON) {
        CWARNING_LOG("pack session embedding request data failed.");
        return im::remix::REMIX_ERROR;
    }
    const baidu::paddle_serving::predictor::dnn::RequestData& request_pb =
        curr_ctx->_sess_embd_req;
    CDEBUG_LOG("debug-str for session_embedding request. %s", request_pb.DebugString().c_str());
    int predictor_ret = predictor->send_inference(&curr_ctx->_sess_embd_req, &curr_ctx->_sess_embd_res);
    if (predictor_ret != 0) {
        // 目前接口不会非0，但是遇到非0情况，后续均不recv
        CWARNING_LOG("predictor send_inference failed.");
        return im::remix::REMIX_ERROR;
    }

    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t UserEmbeddingProcessModule::handle_session_embed_res(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx,
        Predictor* predictor) {
    CHECK_FATAL_RETURN_REMIX(env != NULL);
    CHECK_FATAL_RETURN_REMIX(q_ctx != NULL);
    CHECK_FATAL_RETURN_REMIX(predictor != NULL);
    UserEmbeddingProcessQueryCtx* curr_ctx =
        dynamic_cast<UserEmbeddingProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);

    ThreadData& td = TD(q_ctx);

    CDEBUG_LOG("begin to prepare session embedding request");
    int ret = predictor->recv_inference();
    if (ret != 0) {
        CWARNING_LOG("predictr recv inference failed.");
        return im::remix::REMIX_ERROR;
    }

    const baidu::paddle_serving::predictor::dnn::ResponseData& result_pb =
        curr_ctx->_sess_embd_res;
    if (result_pb.error_no() != 0) {
        CWARNING_LOG("predictor response code error[%d], will skip",
                     result_pb.error_no());
        return im::remix::REMIX_ERROR;
    }
    const baidu::paddle_serving::predictor::dnn::EmbeddingResult&
        embd_result = result_pb.results();
    if (embd_result.instance_error_no() != 0) {
        CWARNING_LOG("predictor response instance error[%d], will skip",
                     embd_result.instance_error_no());
        return im::remix::REMIX_ERROR;
    }
    CDEBUG_LOG("debug-str for session_embedding result. %s", result_pb.DebugString().c_str());

    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t UserEmbeddingProcessModule::prepare_request(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN_REMIX(env && q_ctx);
    UserEmbeddingProcessQueryCtx* curr_ctx = dynamic_cast<UserEmbeddingProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    if (g_switches_on(elastic_framework) && td.elastic_manager.elastic_id()) {
        uint32_t limit_time = td.elastic_manager.calc_limit_time(ELASTIC_CONTROL_MODULE::USER_EMBEDDING_MODULE);
        CDEBUG_LOG("elastic[%u] get userembedding timeout[%u]", td.elastic_manager.elastic_id(), limit_time);
    }
    // 判断是否为session 作用流量
    curr_ctx->_is_sess_embed_effected = is_valid_sess_embd_request(env, q_ctx);
    if (curr_ctx->_is_sess_embed_effected) {
        curr_ctx->_predictor = PredictorApi::instance().fetch_predictor(PREDICTOR_SESSION_NAME);
        curr_ctx->_sess_embd_prep_ret = prepare_session_embed_req(env, q_ctx, curr_ctx->_predictor);
        if (curr_ctx->_sess_embd_prep_ret != im::remix::REMIX_GO_ON) {
            CWARNING_LOG("Prepare session embedding data failed.");
        }
    } else {
        CDEBUG_LOG("not effect flow for session embedding");
    }
        
    if (g_switches_on(allow_assistq_both_stage)) {
        adv_list_t* pv_assistq_advlist = td.predictor_advlists["pv_assistq"];
        CHECK_WARNING_RETURN_REMIX(pv_assistq_advlist != NULL);
        pv_assistq_advlist->clear();
        for (auto model_info : td.pv_assistq_models) {
            advt_data_t* adv = td.adv_pool.allocate();
            if (adv == NULL) {
                CFATAL_LOG("adv pool allocate return null");
                return im::remix::REMIX_ERROR;;
            }
            adv->assistq_value[model_info.assistq_type].model_id = model_info.model_id;
            // 使用 assist_type 与 model_id 生成 key
            uint64_t cache_key = model_info.assistq_type << 32 | model_info.model_id;
            // 填充 com_idea_id
            adv->com_idea_id = cache_key;
            CDEBUG_LOG("user_embedding feedcpc_pv_assistq adv assistq_type[%u] model_id[%u]", 
                model_info.assistq_type, model_info.model_id);
            pv_assistq_advlist->insert_adv(adv);
        }
    }
    
    // 请求后处理user embedding逻辑保证异步
    if (FLAGS_use_user_embedding) {
        CDEBUG_LOG("user embedding process module handle_data begin!");
        if (get_ann_data(q_ctx) == 0){
            td._enable_relq = true;
            CDEBUG_LOG("_enable_relq true");
        }
        //user embedding 发
        if (g_switches_on(feedroiuserq_use_gst)) {
            td.userq_predictor->send(q_ctx);
        }
    }

    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t UserEmbeddingProcessModule::handle_response(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN_REMIX(env && q_ctx);
    UserEmbeddingProcessQueryCtx* curr_ctx = dynamic_cast<UserEmbeddingProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    // user embedding收
    if (FLAGS_use_user_embedding) {
        MriLatencyTracer mri_tracer(&USER_EMBEDDING);
        if (g_switches_on(feedroiuserq_use_gst)) {
            td.userq_predictor->recv(q_ctx);
        }
        CDEBUG_LOG("user embedding predictor_wait_time:%ld", curr_ctx->_predictor_wait_time.usec_elapsed());
    }

    // 异步接收观星返回
    if (curr_ctx->_is_sess_embed_effected) {
        if (curr_ctx->_sess_embd_prep_ret == im::remix::REMIX_GO_ON) {
            if(im::remix::REMIX_GO_ON != handle_session_embed_res(env, q_ctx, curr_ctx->_predictor)) {
                CWARNING_LOG("Handle session embedding response failed.");
            }
        }
        if (0 != PredictorApi::instance().free_predictor(curr_ctx->_predictor)) {
            CFATAL_LOG("free predictor failed.");
        }
    } else {
        CDEBUG_LOG("not effect flow for session embedding");
    }

    if (g_switches_on(asplog_record_latency)) {
        td.elastic_manager.record_latency(ELASTIC_CONTROL_MODULE::USER_EMBEDDING_MODULE);
    }

    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t UserEmbeddingProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::user_embedding_process_register_monitor(), 
            im::remix::REMIX_ERROR,
            "failed to regieter monitor for user_embedding_process");

    return im::remix::REMIX_GO_ON;
}

int UserEmbeddingProcessModule::expect_run_time() {
    return 0;
}

} // namespace as
} // namespace feed
/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
