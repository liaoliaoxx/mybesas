#include <base/string_printf.h>
#include <bes_proxy_nanoservice.h>
#include <pb_to_json.h>
#include "feedproxy_process_module.h"
#include "remix_transport.h"
#include "upin_process_module.h"
#include "usercenter_process_module.h"
#include "req_process_module.h"
#include "feedas_thread_data.h"
#include "data_manager_module.h"
#include "feedas_ubmonitor.h"
#include "feedas_gflags.h"
#include "feedas_dict.h"
#include "feedas_defines.h"
#include "feedas_lib_md5.h"
#include "query_package.pb.h"
#include "feedas_debugpf_api.h"
#include "strategy_plugin_manager.h"
#include <xbuiltin/DictV2.h>
#include "feedas_fengsui.h"
#include "feedas_utils.h"
#include "time.h"
#include <sys/time.h>
#include <math.h>
#include <map>
#include "redis_process_module.h"
#include "predict_schema_extractor.h"
#include "xbox_tieba_cuid_ignore_ads.pb.h"
#include "bes_package_name_appid_dict.pb.h"
#include "bes_looklike_crowds_dict.pb.h"
#include "bsl/var/GbkJsonDeserializer.h"
#include "intentservice_process_module.h"
#include "pa_pre_process_module.h"
#include "pa_bdrp_process_module.h"
#include "feed_rta_read_module.h"
#include "rtaserver_process_module.h"
#include "pa_constants.h"
#include "style_optimization_request.pb.h"
#include "redis_cluster_process_module.h"
#include "redis_cluster_manager.h"
#include "style_process.h"
#include "fea_util.h"
#include "tianlu_interface.pb.h"
#include "sonar.h"
#include "sonar_handler.h"
#include "redis_helper.h"
#include <constant_def.h>
#include "nl_redis_writer.h"

#define MOD_NAME "FeedProxyProcessModule"

namespace feed {
namespace feedas {

char OCPC_API_DICT[] = "ocpc_api_dict";
char FEED_INTENT_TITLE_MAP[] = "feed_intent_title_map";
char MEG_USER_TRADE_DICT[] = "user_trade_meg";
char PA_HUITU_IC_TPL_DICT[] = "pa_huitu_ic_tpl_dict";
char DEVICE_BRAND_FORMAT_DICT[] = "device_brand_format_dict";
char SMART_TITLE_USER[] = "smart_title_user";

char VC_DEVICE_COMPANY_DICT[] = "vc_device_company_dict";
char VC_COMPANY_USER_DICT[] = "vc_company_user_dict";
char BES_RTA_BID_USERID_DICT[] = "bes_rta_bid_userid_dict";

char BES_LEVEL_ACT_APPLIST[] = "bes_level_act_applist";
char REMARKET_HIERARCHY_TRIGGER_DICT[] = "remarket_hierarchy_trigger_dict";

const uint32_t device_brand_id_default = 10;
const uint32_t sdk_app_max_num = 64;
static const uint32_t REALTIME_APP_IAD_ID_POS_SHIFT = 6;
static const uint64_t REALTIME_APP_IAD_ID_POS_MASK = 0x3F;
static const char* SDK_ACCESS_TYPE_API = "4";
const char* const BES_ANN_INFO_CLIQUE_GRAPH_USERVEC_NAME = "clique_graph_uservec";
const char* const BES_ANN_INFO_CLIQUE_GRAPH_SCENEVEC_NAME = "clique_graph_scenevec";
const char* const BES_ANN_INFO_CLIQUE_GRAPH_SCENEVEC_CLK_NAME = "clique_graph_scenevec_clk";
const char* const BES_ANN_INFO_CLIQUE_GRAPH_SCENEVEC_CONV_NAME = "clique_graph_scenevec_conv";
const char* const BES_ANN_INFO_CLIQUE_GRAPH_SCENEVEC_DEEPCONV_NAME = "clique_graph_scenevec_deepconv";
const char* const BES_ANN_INFO_CLIQUE_GRAPH_SCENEVEC_CPT_NAME = "clique_graph_scenevec_cpt";
const char* const BES_ANN_INFO_CLIQUE_GRAPH_QUERYQ_NAME = "clique_graph_queryq";
const char* const TRIGGER_SIGANAL_NEW_DEVICE_TYPE_NAME = "new_device";
const char* const BES_U2I_MEGA_USERVEC_NAME = "u2i_mega_model_uservec";
const char* const BES_U2I_MEGA_USERVEC_SCENE_NAME = "u2i_mega_model_uservec_scene";

MODULE_REGISTER(FeedProxyProcessModule);

// 为PDSQ获取用户特征时需要的常量
static const int SESS_SEQBUF_SIZE = 1024 * 8;
static const int TERM_LIST_NEED_NUM = 40;
static const uint32_t Q_FACTOR = 1000000;
const uint32_t CACHE_LEVEL = 100;

using im::remix::remix_ret_t;
using im::remix::REMIX_GO_ON;
using im::remix::REMIX_ERROR;
using im::remix::Environment;
using im::remix::QueryContext;

// 2018-12-13，用于激励视频下载量和评论数的计算, add by hengleike
static const uint64_t FIXED_TIME = 1539100800;

const size_t NUM_FIELDS = 5;

bool entity_show_time_compare(EntityEshowClickItem const& left, EntityEshowClickItem const& right) {
    return left.eshow_time > right.eshow_time;
}

bool bidword_compare_for_intentservice(UserIntentRewriteItem const & left, UserIntentRewriteItem const & right) {

    float l_cpm = left.predict_cpm;
    float r_cpm = right.predict_cpm;
    CDEBUG_LOG("left bidword[%s] predict_cpm[%f] and right bidword[%s] "
                "predict_cpm[%f]", left.rewrite_intent.c_str(), l_cpm, right.rewrite_intent.c_str(), r_cpm);
    return l_cpm > r_cpm;
}

bool bidword_compare_for_goldengate(IntentInfoAs const & left, IntentInfoAs const & right) {

    float l_pvr = left.pvr;
    float r_pvr = right.pvr;

    float l_score = left.score;
    float r_score = right.score;
    
    CDEBUG_LOG("left bidword[%s] score[%f] and right bidword[%s] "
            "score[%f]", left.query.c_str(), l_score, right.query.c_str(), r_score);
    return l_score > r_score;

}

// check if the id hits the uc_adv_is_not_trueview_list
bool showninfo_hit_non_trueview(uint64_t id, std::string field, im::remix::QueryContext* q_ctx) {
    std::string fields[NUM_FIELDS] = {"winfoid", "userid", "ideaid", "title_sign", "brand_sign"};
    bool field_is_valid = false;
    for (size_t i = 0; i < NUM_FIELDS; i++) {
        if (fields[i] == field) {
            field_is_valid = true;
        }
    }
    if (!field_is_valid) {
        CWARNING_LOG("field[%s] is invalid", field.c_str());
        return false;
    }
    UserCenterProcessQueryCtx *usercenter_ctx = dynamic_cast<UserCenterProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    if (usercenter_ctx == NULL) {
        CWARNING_LOG("usercenter_ctx is NULL");
        return false;
    } else {
        std::vector<feed::usercenter::Adv>& uc_adv_is_not_trueview_list = usercenter_ctx->get_uc_adv_is_not_true_view_list();
        CDEBUG_LOG("uc_adv_is_not_trueview_list size[%lu]", uc_adv_is_not_trueview_list.size());
        if (uc_adv_is_not_trueview_list.size() > 0) {
            for (std::vector<feed::usercenter::Adv>::iterator it_not_trueview = uc_adv_is_not_trueview_list.begin();
                   it_not_trueview != uc_adv_is_not_trueview_list.end(); it_not_trueview++ ) {
                if (field == std::string("winfoid")) {
                    uint64_t winfoid = it_not_trueview->winfoid();
                    if (winfoid != 0 && winfoid == id) {
                        CDEBUG_LOG("winfoid[%lu] hit non_trueview_list", winfoid);
                        return true;                    
                    }
                }
                if (field == std::string("userid")) {
                    uint32_t userid = it_not_trueview->userid();
                    if (userid != 0 && userid == static_cast<uint32_t>(id & 0xffffffff)) {
                        CDEBUG_LOG("userid[%u] hit non_trueview_list", userid);
                        return true;
                    }
                }
                if (field == std::string("ideaid")) {
                    uint64_t ideaid = it_not_trueview->ideaid();
                    if (ideaid != 0 && ideaid == id) {
                        CDEBUG_LOG("ideaid[%lu] hit non_trueview_list", ideaid);
                        return true;
                    }
                }
                if (field == std::string("title_sign")) {
                    uint64_t title_sign = it_not_trueview->title_sign();
                    if (title_sign != 0 && title_sign == id) {
                        CDEBUG_LOG("title_sign[%lu] hit non_trueview_list", title_sign);
                        return true;
                    }
                }
                if (field == std::string("brand_sign")) {
                    uint64_t brand_sign = it_not_trueview->brand_sign();
                    if (brand_sign != 0 && brand_sign == id) {
                        CDEBUG_LOG("brand_sign[%lu] hit non_trueview_list", brand_sign);
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

void FeedProxyProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);

    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    notice_log.appendf("proxy_ip=%s ", _proxy_ip.c_str());
    notice_log.appendf("proxy_valid=%d ", _is_proxy_valid);
    notice_log.appendf("proxy_res=%lu ", td.proxy_res_adv_num);
    std::string detail_info;
    get_time_detail_info(detail_info);
    notice_log.appendf("proxy_tt=%s ", detail_info.c_str());

    if (g_switches_on(enable_add_getui_applist)) {
        notice_log.appendf("getui=%u|%u|%u|%u|%u|%u ",
            td._sdk_applist_flag, td._mtj_applist_flag, td._getui_applist_flag, td._sdk_applist_num,
            td._mtj_applist_num, td._getui_applist_num);
    }

    if (FLAGS_enable_geed && g_switches_on(enable_geed)) {
        notice_log.appendf("gd_res=%d ", td.gd_res_adv_num);
    }

    notice_log.appendf("proxy_in_num=%d|%d|%d|%d ", _bs_intent_trigger_size_t.query_list_size,
            _bs_intent_trigger_size_t.package_list_size,
            _bs_intent_trigger_size_t.search_keyword_list_size,
            _bs_intent_trigger_size_t.intent_keyword_size);

    notice_log.appendf("ui=%u|%u|%u|0|%u ", td.user_intention_merged_list.size(), td.user_intention_ad_list.size(),
            td.user_intention_query_list.size(), td.user_intention_app_list.size());

    if (g_switches_on(global_bid_adjustment_notice_exp)) {
        notice_log.appendf("gba=(%u) ", TD(q_ctx).global_bid_adjustment_num);
    }
    
    if (g_switches_on(enable_user_understand_signal_xbox) && td._device_first_pv_interval_days >= 0
            && td._device_first_pv_interval_days <= PD()->global_params_conf->new_device_signal_max_interval_days()) {
        td.notice_log_buffer.appendf("newd=%d ", td._device_first_pv_interval_days);
    }
    if (g_switches_on(enable_u2i_mega_proxy_notice)){
        CDEBUG_LOG("u2ip=%lu|%lu|%lu",td._mega_proxy_userscene_cnt0, td._mega_proxy_userscene_cnt1, td._mega_proxy_userscene_cnt2);
        notice_log.appendf("u2ip=%lu|%lu|%lu ",td._mega_proxy_userscene_cnt0, td._mega_proxy_userscene_cnt1, td._mega_proxy_userscene_cnt2);
    }
    return;
}
// 添加监控项
void FeedProxyProcessQueryCtx::record_monitor_items(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);

    ThreadData& td = TD(q_ctx);
    FEEDAS_ADD_MONITOR(ubmonitor::FEEDPROXY_ADV_NUM, td.proxy_res_adv_num);
    FEEDAS_ADD_MONITOR(ubmonitor::FEEDPROXY_PROCESS_TIME, _mod_query_time.usec_elapsed());
    return;
}

remix_ret_t FeedProxyProcessModule::register_conf() {
    return REMIX_GO_ON;
}

remix_ret_t FeedProxyProcessModule::register_dict() {
    return REMIX_GO_ON;
}

remix_ret_t FeedProxyProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::feedproxy_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to register monitor for feedproxy_process");
    return REMIX_GO_ON;
}

remix_ret_t FeedProxyProcessModule::prepare_request(Environment* env, QueryContext* q_ctx) {
    CHECK_WARNING_RETURN_REMIX(env != NULL && q_ctx != NULL);
    // fill up feedproxy request
    MriLatencyTracer mri_tracer(&FEEDPROXY_REQ);
    feed::feedproxy::FeedProxyRequest* feedproxy_request = nullptr;
    feed::feedproxy::FeedProxyResponse* feedproxy_response = nullptr;
    auto* arena = bes::proxy::get_arena(TD(q_ctx).besproxy_nanosvr_qctx.context());
    if (FLAGS_enable_pb3_arena && arena) {
        feedproxy_request = ::google::protobuf::Arena::CreateMessage<feed::feedproxy::FeedProxyRequest>(arena);
        feedproxy_response = ::google::protobuf::Arena::CreateMessage<feed::feedproxy::FeedProxyResponse>(arena);
        CDEBUG_LOG("CreateMessage FeedProxyRequest:%p FeedProxyResponse:%p", 
                feedproxy_request, feedproxy_response);
    } else {
        feedproxy_request = dynamic_cast<feed::feedproxy::FeedProxyRequest*>(
                q_ctx->alloc_message(_request_message_name));
    }

    if (feedproxy_request == NULL) {
        CFATAL_LOG("feedproxy_request is null, alloc message or dynamic cast failed");
        return REMIX_ERROR;
    }

    if ((TD(q_ctx).aspreq_data.bes_stra.is_bes_level_req) ||
        (g_switches_on(flow_level_frame_v1) && TD(q_ctx).aspreq_data.bes_stra.is_flow_level_req)) {
        tu_ignore_bs_trigger(q_ctx);
    }
    
    make_feedproxy_request(q_ctx, feedproxy_request);

    ////////// FETE_TRACE_LOG //////////
    if (FLAGS_qa_fete_trace) {
        print_fete_trace_log(TD(q_ctx).aspreq_data.qid_64, "bsproxy", FETE_TRACE_REQUEST, feedproxy_request);
    }
    ////////// FETE_TRACE_LOG //////////

    im::rpc::GSTRpcController* cntl = NULL;
    if (FLAGS_besas_enable_main_sf) {
        cntl = new (std::nothrow) im::rpc::GSTRpcController();
        get_self_context(q_ctx)->_proxy_cntl = cntl;
    } else {
        cntl = q_ctx->alloc_rpc_controller();
    }

    if (cntl == NULL) {
        CFATAL_LOG("cntl is null, alloc rpc controller failed");
        return REMIX_ERROR;
    }

    cntl->set_partition(0);
    cntl->set_qid(TD(q_ctx).aspreq_data.qid_64);
    set_feedproxy_ovlexp(cntl, q_ctx);

    if (FLAGS_enable_pb3_arena) {
        get_self_context(q_ctx)->add_request(cntl, feedproxy_request, feedproxy_response);
    } else {
        add_request(q_ctx, cntl, feedproxy_request);
    }

    if (g_switches_on(feedbs_send_receive_time)) {
        get_self_context(q_ctx)->_proxy_begin_timestamp = get_us_time();
        CDEBUG_LOG("init proxy interact timestamp");
    }

    if (g_switches_on(check_looklike_crowd)) {
        feedproxy_request->mutable_feed_info();
        feed::feedproxy::FeedInfo *feed_info = feedproxy_request->mutable_feed_info();
        const int64_t need_check_crowd_id = PD()->global_params_conf->need_check_crowd_id();
        if (feed_info) {
            for (int it_index = 0; it_index < feed_info->looklike_crowds_size(); ++it_index) {
                feed::LooklikeInfo* looklike_item = feed_info->mutable_looklike_crowds(it_index);
                if (looklike_item && looklike_item->has_id() && need_check_crowd_id == looklike_item->id()) {
                    TD(q_ctx).c_stat |= TO_PROXY_HAVE_EXLUDE_CROWDID;
                }
            }
        }
        CDEBUG_LOG("proxy c_stat:%d", TD(q_ctx).c_stat);
    }

    feed::feedproxy::FeedInfo *feed_info = feedproxy_request->mutable_feed_info();
    NearlineOptions op;
    if (0 == op.load(TD(q_ctx))) {
        feed_info->set_cache_lookalike_tag(op.similar_pop_tag());
    }
    return REMIX_GO_ON;
}

void FeedProxyProcessModule::normalize_title(const std::string& ori_title,
        std::string& normalized_title, const uint32_t mt_id) {
    if (!normalized_title.empty()) {
        CWARNING_LOG("normalized_title is not empty!");
    }
    yacl::YaclConfPtr<TitleNormalizeConf>& title_normalize_conf = 
        PD()->title_normalize_conf;
    uint32_t verison = PD()->global_params_conf->title_normalize_version();
    int title_normalize_conf_size = title_normalize_conf->title_normalize_ver_conf_size();
    CDEBUG_LOG("feed normalize title: title_normalize_conf_size[%d]", title_normalize_conf_size);
    std::string cur_title = ori_title;
    std::string last_title;
    const int MAX_LOOP = 10;
    const int MIN_TITLE_LEN = 6;
    for (int i = 0; i < title_normalize_conf_size; ++i) {
        const TitleNormalizeVerConf& title_norm_ver_conf = title_normalize_conf->
            title_normalize_ver_conf(i);
        if (verison != title_norm_ver_conf.version()) {
            continue;
        }
        std::string ori_str = title_norm_ver_conf.ori_str();
        if (ori_str.empty()) {
            continue;
        }
        if (ori_str[0] != '\\' && std::string::npos == cur_title.find(ori_str)) {
            continue;
        }
        std::string replace_str = title_norm_ver_conf.replace_str();
        boost::regex reg(ori_str);
        int loop_times = 0;
        while (loop_times < MAX_LOOP) {
            ++loop_times;
            last_title = cur_title;
            CDEBUG_LOG("feed normalize title: ori_str[%s], replace_str[%s]", ori_str.c_str(), replace_str.c_str());
            cur_title = boost::regex_replace(cur_title, reg, replace_str);
            if (last_title == cur_title) {
                break;
            }
        }

        if (loop_times >= MAX_LOOP) {
            CWARNING_LOG("feed normalize title: ori_str[%s], replace_str[%s] too many times!",
                    ori_str.c_str(), replace_str.c_str());
        }
    }
    
    cur_title.erase(0, cur_title.find_first_not_of(" "));
    cur_title.erase(cur_title.find_last_not_of(" ") + 1);

    if (cur_title.length() > MIN_TITLE_LEN && cur_title[cur_title.length() - 1] == '.' &&
            cur_title[cur_title.length() - 2] != '.') {
        cur_title.erase(cur_title.length() - 1, cur_title.length());
    }

    normalized_title = cur_title;
    if (cur_title.length() > ori_title.length()) {
        int title_length_limit_conf_size = title_normalize_conf->title_length_limit_conf_size();
        for (int i = 0; i < title_length_limit_conf_size; ++i) {
            const TitleLengthLimitConf& title_len_limit_conf = 
                title_normalize_conf->title_length_limit_conf(i);
            if (mt_id == title_len_limit_conf.mt_id()) {
                if (cur_title.length() > title_len_limit_conf.length_limit()) {
                    CDEBUG_LOG("feed normalize title: cur_title[%s] is too long, so not replace", 
                            cur_title.c_str());
                    normalized_title = ori_title;
                }
                break;
            }
        }
    }

    CDEBUG_LOG("feed normalize title: ori_title[%s], normalized_title[%s]", ori_title.c_str(), normalized_title.c_str());
    return;
}

remix_ret_t parse_bes_pv_get_response(int& bes_deviceid_pv,
        const std::string& redis_key, const baidu::rpc::RedisResponse& redis_response) {
    // 验证返回数据类型
    const baidu::rpc::RedisReply& first_reply = redis_response.reply(0);
    if (first_reply.is_nil()) {
        CDEBUG_LOG("key[%s] isn't in redis", redis_key.c_str());
        bes_deviceid_pv = 1;
    } else {
        if (!first_reply.is_string()) {
            CWARNING_LOG("expect key[%s] resply type string, actual[%d]",  redis_key.c_str(), first_reply.type());
            return REMIX_ERROR;
        }
        bes_deviceid_pv = atoi(first_reply.data().as_string().c_str()) + 1;
        CDEBUG_LOG("bes_deviceid_pv[%lu] get ok!", bes_deviceid_pv);
    }
    return REMIX_GO_ON;
}

remix_ret_t cal_bes_pv_get_group(im::remix::QueryContext *q_ctx) {
    CHECK_FATAL_RETURN_REMIX(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    if (!td.bes_deviceid_pv) {
        CWARNING_LOG("td bes_deviceid_pv error");
        return REMIX_ERROR;
    }
    int bes_deviceid_pv = td.bes_deviceid_pv;
    if (bes_deviceid_pv > 600) {
        td.bes_deviceid_pv_group10 = 60;
        td.bes_deviceid_pv_group100 = 6;
    }
    if (bes_deviceid_pv <= 600 && bes_deviceid_pv >= 0) {
        td.bes_deviceid_pv_group10 = bes_deviceid_pv / 10;
        td.bes_deviceid_pv_group100 = bes_deviceid_pv / 100;
    }
    CDEBUG_LOG("redis_cluster_post_process_module bes_deviceid_pv:[%d], bes_deviceid_pv_group10:[%d], bes_deviceid_pv_group100:[%d]",
            td.bes_deviceid_pv, td.bes_deviceid_pv_group10, td.bes_deviceid_pv_group100);
    return REMIX_GO_ON;
}

remix_ret_t handle_bes_pv_get_response(im::remix::QueryContext *q_ctx) {
    CHECK_FATAL_RETURN_REMIX(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
 
    RedisClusterProcessQueryCtx* curr_ctx = dynamic_cast<RedisClusterProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, RedisClusterProcessModule));
    CHECK_FATAL_RETURN_REMIX(curr_ctx != NULL);
    if (!curr_ctx->_bes_pv_redis_get_send_succ) {
        return REMIX_GO_ON;
    }
    //已经获取到了不需要再次获取
    if (curr_ctx->_bes_pv_redis_parse_succ) {
        return REMIX_ERROR;
    }
    try {
        bool ret = feed::feedbs::RedisClusterManager::instance()->recv_response(
        &curr_ctx->_redis_get_request, &curr_ctx->_redis_get_response, &curr_ctx->_redis_get_cluster_controller,
        &curr_ctx->_redis_get_cluster_elapse);
        if (ret) {
            if (parse_bes_pv_get_response(td.bes_deviceid_pv, curr_ctx->_pv_key, curr_ctx->_redis_get_response) != REMIX_GO_ON) {
                return REMIX_ERROR;
            }
        } else {
            CWARNING_LOG("failed execute recv_response redis_pv_key[%s]", curr_ctx->_pv_key.c_str());
        }
        curr_ctx->_bes_pv_redis_parse_succ = true;
        if (g_switches_on(enable_bes_deviceid_pv_group)) {
            cal_bes_pv_get_group(q_ctx);
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("other except");
    }
    return REMIX_GO_ON;
}

remix_ret_t FeedProxyProcessModule::handle_response(Environment* env, QueryContext* q_ctx) {
    MriLatencyTracer mri_tracer(&FEEDPROXY_PARSE);

    CHECK_WARNING_RETURN_REMIX(env != NULL && q_ctx != NULL);
    if (g_switches_on(feedbs_send_receive_time)) {
        get_self_context(q_ctx)->_proxy_end_timestamp = get_us_time();
        CDEBUG_LOG("finish proxy interact timestamp");
    }

    ThreadData& td = TD(q_ctx);
    uint32_t src_id = td.aspreq_data.src_id[0];
    ::google::protobuf::RpcController* rpc_cntl = NULL;
    feed::feedproxy::FeedProxyResponse* feedproxy_response = dynamic_cast<feed::feedproxy::FeedProxyResponse*>(
                get_response(q_ctx, 0, &rpc_cntl));

    im::rpc::GSTRpcController* cntl = dynamic_cast<im::rpc::GSTRpcController*>(rpc_cntl);
    if (feedproxy_response == NULL || cntl == NULL) {
        CWARNING_LOG("feedproxy_response or cntl is null src[%u]", src_id);
        return REMIX_ERROR;
    }

    if (g_switches_on(asplog_record_latency)) {
        td.elastic_manager.set_latency(ELASTIC_CONTROL_MODULE::FEEDPROXY_MODULE, cntl);
    }

    // 记录bs_ip
    get_self_context(q_ctx)->_proxy_ip =
        STR_DEFAULT(cntl->get_downstream_peer_ip(), "");

    // 失败，直接return
    if (cntl->Failed()) {
        CWARNING_LOG("feedproxy handle response failed, proxy_ip[%s] msg[%s] src[%u]",
                get_self_context(q_ctx)->_proxy_ip.c_str(),
                cntl->ErrorText().c_str(),
                src_id);

        td._req_feedproxy_fail = 1;
        return REMIX_ERROR;
    }

    get_self_context(q_ctx)->_is_proxy_valid = true;
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "proxy_parse_feedproxy_response");
    // 处理正确的返回
    CDEBUG_LOG("feedproxy_response[%s]", feedproxy_response->DebugString().c_str());

    ////////// FETE_TRACE_LOG //////////
    if (FLAGS_qa_fete_trace) {
        print_fete_trace_log(TD(q_ctx).aspreq_data.qid_64, "bsproxy", FETE_TRACE_RESPONSE, feedproxy_response);
    }
    ////////// FETE_TRACE_LOG //////////

    parse_feedproxy_response(q_ctx, feedproxy_response);

    END_FUNC_TIME_TRACKER(q_ctx, "proxy_parse_feedproxy_response");

    return REMIX_GO_ON;
}

void FeedProxyProcessModule::get_bidword_size_of_multiSources(
    im::remix::QueryContext* q_ctx,
    const conf::SrcConfig* src_config,
    uint32_t& cur_num_of_intent_query_bidword,
    uint32_t& cur_num_of_intent_title_bidword, 
    uint32_t& cur_num_of_bidword_from_goldengate) {

    ThreadData& td = TD(q_ctx);

    double conf_intent_query_bidword_ratio = src_config->intent_bidword_ratio();
    double conf_intent_bidword_ratio = src_config->intent_intentservice_bidword_ratio();
    conf_intent_query_bidword_ratio = conf_intent_query_bidword_ratio <= 1.0 ? conf_intent_query_bidword_ratio : 1.0;
    conf_intent_bidword_ratio = conf_intent_bidword_ratio <= 1.0 ? conf_intent_bidword_ratio : 1.0;

    uint32_t conf_max_num = src_config->max_num_of_bidword();
    uint32_t num_of_intent_query_bidword = td.user_query_bidword_list.size(); 
    uint32_t num_of_intent_title_bidword = td.user_title_bidword_list.size(); 
    uint32_t num_of_bidword_from_goldengate = td.query_list.size(); 

    cur_num_of_intent_query_bidword = num_of_intent_query_bidword;
    cur_num_of_intent_title_bidword = num_of_intent_title_bidword;
    cur_num_of_bidword_from_goldengate = num_of_bidword_from_goldengate;

    CDEBUG_LOG("intent_query_bidword_ratio [%f], intent_bidword_ratio [%f], max_num_of_bidword [%u]",
                                                    conf_intent_query_bidword_ratio, conf_intent_bidword_ratio, conf_max_num);

    CDEBUG_LOG("intent_query_bidword_num [%u], intent_title_bidword_num [%u], goldengate_bidword_num [%u], max_num_of_bidword [%u]",
                        cur_num_of_intent_query_bidword, cur_num_of_intent_title_bidword, cur_num_of_bidword_from_goldengate, conf_max_num);


    if (num_of_intent_query_bidword + num_of_intent_title_bidword + num_of_bidword_from_goldengate >= conf_max_num) {
        uint32_t truncated_num_of_intent_query_bidword = (uint32_t)(conf_max_num * conf_intent_bidword_ratio * conf_intent_query_bidword_ratio);
        cur_num_of_intent_query_bidword = 
            truncated_num_of_intent_query_bidword > num_of_intent_query_bidword ? num_of_intent_query_bidword : truncated_num_of_intent_query_bidword;

        uint32_t truncated_num_of_intent_title_bidword = (uint32_t)(conf_max_num * conf_intent_bidword_ratio - cur_num_of_intent_query_bidword);
        cur_num_of_intent_title_bidword = 
            truncated_num_of_intent_title_bidword > num_of_intent_title_bidword ? num_of_intent_title_bidword : truncated_num_of_intent_title_bidword;

        uint32_t truncated_num_of_bidword_from_goldengate = (uint32_t)(conf_max_num - cur_num_of_intent_query_bidword - cur_num_of_intent_title_bidword);
        cur_num_of_bidword_from_goldengate = 
            truncated_num_of_bidword_from_goldengate > num_of_bidword_from_goldengate ? num_of_bidword_from_goldengate : truncated_num_of_bidword_from_goldengate;
    }

}

void FeedProxyProcessModule::tu_ignore_bs_trigger(QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    KaiwuProcessQueryCtx* kaiwu_ctx = dynamic_cast<KaiwuProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
    if (kaiwu_ctx == NULL) {
        CFATAL_LOG("kaiwu ctx is null");
        return;
    }
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (intent_ctx == NULL) {
        CFATAL_LOG("intent ctx is null");
        return;
    }
    if (aspreq_data.bes_stra.ignore_bs_trigger & TU_IGNORE_MATCH_TYPE_LBS) {
        if (g_switches_on(add_new_intent) && td._is_req_intent) {
            intent_ctx->_kaiwu_attr.kaiwu_user_locations.Clear();
        } else {
            kaiwu_ctx->_kaiwu_attr.kaiwu_user_locations.Clear();
        }
        CDEBUG_LOG("ingore_bs_trigger is [%u], ignore match_type_lbs", 
                aspreq_data.bes_stra.ignore_bs_trigger);
    }
    if (aspreq_data.bes_stra.ignore_bs_trigger & TU_IGNORE_MATCH_TYPE_LOOKLIKE) {
        if (g_switches_on(add_new_intent) && td._is_req_intent) {
            intent_ctx->_looklike_crowds.clear();
        } else {
            kaiwu_ctx->_looklike_crowds.clear();
        }
        CDEBUG_LOG("ingore_bs_trigger is [%u], ignore match_type_looklike", 
                aspreq_data.bes_stra.ignore_bs_trigger);
    }
    if (aspreq_data.bes_stra.ignore_bs_trigger & TU_IGNORE_MATCH_TYPE_SEARCH_KEYWORDS) {
        td.search_keyword_list.clear();
        CDEBUG_LOG("ingore_bs_trigger is [%u], ignore match_type_search_keywords", 
                aspreq_data.bes_stra.ignore_bs_trigger);
    }
    return;
}

char BES_PACKAGE_NAME_APPID_DICT[] = "bes_package_name_appid_dict";
char AUTO_MEDIA_MININGTYPE_USERID_DICT[] = "automedia_miningtype_userid_dict";
char BES_REMARK_TAG_DICT[] = "bes_remark_tag_dict";
char BES_REMARK_INSTALLED_IADEX_DICT[] = "bes_remark_installed_iadex_dict";
extern char BES_NEWSTYLE_MT_WHITELIST_DICT[];
char BES_REMARK_TU_BLACKLIST[] = "bes_remark_tu_blacklist";
void FeedProxyProcessModule::make_feedproxy_request(QueryContext* q_ctx,
        feed::feedproxy::FeedProxyRequest* feedproxy_request) {
    if (q_ctx == NULL || feedproxy_request == NULL) {
        CFATAL_LOG("q_ctx or feedproxy request is null");
        return;
    }
    ThreadData& td = TD(q_ctx);

    UpinProcessQueryCtx* upin_ctx = dynamic_cast<UpinProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    UserCenterProcessQueryCtx* uc_ctx = dynamic_cast<UserCenterProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    if (upin_ctx == NULL || uc_ctx == NULL) {
        CFATAL_LOG("upin ctx or uc_ctx is null");
        return;
    }

    KaiwuProcessQueryCtx* kaiwu_ctx = dynamic_cast<KaiwuProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
    if (kaiwu_ctx == NULL) {
        CFATAL_LOG("kaiwu ctx is null");
        return;
    }
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (intent_ctx == NULL) {
        CFATAL_LOG("intent ctx is null");
        return;
    }

    ReqProcessQueryCtx* req_q_ctx = dynamic_cast<ReqProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
    if (req_q_ctx == NULL) {
        CFATAL_LOG("req process ctx is null");
        return;
    }

    PaPreProcessQueryCtx* pa_ctx = dynamic_cast<PaPreProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, PaPreProcessModule));
    if (pa_ctx == nullptr) {
        CFATAL_LOG("pa_ctx is null");
        return;
    }
    PaBdrpProcessQueryCtx* pa_bdrp_ctx = dynamic_cast<PaBdrpProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, PaBdrpProcessModule));
    if (pa_bdrp_ctx == nullptr) {
        CFATAL_LOG("pa_bdrp_ctx is null");
        return;
    }

    const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();

    // set qid
    feedproxy_request->set_qid(td.aspreq_data.qid_64);
    // 1. common info
    feed::feedproxy::CommonInfo* common_info = feedproxy_request->mutable_common_info();
    if (!common_info) {
        CFATAL_LOG("common_info is null");
        return;
    }

    // add srid
    for (int i = 0; i < td.aspreq_data.src_num; i++) {
        common_info->add_src_id(td.aspreq_data.src_id[i]);
        // add cmatch
        common_info->add_cmatchs(td.aspreq_data.cmatch[i]);
    }

    if (g_switches_on(is_pa_prod_vv2h)) {
        for (const auto& cmatch : PD()->pa_mt_trans_conf->pa_prod_vv2h_cmatch_list()) {
            if (td.aspreq_data.cmatch[0] == cmatch) {
                td.is_cmatch_enable_pa_prod_vv2h = true;
                CDEBUG_LOG("cmatch[%i] enable pa prod vv2h.", cmatch);
                break;
            }
        }
    }

    // set cuid
    if (g_switches_on(user_search_info)) {
        if (td.aspreq_data.is_app_req && td.aspreq_data.mob_cuid[0] != 0) {
            // cuid
            common_info->set_cuid(td.aspreq_data.mob_cuid);
            CDEBUG_LOG("set proxy request cuid:%s", td.aspreq_data.mob_cuid);

            if (g_switches_on(enable_bes_req_dump)) {
                baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                add_req_id->set_stage(AS_PROXY);
                add_req_id->set_id_type(DUMP_CUID);
                add_req_id->set_id_value(feedproxy_request->common_info().cuid());
                CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
            }
        }
    }

    // baidu id
    if (td.aspreq_data.baidu_id[0] != 0) {
        common_info->set_baidu_id(td.aspreq_data.baidu_id);
        CDEBUG_LOG("set proxy request baidu_id:%s", td.aspreq_data.baidu_id);

        if (g_switches_on(enable_bes_req_dump)) {
            baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
            add_req_id->set_stage(AS_PROXY);
            add_req_id->set_id_type(DUMP_BAIDU_ID);
            add_req_id->set_id_value(feedproxy_request->common_info().baidu_id());
            CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
        }
    }

    // set passport_id
    if (td.aspreq_data.passport_user_id > 0) {
        std::string* mutable_passport_id = common_info->mutable_passport_id();
        if (mutable_passport_id) {
            base::string_printf(mutable_passport_id, "%lu", td.aspreq_data.passport_user_id);
        }

        if (g_switches_on(enable_bes_req_dump)) {
            baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
            add_req_id->set_stage(AS_PROXY);
            add_req_id->set_id_type(DUMP_PASSPORT_ID);
            add_req_id->set_id_value(feedproxy_request->common_info().passport_id());
            CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
        }
    }

    //set passport_user_id_ums
    if (td.aspreq_data.passport_user_id_ums > 0) {
        std::string* mutable_passport_id_ums = common_info->mutable_passport_user_id_ums();
        if (mutable_passport_id_ums) {
            base::string_printf(mutable_passport_id_ums, "%lu", td.aspreq_data.passport_user_id_ums);
            CDEBUG_LOG("set proxy request passprt_id_ums:%lu", td.aspreq_data.passport_user_id_ums);
        }

        if (g_switches_on(enable_bes_req_dump)) {
            baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
            add_req_id->set_stage(AS_PROXY);
            add_req_id->set_id_type(DUMP_PASSPORT_ID_UMS);
            add_req_id->set_id_value(feedproxy_request->common_info().passport_user_id_ums());
            CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
        }
    }

    // set age
    if (g_switches_on(uas_info_update)) {
        if (td.new_age_v2_id != 0) {
            common_info->set_age(td.new_age_v2_id);
            CDEBUG_LOG("proxy use new_age_v2_id = [%u]", td.new_age_v2_id);
        } else {
            common_info->set_age(td.age_v2_id);
            CDEBUG_LOG("proxy use age_v2_id = [%u]", td.age_v2_id);
        }
    } else {
        if (td.new_age_id != 0) {
            common_info->set_age(td.new_age_id);
        } else {
            common_info->set_age(td.age_id);
        }
    }

    // set gender
    if (g_switches_on(kaiwu_user_gender)) {
        CDEBUG_LOG("proxy feedbs choose set_gender on");
          if (wise_dt_attr_info.gender_id != 0 || kaiwu_ctx->_kaiwu_gender == 0){
              common_info->set_gender(wise_dt_attr_info.gender_id);
              CDEBUG_LOG("proxy use upin_gender = [%u]", wise_dt_attr_info.gender_id);
          } else {
              if (kaiwu_ctx->_kaiwu_gender == KAIWU_GENDER_IS_MALE) {
              CDEBUG_LOG("proxy use kaiwu_geder = [%u], set = [%u]", KAIWU_GENDER_IS_MALE, SET_GENDER_MALE);
              common_info->set_gender(SET_GENDER_MALE);
              } else {
              CDEBUG_LOG("proxy use kaiwu_geder = [%u], set = [%u]", KAIWU_GENDER_IS_FEMALE, SET_GENDER_FEMALE);
              common_info->set_gender(SET_GENDER_FEMALE);
              }
          }
    } else {
         common_info->set_gender(wise_dt_attr_info.gender_id);
    }
    // os
    common_info->set_os(td.aspreq_data.os_id);
    // net
    common_info->set_net(td.aspreq_data.nettype);
    // pid
    common_info->set_pid(td.aspreq_data.region_idx[0]);
    // cid
    common_info->set_cid(td.aspreq_data.region_idx[1]);
    	
    if (!g_switches_on(use_intent_pid_cid)) {
        if (g_switches_on(add_intent_location) && td.src_info != NULL && 
                td.src_info->src_params().intent_location_alive() == 1) {
            if (0 == td.afd_pid && 0 == td.intent_pid) {
                common_info->set_pid(td.tl_pid);
                common_info->set_cid(td.tl_cid);
                td.location_select_type = 3;
                CDEBUG_LOG("use tianlu pid[%d] cid[%d]", td.tl_pid, td.tl_cid);
            }  else if (0 == td.intent_pid) {
                common_info->set_pid(td.afd_pid);
                common_info->set_cid(td.afd_cid);
                td.location_select_type = 1;
                CDEBUG_LOG("use afd pid[%d] cid[%d]", td.afd_pid, td.afd_cid);
            } else {
                common_info->set_pid(td.intent_pid);
                common_info->set_cid(td.intent_cid);
                td.location_select_type = 2;
                CDEBUG_LOG("new use intent pid[%d] cid[%d]", td.intent_pid, td.intent_cid);
            }
            CDEBUG_LOG("select pid[%d] cid[%d] type[%d]", 
                    common_info->pid(), common_info->cid(), td.location_select_type);
        } else {
            if (0 == td.afd_pid) {
                common_info->set_pid(td.tl_pid);
                common_info->set_cid(td.tl_cid);
                td.location_select_type = 3;
                CDEBUG_LOG("use tianlu pid[%d] cid[%d]", td.tl_pid, td.tl_cid);
            }  else {
                common_info->set_pid(td.afd_pid);
                common_info->set_cid(td.afd_cid);
                td.location_select_type = 1;
                CDEBUG_LOG("use afd pid[%d] cid[%d]", td.afd_pid, td.afd_cid);
            }
            CDEBUG_LOG("select pid[%d] cid[%d] type[%d]", 
                    common_info->pid(), common_info->cid(), td.location_select_type);
        }
        
        td.aspreq_data.region_idx[0] = common_info->pid();
        td.aspreq_data.region_idx[1] = common_info->cid();
    }
    // mobile_model
    common_info->set_mobile_model(td.aspreq_data.mobile_model);
    // 安卓 设备品牌映射
    AsGeneralTransInfo* as_general_trans_info = common_info->mutable_as_general_trans_info();
    if (as_general_trans_info == NULL) {
        CFATAL_LOG("as_general_trans_info is null");
        return;
    }

    if (g_switches_on(dynamic_quota)) {
        //下发至index
        CDEBUG_LOG("send dynamic quota to bs");
        const std::map<uint64_t, uint64_t>& quota_map = td.aspreq_data.dynamic_quota;
        for (auto it = quota_map.begin(); it != quota_map.end(); ++it) {
            feed::DynamicAdvQuota* module_quota = as_general_trans_info->add_dynamic_adv_quota();
            module_quota->set_module_enum(it->first);
            module_quota->set_adv_quota(it->second);
        }
    }

    if (g_switches_on(send_device_model)) {
        as_general_trans_info->set_device_model(td.aspreq_data.mobile_model);
        CDEBUG_LOG("send device model[%s]", td.aspreq_data.mobile_model);
    }
    
    if ((td.device_brand_format_dict_ptr = DeviceBrandFormatDict::seek(
                td.aspreq_data.mobile_model)) != NULL) {
        if (td.aspreq_data.os_id == MOB_OS_ID_ANDROID) {
            as_general_trans_info->set_device_brand_id(td.device_brand_format_dict_ptr->device_brand_id());
        }
        as_general_trans_info->set_device_price_id(td.device_brand_format_dict_ptr->device_price_id());
    } else if (td.aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        as_general_trans_info->set_device_brand_id(device_brand_id_default);
    }
    CDEBUG_LOG("device_brand[%s] format brand_id[%u] price_id[%u]", td.aspreq_data.mobile_model,
            as_general_trans_info->device_brand_id(), as_general_trans_info->device_price_id());
    if (agetpoint_id_min <= wise_dt_attr_info.agepoint_id &&
            wise_dt_attr_info.agepoint_id <= agetpoint_id_max) {
        as_general_trans_info->set_age(wise_dt_attr_info.agepoint_id + agetpoint_id_base);
        CDEBUG_LOG("as_general_trans_info set age[%u]", as_general_trans_info->age());
    }
    if (g_switches_on(add_gps_to_store) && td.aspreq_data.encoded_gps[0] != '\0') {
        as_general_trans_info->set_geed_gps_info(td.aspreq_data.encoded_gps); 
        CDEBUG_LOG("feedproxy set as_general_trans_info gps[%s]", as_general_trans_info->geed_gps_info().c_str());
    }
    if (g_switches_on(add_title_to_pamixer)) {
        if (td.aspreq_data.forum_dir[0] != '\0') {
            as_general_trans_info->set_forum_dir(td.aspreq_data.forum_dir); 
            CDEBUG_LOG("feedproxy set as_general_trans_info forum_dir[%s]", as_general_trans_info->forum_dir().c_str());
        }
        if (td.aspreq_data.forum_second_dir[0] != '\0') {
            as_general_trans_info->set_forum_second_dir(td.aspreq_data.forum_second_dir); 
            CDEBUG_LOG("feedproxy set as_general_trans_info forum_second_dir[%s]", as_general_trans_info->forum_second_dir().c_str());
        }
        if (td.aspreq_data.thread_title[0] != '\0') {
            as_general_trans_info->set_thread_title(td.aspreq_data.thread_title); 
            CDEBUG_LOG("feedproxy set as_general_trans_info thread_title[%s]", as_general_trans_info->thread_title().c_str());
        }
    }
    // bdrp and pdsuserq, add by zhongxiaocheng
    if (FLAGS_enable_pa_pre_process && g_switches_on(enable_pa_pre_process)) {
        const ExrtResponse* exrt_resp = &pa_ctx->ex_rt.get_exrt_resp();
        if (FLAGS_move_pa_bdrp_to_upin_phase && g_switches_on(move_pa_bdrp_to_upin_phase)) {
            exrt_resp = &pa_bdrp_ctx->ex_rt.get_exrt_resp();
        }
        if (exrt_resp->jdrt_status == PA_BDRP_SUCC) {
            as_general_trans_info->mutable_bdrp_res()->mutable_jdrt_info()->CopyFrom(exrt_resp->jdrt_info);
        }
        if (exrt_resp->jdm_status == PA_BDRP_SUCC) {
            as_general_trans_info->mutable_bdrp_res()->mutable_jdm_resp()->CopyFrom(exrt_resp->jdm_resp);
            as_general_trans_info->mutable_bdrp_res()->set_jdm_crowd_tag(exrt_resp->jdm_crowd_tag);
            for (auto idx = 0; idx < exrt_resp->jdm_outerids.size(); ++idx) {
                feed::OuteridJDMResp_OuteridJDM* jdm_outerid = as_general_trans_info->mutable_bdrp_res()->add_jdm_outerids();
                jdm_outerid->CopyFrom(exrt_resp->jdm_outerids[idx]);
            }
        }
        if (exrt_resp->bdrp_1688_status == PA_BDRP_SUCC) {
            as_general_trans_info->mutable_bdrp_res()->mutable_tag_1688_resp()->CopyFrom(exrt_resp->bdrp_1688_tags);
        }
        if (g_switches_on(enable_pa_rta_trigger)) {
            for (auto idx = 0; idx < exrt_resp->rta_resp_vec.size(); ++idx) {
                if (exrt_resp->rta_resp_vec[idx].second == PA_BDRP_SUCC) {
                    feed::RTAResp* rta_resp = as_general_trans_info->mutable_bdrp_res()->add_rta_resp();
                    rta_resp->CopyFrom(exrt_resp->rta_resp_vec[idx].first.info);
                }
            }
        }
        for (auto idx = 0; idx < pa_ctx->pdsq_user_vector.size(); ++idx) {
            as_general_trans_info->add_pdsq_user_vector(pa_ctx->pdsq_user_vector[idx]);
        }
    }
    // 点击unit
    if (g_switches_on(enable_pat_clk_unit)) {
        for (std::set<std::string>::iterator it = td.clk_unitid_set.begin(); it != td.clk_unitid_set.end(); it++) {
            as_general_trans_info->add_clk_unit_list((*it).c_str());
            CDEBUG_LOG("realtime clk_unitid[%s] from usercenter in feedproxy feedpat", (*it).c_str());
        }    
    }

    if (g_switches_on(enable_assistq_on_user_embedding)) {
        for (std::map<uint32_t, besFullAssistq>::iterator iter = td.model_id_info.begin(); 
            iter != td.model_id_info.end(); iter++) {
            BesFullAssistq* bes_full_assistq = as_general_trans_info->add_bes_full_assistq();
            bes_full_assistq->set_valid(iter->second.valid);
            bes_full_assistq->set_model_id(iter->second.model_id);
            bes_full_assistq->set_qvalue(iter->second.qvalue);
            CDEBUG_LOG("add bes_full_assistq to besadv, model_id[%u], qvalue[%u]", bes_full_assistq->model_id(), 
                bes_full_assistq->qvalue());
        }
    }

    if (g_switches_on(set_user_embedding_assistq_to_feedproxy)) {
        for (auto idx = 0; idx < td.bes_full_assistq.size(); ++idx) {
            BesFullAssistq* bes_full_assistq = as_general_trans_info->add_bes_full_assistq();
            bes_full_assistq->set_valid(td.bes_full_assistq[idx].valid);
            bes_full_assistq->set_model_id(td.bes_full_assistq[idx].model_id);
            bes_full_assistq->set_qvalue(td.bes_full_assistq[idx].qvalue);
            CDEBUG_LOG("add bes_full_assistq to besbs, model_id[%u], qvalue[%u]", td.bes_full_assistq[idx].model_id, 
                td.bes_full_assistq[idx].qvalue);
        }
    } else if (g_switches_on(bes_new_pv_assistq)) {
        for (auto idx = 0; idx < td.bes_full_assistq.size(); ++idx) {
            BesFullAssistq* bes_full_assistq = as_general_trans_info->add_bes_full_assistq();
            bes_full_assistq->set_valid(td.bes_full_assistq[idx].valid);
            bes_full_assistq->set_model_id(td.bes_full_assistq[idx].model_id);
            bes_full_assistq->set_qvalue(td.bes_full_assistq[idx].qvalue);
            CDEBUG_LOG("add bes_full_assistq to besbs, model_id[%u], qvalue[%u]", td.bes_full_assistq[idx].model_id, td.bes_full_assistq[idx].qvalue);
        }
    }

    if (g_switches_on(enable_fc_app_seek) && !td.aspreq_data.fc_app_req_key.empty()) {
        if (td.aspreq_data.fc_app_req_type & FC_APP_REPLACE) {
            FcAppInfo* fc_app_info = as_general_trans_info->add_fc_app_info();
            fc_app_info->set_app_req_type(FC_APP_REPLACE);
            fc_app_info->set_app_req_key(td.aspreq_data.fc_app_req_key);
            fc_app_info->set_app_rcm_type(td.aspreq_data.fc_app_rcm_type);
            CDEBUG_LOG("add FC_APP_REPLACE[%s][%s].", td.aspreq_data.fc_app_req_key.c_str(), td.aspreq_data.fc_app_rcm_type.c_str());
        }
        if (td.aspreq_data.fc_app_req_type & FC_APP_RECOM) {
            FcAppInfo* fc_app_info = as_general_trans_info->add_fc_app_info();
            fc_app_info->set_app_req_type(FC_APP_RECOM);
            fc_app_info->set_app_req_key(td.aspreq_data.fc_app_req_key);
            fc_app_info->set_app_rcm_type(td.aspreq_data.fc_app_rcm_type);
            CDEBUG_LOG("add FC_APP_RECOM[%s][%s].", td.aspreq_data.fc_app_req_key.c_str(), td.aspreq_data.fc_app_rcm_type.c_str());
        }
    }

    if (g_switches_on(add_as_proxy_cache_label)){
        if (g_switches_on(record_empty_source) && td.get_empty_cache) {
            as_general_trans_info->set_cache_type(EMPTY_CACHE_TYPE);
            CDEBUG_LOG("feedproxy set as_general_trans_info cache_type[%u]", EMPTY_CACHE_TYPE);
        } else {
            as_general_trans_info->set_cache_type(td.adv_cache_type);
            CDEBUG_LOG("feedproxy set as_general_trans_info cache_type[%u]", as_general_trans_info->cache_type());
        }
    }

    if (g_switches_on(enable_add_min_cpm) && td.aspreq_data.min_cpm > 0) {
        as_general_trans_info->set_min_cpm(td.aspreq_data.min_cpm);
        CDEBUG_LOG("feedproxy set as_general_trans_info mini cpm:[%lu]", as_general_trans_info->min_cpm());
    }

    // user_locations
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        if (intent_ctx->_kaiwu_attr.kaiwu_user_locations.current_locations_size() != 0
                || intent_ctx->_kaiwu_attr.kaiwu_user_locations.historical_locations_size() != 0) {
            uap::utility::ei_transformer::mizong::UserLocations* user_locations =
                common_info->mutable_user_locations();
            user_locations->CopyFrom(
                    intent_ctx->_kaiwu_attr.kaiwu_user_locations);
            CDEBUG_LOG("feedproxy_req insert user_locations[%s].",
                    user_locations->DebugString().c_str());
            td.use_user_locations = 1;
        } else {
            CDEBUG_LOG("there is no user locations information");
        }
    } else {
        if (kaiwu_ctx->_kaiwu_attr.kaiwu_user_locations.current_locations_size() != 0
                || kaiwu_ctx->_kaiwu_attr.kaiwu_user_locations.historical_locations_size() != 0) {
            uap::utility::ei_transformer::mizong::UserLocations* user_locations =
                common_info->mutable_user_locations();
            user_locations->CopyFrom(
                    kaiwu_ctx->_kaiwu_attr.kaiwu_user_locations);
            CDEBUG_LOG("feedproxy_req insert user_locations[%s].",
                    user_locations->DebugString().c_str());
            td.use_user_locations = 1;
        } else {
            CDEBUG_LOG("there is no user locations information");
        }
    }
    
    if (g_switches_on(feedbs_refresh_info)) {
        common_info->set_refresh_count(td.aspreq_data.refresh_count);
        CDEBUG_LOG("proxy feedbs refresh_count[%s]", td.aspreq_data.refresh_count);
    }

    //life_stage&marriage
    common_info->set_marriage(wise_dt_attr_info.marriage_id);
    common_info->set_life_stage(wise_dt_attr_info.stage_id);
    CDEBUG_LOG("feedproxy_set_common_info marriage = [%lu], life_stage = [%lu]", 
              wise_dt_attr_info.marriage_id, wise_dt_attr_info.stage_id);
    
    // app_infos
    int app_info_size = 0;
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        app_info_size = intent_ctx->_app_infos.size();
    } else {
        app_info_size = kaiwu_ctx->_app_infos.size();
    }
    if (g_switches_on(write_index_log)) {
        INDEX_LOG(TD(q_ctx), g_index_name(bs_app_infos_num), app_info_size);
    }
    for (int i = 0; i < app_info_size; ++i) {
        kaiwu::kaiwu4nad::AppItem * kaiwu_app_item;
        if (g_switches_on(add_new_intent) && td._is_req_intent) {
            kaiwu_app_item = &(intent_ctx->_app_infos[i]);
        } else {
            kaiwu_app_item = &(kaiwu_ctx->_app_infos[i]);
        }
        feed::AppItem * app_item = common_info->add_app_infos();
        if (kaiwu_app_item->has_app_id()) {
            app_item->set_app_id(kaiwu_app_item->app_id());
        }
        if (kaiwu_app_item->has_app_package()) {
            app_item->set_app_package(kaiwu_app_item->app_package());
        }
        if (kaiwu_app_item->has_app_name()) {
            app_item->set_app_name(kaiwu_app_item->app_name());
        }
        for (int j = 0; j < kaiwu_app_item->category_size(); ++j) {
            app_item->add_category(kaiwu_app_item->category(j));
        }
        CDEBUG_LOG("app_item[%d] set category_size = %u", i, kaiwu_app_item->category_size());
        if (kaiwu_app_item->has_app_behavior_type()) {
            app_item->set_app_behavior_type(kaiwu_app_item->app_behavior_type());
        }
        CDEBUG_LOG("feedproxy_req insert app_info idx[%d] [%s].",
                i, app_item->DebugString().c_str());
    }

    int src_id = td.aspreq_data.src_id[0];
    std::string bes_use_dtapplist_add_appinfos_srcids = PD()->global_params_conf->bes_use_dtapplist_add_appinfos_srcids();
    CDEBUG_LOG("before dt_applist addition, app_infos length[%u]", common_info->app_infos_size());
    if (is_src_in_config(bes_use_dtapplist_add_appinfos_srcids, src_id)
            && common_info->app_infos_size() == 0) {
        CDEBUG_LOG("src_id is in add_appinfo_srcids and appinfos size=0, srcid[%d]", src_id);
        const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
        const std::vector<dt_app_info_t>& dt_applist = wise_dt_attr_info.dt_applist;
        for (int i = 0; i < dt_applist.size(); i++) {
            if (dt_applist[i].package_name.size() > 0) {
                std::string package_name = dt_applist[i].package_name[0];
                const feed::feedas::new_dict::z::BesPackageNameAppIdDict::V* res_ptr = NULL;
                if ((res_ptr = BesPackageNameAppIdDict::seek(package_name.c_str())) != NULL) {
                    uint64_t app_id = res_ptr->app_id();
                    feed::AppItem *app_item = common_info->add_app_infos();
                    if (app_item) {
                        app_item->set_app_id(app_id);
                        app_item->set_app_package(package_name.c_str());
                        app_item->set_app_name(dt_applist[i].app_name);
                        app_item->set_app_behavior_type(APPBEHAVIORTYPE_APP_INSTALL);
                        CDEBUG_LOG("from dt_applist to app_infos, package_name[%s] appid[%lu] app_name[%s]",
                                         package_name.c_str(), app_id, dt_applist[i].app_name);
                    }
                } else {
                    CDEBUG_LOG("package_name[%s] can not found from dict", package_name.c_str());
                }
            } else {
                CDEBUG_LOG("app_name[%s] have no package_name", dt_applist[i].app_name);
            }
        }
    }
    CDEBUG_LOG("after dt_applist addition, app_infos length[%u]", common_info->app_infos_size());
    
    td.app_infos_size = common_info->app_infos_size();
    // article_category_id
    if (td.aspreq_data.news_category_id[0] != '\0') {
        uint32_t article_category_id = 0;
        if (convert_to_uint32(td.aspreq_data.news_category_id, &article_category_id) == 0) {
            common_info->set_article_category_id(article_category_id);
            td.use_article_category_id = 1;
            CDEBUG_LOG("set proxy request article_category_id[%u]", common_info->article_category_id());
        } else {
            CDEBUG_LOG("set proxy request article_category_id failed");
        }
    } else {
        CDEBUG_LOG("no need feed_category_target or news_category_id is empty");
    }

    // app_version
    common_info->set_app_version(td.aspreq_data.app_version);
    CDEBUG_LOG("feedproxy request common_info add app_version[%s]",
            td.aspreq_data.app_version);

    // operator_type???
    if (td.aspreq_data.operator_type[0] != '\0') {
        uint32_t operator_type = 0;
        if (0 == convert_to_uint32(td.aspreq_data.operator_type, &operator_type)) {
            common_info->set_operator_type(operator_type);
            CDEBUG_LOG("feedproxy request common_info add operator_type[%s]",
                td.aspreq_data.operator_type);
        } else {
             CDEBUG_LOG("feedproxy request common_info add operator_type failed");
        }
    }

    //传递海外流量广告屏蔽标记给feedproxy
    if (g_switches_on(itc_limit_miniapp_on) && td.aspreq_data.itc_limit_miniapp != 0) {
        common_info->set_itc_limit_miniapp(td.aspreq_data.itc_limit_miniapp);
        CDEBUG_LOG("feedproxy_req itc_limit_miniapp is:[%u]", td.aspreq_data.itc_limit_miniapp);
    }
    if (g_switches_on(query_trade_list)) {
        for (size_t i = 0; i < td.aspreq_data.query_trade_list.size(); ++i) {
            common_info->add_query_trade_list(td.aspreq_data.query_trade_list[i]);
            CDEBUG_LOG("feedproxy query_trade_list trade id:[%u]", td.aspreq_data.query_trade_list[i]);
        }
    }
    //传递词包id给proxy
    if (g_switches_on(add_sensitive_package) && td.aspreq_data.sensitive_package[0] != 0) {
        common_info->set_sensitive_packages(td.aspreq_data.sensitive_package);
        CDEBUG_LOG("proxy sensitive_package is:[%s]", td.aspreq_data.sensitive_package);
    }

    //传递上游afd计算的曝光率模型q值给feedproxy
    common_info->set_epvq(td.aspreq_data.epvq);
    CDEBUG_LOG("feedproxy_req epvq is:[%.6f]", td.aspreq_data.epvq);
    common_info->set_epvq_level(td.aspreq_data.epvq_level);
    CDEBUG_LOG("feedproxy_req epvq_level is:[%d]", td.aspreq_data.epvq_level);

    // 传递动态超时分配值
    if (g_switches_on(elastic_framework) && td.elastic_manager.elastic_id()) {
        common_info->set_elastic_id(td.elastic_manager.elastic_id());
        common_info->set_elastic_ignore_downstream(td.elastic_manager.elastic_ignore_downstream());
        common_info->set_elastic_timeout(td.elastic_manager.get_limit_time(ELASTIC_CONTROL_MODULE::FEEDPROXY_MODULE));

        if (FLAGS_besas_trochi_framework && g_switches_on(trochi_framework)
                && td.trochi_index_conf && td.trochi_index_conf->downstream_param().besproxy_tmo()) {
            common_info->set_elastic_timeout(td.trochi_index_conf->downstream_param().besproxy_tmo());
        }
        CDEBUG_LOG("set elastic_id[%u], elastic_ignore_downstream[%lu] elastic_timeout[%u] to feedproxy",
                common_info->elastic_id(), common_info->elastic_ignore_downstream(), common_info->elastic_timeout());
    }

    //对bes流量的内容做一个媒体保护，媒体会定义自己不想出什么样的广告，落地页 行业这些，然后据此做过滤。
    if (g_switches_on(ssp_setting_list_on)){
        for (size_t i = 0; i < td.aspreq_data.ssp_setting_list.size(); ++i) {
            common_info->add_ssp_setting_list(td.aspreq_data.ssp_setting_list[i]);
            CDEBUG_LOG("feedproxy_req ssp protection setting id:[%u]", td.aspreq_data.ssp_setting_list[i]);
        }
    }

    //对bes流量的内容做一个媒体保护，媒体会定义自己不想出什么样的广告，落地页 行业这些，然后据此做过滤。 -- 透传到besindex
    if (g_switches_on(ssp_setting_list_on_besindex)) {
        for (size_t i = 0; i < td.aspreq_data.ssp_setting_list.size(); ++i) {
            as_general_trans_info->add_ssp_setting_list(td.aspreq_data.ssp_setting_list[i]);
            CDEBUG_LOG("feedproxy_req ssp protection setting in besindex id:[%u]", td.aspreq_data.ssp_setting_list[i]);
        }
    }

    if (g_switches_on(component_mt)) {
        for (size_t i = 0; i < td.aspreq_data.mt_filter_list_new.size(); i++) {
            common_info->add_mt_blacklist(td.aspreq_data.mt_filter_list_new[i].c_str());
            CDEBUG_LOG("feedproxy_req mt new filter ids is:[%s]",
                    td.aspreq_data.mt_filter_list_new[i].c_str());
        }
    }

    // mt_whitelist_ids
    for (size_t i = 0; i < td.aspreq_data.mt_whitelist.size(); i++) {
        common_info->add_mt_whitelist_ids(td.aspreq_data.mt_whitelist[i]);
        CDEBUG_LOG("feedbs_req mt whitelist ids is:[%u]", td.aspreq_data.mt_whitelist[i]);
    }

    if (g_switches_on(component_mt)) {
        for (size_t i = 0; i < td.aspreq_data.mt_whitelist_new.size(); i++) {
            common_info->add_mt_whitelist(td.aspreq_data.mt_whitelist_new[i].c_str());
            CDEBUG_LOG("feedproxy_req mt new whitelist ids is:[%s]",
                    td.aspreq_data.mt_whitelist_new[i].c_str());
        }
    }

    if (g_switches_on(feedbs_video_info)) {
        if (td.aspreq_data.video_time_length[0] != '\0') {
            uint32_t video_time_length = 0;
            convert_to_uint32(td.aspreq_data.video_time_length, &video_time_length);
            feed::VideoInfo* video_info = common_info->mutable_video_info();
            video_info->set_video_time_length(video_time_length);
            CDEBUG_LOG("feedproxy_req video info video_time_length is:[%u]", video_time_length);
        }
    }

    feed::VideoInfo* video_info = common_info->mutable_video_info();
    if (video_info != NULL) {
        video_info->set_max_video_duration(td.aspreq_data.max_video_duration);
        CDEBUG_LOG("encourage video duration is:[%u]", td.aspreq_data.max_video_duration);
        video_info->set_video_file_size(td.aspreq_data.video_file_size);
        CDEBUG_LOG("encourage video file size is:[%u]", td.aspreq_data.video_file_size);
    }
    
    // feeduserq_res
    if (td.is_feeduserq_valid) {
        CDEBUG_LOG("feeduserq enabled and parse feeduserq res suc");
        feeduserq_if::FeedUserqRes* feeduserq_res = common_info->mutable_feeduserq_res();
        if (FLAGS_use_user_embedding) {
            feeduserq_res->CopyFrom(td.get_feeduserq_res());
        }
        td.feeduserq_size = feeduserq_res->vec_len();
        CDEBUG_LOG("feeduserq user vector size is [%d]", feeduserq_res->vec_len());
    }

    // user_dislike_userid_dedup
    std::set<uint32_t>& user_dislike_userid_dedup_set =
        req_q_ctx->get_user_dislike_userid_dedup_set();
    for (std::set<uint32_t>::iterator it = user_dislike_userid_dedup_set.begin();
            it != user_dislike_userid_dedup_set.end(); it++) {
        common_info->add_user_dislike_userid_dedup(*it);
    }

    // user_dislike_idea_dedup
    std::set<uint64_t>& user_dislike_idea_dedup_set =
        req_q_ctx->get_user_dislike_idea_dedup_set();
    for (std::set<uint64_t>::iterator it = user_dislike_idea_dedup_set.begin();
            it != user_dislike_idea_dedup_set.end(); it++) {
        common_info->add_user_dislike_idea_dedup(*it);
    }

    // user_dislike_idea_for_entity_dedup
    if (g_switches_on(user_dislike_idea_for_entity)) {
        std::set<uint64_t>& user_dislike_idea_for_entity_dedup_set =
            req_q_ctx->get_user_dislike_idea_for_entity_dedup_set();
        for (std::set<uint64_t>::iterator it = user_dislike_idea_for_entity_dedup_set.begin();
                it != user_dislike_idea_for_entity_dedup_set.end(); it++) {
            common_info->add_dislike_entity_dedup(*it);
            CDEBUG_LOG("add dislike ideaid for entity [%lu]", *it);
        }
    }


    std::vector<DislikeAdvItem>& user_dislike_advlist = req_q_ctx->get_user_dislike_advlist();
    for (size_t i = 0; i < user_dislike_advlist.size(); i++) {
        feed::feedproxy::DislikeAdvItem *user_dislike_adv = common_info->add_user_dislike_advlist();
        user_dislike_adv->set_ideaid(user_dislike_advlist[i].ideaid);
        user_dislike_adv->set_timestamp(user_dislike_advlist[i].timestamp);
        CDEBUG_LOG("add user dislike ideaid and timestamp, ideaid[%lu], timestamp[%lu]",
                user_dislike_advlist[i].ideaid, user_dislike_advlist[i].timestamp);
        
        user_dislike_adv->set_trade1_name(user_dislike_advlist[i].trade1_name.c_str());
        for (int j = 0; j < user_dislike_advlist[i].entity_names.size(); ++j) {
            user_dislike_adv->add_entity_names(user_dislike_advlist[i].entity_names[j].c_str());
        }
    }

    if (g_switches_on(using_user_dislike_trade1_filter)
        && PD()->global_params_conf->has_user_dislike_trade1_filter_time_exp_base()
        && PD()->global_params_conf->has_user_dislike_trade1_filter_time_extra_interval()) {
        float exp_base = PD()->global_params_conf->user_dislike_trade1_filter_time_exp_base();
        uint64_t extra_interval  = PD()->global_params_conf->user_dislike_trade1_filter_time_extra_interval();
        std::map<uint32_t, DislikeTrade1Item>& user_dislike_trade1_table = 
            req_q_ctx->get_user_dislike_trade1_table();
        std::map<uint32_t, DislikeTrade1Item>& user_dislike_meg_trade1_table = 
            req_q_ctx->get_user_dislike_meg_trade1_table();
        time_t now = time(0);
        if (FLAGS_bda_test) {
            now = 1594051200;
        }
        if (g_switches_on(update_dislike_ssg_trade_to_meg_trade)) {
            for (std::map<uint32_t, DislikeTrade1Item>::iterator it = user_dislike_meg_trade1_table.begin();
                it != user_dislike_meg_trade1_table.end(); it++) {
                uint32_t trade1 = it->first;
                uint32_t dislike_count = it->second.dislike_count;
                uint64_t dislike_time = it->second.dislike_time;
                uint64_t filter_time_interval =
                    static_cast<uint64_t>(pow(exp_base, dislike_count)) * 86400 + extra_interval;
                
                CDEBUG_LOG("using_user_dislike_trade1_filter, trade1[%u], dislike_count[%u], "\
                                 "exp_base[%f], extra_interval[%lu], filter_time_interval[%lu]", 
                                 trade1, dislike_count, exp_base, extra_interval, filter_time_interval);
                if (now - dislike_time < filter_time_interval) {
                    common_info->add_user_dislike_trade1_list(trade1);
                    CDEBUG_LOG("add user dislike trade1[%u]", trade1);
                }
                if (g_switches_on(using_dislike_clk_count_prob_filter) && now - dislike_time > filter_time_interval) {
                    DislikeTrade1Item dislike_trade1_item;
                    dislike_trade1_item.trade1 = trade1;
                    dislike_trade1_item.dislike_count = dislike_count;
                    dislike_trade1_item.dislike_time = dislike_time;
                    dislike_trade1_item.filter_time_interval = filter_time_interval;
                    TD(q_ctx)._dislike_trade1_vector.emplace_back(dislike_trade1_item);
                    CDEBUG_LOG("trade1[%u] dislike_count[%u] need dislike_trade1_prob_filter", trade1, dislike_count);
                }
            }
        }
        for (std::map<uint32_t, DislikeTrade1Item>::iterator it = user_dislike_trade1_table.begin();
            it != user_dislike_trade1_table.end(); it++) {
            uint32_t trade1 = it->first;
            uint32_t dislike_count = it->second.dislike_count;
            uint64_t dislike_time = it->second.dislike_time;
            uint64_t filter_time_interval =
                static_cast<uint64_t>(pow(exp_base, dislike_count)) * 86400 + extra_interval;
            
            CDEBUG_LOG("using_user_dislike_trade1_filter, trade1[%u], dislike_count[%u], "\
                             "exp_base[%f], extra_interval[%lu], filter_time_interval[%lu]", 
                             trade1, dislike_count, exp_base, extra_interval, filter_time_interval);
            if (now - dislike_time < filter_time_interval) {
                common_info->add_user_dislike_trade1_list(trade1);
                CDEBUG_LOG("add user dislike trade1[%u]", trade1);
            }
            if (g_switches_on(using_dislike_clk_count_prob_filter) && now - dislike_time > filter_time_interval) {
                DislikeTrade1Item dislike_trade1_item;
                dislike_trade1_item.trade1 = trade1;
                dislike_trade1_item.dislike_count = dislike_count;
                dislike_trade1_item.dislike_time = dislike_time;
                dislike_trade1_item.filter_time_interval = filter_time_interval;
                TD(q_ctx)._dislike_trade1_vector.emplace_back(dislike_trade1_item);
                CDEBUG_LOG("trade1[%u] dislike_count[%u] need dislike_trade1_prob_filter", trade1, dislike_count);
            }
        }
    }

    if (g_switches_on(addi_limit)) {
        //传递给feedproxy
        if (td._tianlu_additional_limit.has_ov_limit_download()) {
            common_info->mutable_additional_limit()->set_ov_limit_download(
                    td._tianlu_additional_limit.ov_limit_download());
            CDEBUG_LOG("set proxy common_info addi_limit:%s", 
                    common_info->additional_limit().DebugString().c_str());
        }
    }

    if (g_switches_on(cold_boot_pv_tag)) {
        common_info->mutable_cold_boot_info()->CopyFrom(td._cold_boot_info);
        CDEBUG_LOG("pass proxy cold_boot_info[%s]",
                common_info->cold_boot_info().ShortDebugString().c_str());
    }

    td._common_filter_trans_data.set_cmatch(td.aspreq_data.cmatch[0]);
    common_info->mutable_common_filter_trans_data()->CopyFrom(td._common_filter_trans_data);
    CDEBUG_LOG("set common_filter_trans_data[%s]",
            common_info->common_filter_trans_data().ShortDebugString().c_str());

    //dislike_high_level数据透传feed_proxy
    //dislike_high_level数据透传feed_proxy
    std::map<std::string, std::vector<uint32_t> >&user_dislike_high_trade_table = 
        req_q_ctx->get_user_dislike_high_trade_table();
    for (std::map<std::string, std::vector<uint32_t> >::iterator it = user_dislike_high_trade_table.begin();
        it != user_dislike_high_trade_table.end(); it++) {
        feed::feedproxy::DislikeHighLevelTrade *dislike_high_level_trade = common_info->add_dislike_high_level_trade();
        std::string date = it->first;
        std::vector<uint32_t>& user_dislike_userid = it->second;
        dislike_high_level_trade->set_date(date);
        CDEBUG_LOG("add feedproxy_dislike_high_level date[%s]", date.c_str()); 
        for (std::vector<uint32_t>::iterator userid_it = user_dislike_userid.begin(); userid_it != user_dislike_userid.end(); userid_it++) {
             dislike_high_level_trade->add_userid_list(*userid_it);
             CDEBUG_LOG("add feedproxy_dislike_high_level userid[%u]", *userid_it);
        }
    }
    //dislike_freq 数据透传feed_proxy
    uint32_t user_dislike_freq = req_q_ctx->get_user_dislike_freq();
    common_info->set_user_dislike_freq(user_dislike_freq);
    CDEBUG_LOG("user dislike freq[%u]", user_dislike_freq);

    if (g_switches_on(enable_bes_rta_exp_id)) {
        int exp_conf_size = PD()->rta_exp_info_conf->bes_rta_exp_size();
        for (int i = 0; i < exp_conf_size; ++i) {
            const RtaExpInfo *rta_exp_desc = &PD()->rta_exp_info_conf->bes_rta_exp(i);
            feed::feedproxy::RtaExpInfo *rta_exp_info = common_info->add_rta_exp_info();
            if (rta_exp_info && rta_exp_desc) {
                rta_exp_info->set_token(rta_exp_desc->token());
                rta_exp_info->set_exp_id(rta_exp_desc->exp_id());
                CDEBUG_LOG("rta_exp_info token[%s] exp_id[%lu]",
                        rta_exp_info->token().c_str(), rta_exp_info->exp_id());
            }
        }
    }

    if (g_switches_on(enable_ue_threshold) && g_switches_on(enable_ue_zhuida_threshold)) {
        const std::string& ue_threshold_srcids = PD()->global_params_conf->ue_threshold_srcids();
        if (is_src_in_config(ue_threshold_srcids, td.aspreq_data.src_id[0])) {
            for (size_t i = 0; i < td.ue_zhuida_move_down_params.size(); i++) {
                std::tuple<std::string, uint64_t, uint64_t, uint32_t> &ue_zhuida_move_down_param = td.ue_zhuida_move_down_params[i];
                const std::string& entity = std::get<0>(ue_zhuida_move_down_param);
                uint64_t entity_sign = std::get<1>(ue_zhuida_move_down_param);
                uint64_t last_eshow_time = std::get<2>(ue_zhuida_move_down_param);
                uint32_t eshows = std::get<3>(ue_zhuida_move_down_param);
                CDEBUG_LOG("zhuida move down, process entity[%s] entity_sign[%lu] last_eshow_time[%lu] eshows[%u]",
                    entity.c_str(), entity_sign, last_eshow_time, eshows);
                parse_user_short_term_entity_to_exit(q_ctx, td, entity, entity_sign, last_eshow_time, eshows);
            }
        }
    }

    merge_personal_diversity_info(td, *common_info, *uc_ctx);

    // ue jianfang ad userid
    merge_jianfang_ad_userid_list(q_ctx, common_info, td);
    
    if (g_switches_on(enable_cuid_visit_mode)) {
        common_info->set_cuid_visit_mode(td.aspreq_data.is_close_personal_mode);
        CDEBUG_LOG("cuid_visit_mode [%d]", common_info->cuid_visit_mode());
    }

    if (g_switches_on(fengsui_to_feedbs)) {
        CDEBUG_LOG("send fengsui info to feedproxy");
        if (TD(q_ctx).asp_req_idl->has_from_router()
                && TD(q_ctx).asp_req_idl->m_from_router()->has_router_fengsui_info()) {
            uint32_t fengsui_info_size = 0;
            const void* fengsui_info =
                TD(q_ctx).asp_req_idl->m_from_router()->router_fengsui_info(&fengsui_info_size);
            if (fengsui_info) { 
                common_info->set_fengsui_info((const char*)fengsui_info);
                common_info->set_fengsui_info_size(fengsui_info_size);
                CDEBUG_LOG("fengsui_info[%s] fengsui_info_size[%u]",
                        (const char*)fengsui_info, fengsui_info_size);

            }
        }
    }

    if (td.aspreq_data.user_ip == 0) {
        common_info->set_ipv6(td.aspreq_data.user_ipv6_str);
        CDEBUG_LOG("set common info ipv6:%s", common_info->ipv6().c_str());
    }

    if (g_switches_on(bes_sdkv_to_proxy)) {
        const char* sdk_version = td.aspreq_data.chargelog[0].sdk_v;
        common_info->set_sdk_version(sdk_version);
        CDEBUG_LOG("sdk_v [%s] to proxy", sdk_version);
    }

    //这里先修改edu，存入kaiwu，后面都用kaiwu的
    if (is_legal_uas_edu(wise_dt_attr_info.educational_level_id)) {
        if (g_switches_on(add_new_intent) && td._is_req_intent) {
            intent_ctx->_kaiwu_education = get_kaiwu_edu_from_uas(wise_dt_attr_info.educational_level_id);
            CDEBUG_LOG("proxy add intent edu to uas final edu is[%u]", intent_ctx->_kaiwu_education);
        } else {
            kaiwu_ctx->_kaiwu_education = get_kaiwu_edu_from_uas(wise_dt_attr_info.educational_level_id);
            CDEBUG_LOG("proxy add kaiwu edu to uas final edu is[%u]", kaiwu_ctx->_kaiwu_education);
        }
    }

    //新增 GD 下游，增加通用参??? common_info 里面
    if (FLAGS_enable_geed && g_switches_on(enable_geed)) {
        //app_name
        common_info->set_app_name(td.aspreq_data.app_pkg_name);    
        //ip
        common_info->set_ip(td.aspreq_data.user_ip);
        // os_version
        common_info->set_os_version(td.aspreq_data.android_version);
        // imei da_idfa
        {
            common_info->set_device_id(td.aspreq_data.device_id);    
            if (g_switches_on(enable_bes_req_dump)) {
                baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                add_req_id->set_stage(AS_PROXY);
                add_req_id->set_id_type(DUMP_DEVICE_ID);
                add_req_id->set_id_value(feedproxy_request->common_info().device_id());
                CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
            }
        }

        // android_id
        common_info->set_android_id(td.aspreq_data.android_id);
        if (g_switches_on(enable_bes_req_dump)) {
            baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
            add_req_id->set_stage(AS_PROXY);
            add_req_id->set_id_type(DUMP_ANDROID_ID);
            add_req_id->set_id_value(feedproxy_request->common_info().android_id());
            CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
        }
        //screen_width
        common_info->set_screen_width(td.aspreq_data.screen_width);
        //screen_height
        common_info->set_screen_height(td.aspreq_data.screen_height);
        // ua
        common_info->set_ua(td.aspreq_data.mob_ua);
        // refer
        common_info->set_refer(td.aspreq_data.refer);
        // page
        common_info->set_page_num(td.aspreq_data.page_no);
        //转换刷新状态、次数、新闻个数为数字
        uint32_t temp;
        // fresh_type
        if (td.aspreq_data.refresh_state[0] != '-') {
            convert_to_uint32(td.aspreq_data.refresh_state, &(temp));
            common_info->set_fresh_type(temp);
        }
        // fresh_total
        if (td.aspreq_data.refresh_count[0] != '-') {
            convert_to_uint32(td.aspreq_data.refresh_count, &(temp));
            common_info->set_fresh_total(temp);
        }
        // media_count
        if (td.aspreq_data.refresh_req_num[0] != '-') {
            convert_to_uint32(td.aspreq_data.refresh_req_num, &(temp));
            common_info->set_media_count(temp);
        }
        // channel_id
        {
            common_info->set_channel_id(td.aspreq_data.channel_id);    
        }
        char buffer[NORMAL_BUFFER_LEN];
        snprintf(buffer, sizeof(buffer), "%lu", td.aspreq_data.article_id);
        // nid
        common_info->set_nid(buffer);
        snprintf(buffer, sizeof(buffer), "%lu", td.aspreq_data.author_id);
        //author_id
        common_info->set_author_id(buffer);
        common_info->set_video_vid(td.aspreq_data.video_vid);
        //content_title
        common_info->set_content_title(td.aspreq_data.content_title);
        //news_category 
        common_info->set_news_category(td.aspreq_data.news_category);
        //news_sub_category
        common_info->set_news_sub_category(td.aspreq_data.news_sub_category);    
        //video_title
        common_info->set_video_title(td.aspreq_data.video_title);
        //video_first_level_trade
        common_info->set_first_level_trade(td.aspreq_data.video_first_level_trade);
        //video_second_level_trade
        common_info->set_second_level_trade(td.aspreq_data.video_second_level_trade);    
        // edu
        if (g_switches_on(add_new_intent) && td._is_req_intent) {
            if (intent_ctx->_kaiwu_education != 0) {
                common_info->set_edu((uint32_t) intent_ctx->_kaiwu_education);
            }
        } else {
            if (kaiwu_ctx->_kaiwu_education != 0) {
                common_info->set_edu((uint32_t) kaiwu_ctx->_kaiwu_education);
            }
        }
    }

    if (g_switches_on(bes_media_package)) {
        std::vector<std::pair<uint64_t, uint32_t> >& tag_versions = td.bes_media_package_tag_version;
        for (std::vector<std::pair<uint64_t, uint32_t> >::iterator it = tag_versions.begin();
                it != tag_versions.end(); it++) {
            uint64_t tagid = it->first;
            uint32_t version = it->second;
            MediaPackage* media_package = as_general_trans_info->add_media_package();
            if (media_package != NULL) {
                media_package->set_media_package_tag(tagid);
                media_package->set_media_package_tag_version(version);
                CDEBUG_LOG("set tagid[%lu] and version[%u] success.", tagid, version);
            }
        }
    }

    if (g_switches_on(enable_adx_media_attribute)) {
        MediaAttributeSet* media_attribute_set = as_general_trans_info->mutable_media_attribute_set();

        // crowd_package_status
        media_attribute_set->set_crowd_package_status(td.aspreq_data.crowd_package_status);

        // crowd_package_ids
        for (std::vector<std::string>::iterator it = td.aspreq_data.crowd_package_ids.begin();
                it != td.aspreq_data.crowd_package_ids.end(); it++) {
            media_attribute_set->add_crowd_package_ids((*it).c_str());
            CDEBUG_LOG("add crowd_package_id[%s]", (*it).c_str());
        }

        // app_info
        for (std::vector<std::pair<float,std::string>>::iterator it = td.aspreq_data.app_info.begin();
                it != td.aspreq_data.app_info.end(); it++) {
            AppInfo* app_info = media_attribute_set->add_app_info();
            app_info->set_score((*it).first);
            app_info->set_media_app_id((*it).second.c_str());
        }

        // category_first
        media_attribute_set->set_category_first(td.aspreq_data.category_first);

        // category_second
        media_attribute_set->set_category_second(td.aspreq_data.category_second);

        //互动插屏直出透传
        if (g_switches_on(enable_parse_bes_hd_chaping)) {
            media_attribute_set->set_is_support_hd_chaping(td.is_support_hd_chaping);
            CDEBUG_LOG("add_bes_hd_chaping success");
        }

        // query
        media_attribute_set->add_query(td.aspreq_data.original_query);
        media_attribute_set->add_query(td.aspreq_data.befor_minning_original_query);

        for (std::unordered_set<std::string>::iterator it = td.aspreq_data.pkg_whitelist.begin();
            it != td.aspreq_data.pkg_whitelist.end(); it++) {
            media_attribute_set->add_pkg_whitelist((*it).c_str());
            CDEBUG_LOG("media_attribute_set add pkg_whitelist[%s]", (*it).c_str());
        }
        for (std::unordered_set<std::string>::iterator it = td.aspreq_data.pkg_blacklist.begin();
            it != td.aspreq_data.pkg_blacklist.end(); it++) {
            media_attribute_set->add_pkg_blacklist((*it).c_str());
            CDEBUG_LOG("media_attribute_set add pkg_blacklist[%s]", (*it).c_str());
        }
        for (std::unordered_set<uint32_t>::iterator it = td.aspreq_data.trade_whitelist.begin();
            it != td.aspreq_data.trade_whitelist.end(); it++) {
            media_attribute_set->add_trade_whitelist((*it));
            CDEBUG_LOG("media_attribute_set add trade_whitelist[%u]", *it);
        }
        for (std::unordered_set<uint32_t>::iterator it = td.aspreq_data.trade_blacklist.begin();
            it != td.aspreq_data.trade_blacklist.end(); it++) {
            media_attribute_set->add_trade_blacklist((*it));
            CDEBUG_LOG("media_attribute_set add trade_blacklist[%u]", *it);
        }
        for (std::unordered_set<uint64_t>::iterator it = td.aspreq_data.ideaid_blacklist.begin();
            it != td.aspreq_data.ideaid_blacklist.end(); it++) {
            media_attribute_set->add_ideaid_blacklist((*it));
            CDEBUG_LOG("media_attribute_set add ideaid_blacklist[%lu]", *it);
        }

        if (g_switches_on(enable_proxy_msa)) {
            media_attribute_set->set_media_support_ability(td.aspreq_data.media_support_ability);
            CDEBUG_LOG("media_attribute_set set media_support_ability[%u]", td.aspreq_data.media_support_ability);
        }
        if (g_switches_on(enable_competitor_info) && td.aspreq_data.competitor > 0) {
            media_attribute_set->mutable_comp_info()->set_competitor(td.aspreq_data.competitor);
            media_attribute_set->mutable_comp_info()->set_price(td.aspreq_data.comp_price);
            media_attribute_set->mutable_comp_info()->set_bid_mode(td.aspreq_data.comp_bidmod);
            media_attribute_set->mutable_comp_info()->set_brand_name(td.aspreq_data.comp_brand_name);
            media_attribute_set->mutable_comp_info()->set_title(td.aspreq_data.comp_title);
            media_attribute_set->mutable_comp_info()->set_desc(td.aspreq_data.comp_desc);
            CDEBUG_LOG("media_attribute_set set comp_info %u_%u_%u_%s_%s_%s", 
                    media_attribute_set->comp_info().competitor(),
                    media_attribute_set->comp_info().price(),
                    media_attribute_set->comp_info().bid_mode(),
                    media_attribute_set->comp_info().brand_name().c_str(),
                    media_attribute_set->comp_info().title().c_str(),
                    media_attribute_set->comp_info().desc().c_str());
        }

        if (g_switches_on(enable_general_trans_huawei_search_info)) {
            HuaweiSearchInfo* huawei_search_info = media_attribute_set->mutable_huawei_search_info();
            huawei_search_info->set_qry(td.aspreq_data.huawei_search_info.qry.c_str());
            huawei_search_info->set_chnl(td.aspreq_data.huawei_search_info.chnl.c_str());
            CDEBUG_LOG("huawei_search_info set qry[%s] chnl[%s]",
                            td.aspreq_data.huawei_search_info.qry.c_str(),
                            td.aspreq_data.huawei_search_info.chnl.c_str());
            for (size_t i = 0; i < td.aspreq_data.huawei_search_info.relevance.size(); i++) {
                huawei_search_info->add_relevance(td.aspreq_data.huawei_search_info.relevance[i]);
                CDEBUG_LOG("huawei_search_info add relevance[%u]",
                                td.aspreq_data.huawei_search_info.relevance[i]);
            }
            for (size_t i = 0; i < td.aspreq_data.huawei_search_info.kws.size(); i++) {
                HuaweiKwItem* huawei_kw_item = huawei_search_info->add_kws();
                huawei_kw_item->set_type(td.aspreq_data.huawei_search_info.kws[i].type);
                huawei_kw_item->set_kw(td.aspreq_data.huawei_search_info.kws[i].kw.c_str());
                CDEBUG_LOG("huawei_search_info add kw_item: type[%u] kw[%s]",
                                td.aspreq_data.huawei_search_info.kws[i].type,
                                td.aspreq_data.huawei_search_info.kws[i].kw.c_str());
            }
        }

        if (g_switches_on(increase_ratio_into_proxy)) {
            // increase_ratios
            for (std::vector<std::pair<std::string, float> >::iterator it = td.aspreq_data.increase_ratios.begin();
                    it != td.aspreq_data.increase_ratios.end(); it++) {
                IncreaseRatios* increase_ratios = media_attribute_set->add_increase_ratios();
                increase_ratios->set_pkg_info(it->first);
                increase_ratios->set_increase_ratio(it->second);
                CDEBUG_LOG("IncreaseRatios add pkg_info[%s], increase_ratio[%.2f]", it->first.c_str(), it->second);
            }
        }
    }

    if (g_switches_on(buy_sell_into_proxy)) {
        as_general_trans_info->set_crowd_tag(td.cvt_crowd());
        CDEBUG_LOG("BuySell add crowd_tag[%u]", td.cvt_crowd());
    }

    {
        for (auto userid: td.active_blacklist_userids) {
            as_general_trans_info->add_active_blacklist_userids(userid);
        }
        CDEBUG_LOG("send active_blacklist_userids[%u] into bs", td.active_blacklist_userids.size());
    }

    if (g_switches_on(apk_target_forward)) {
        as_general_trans_info->set_bs_gmvq_xbox_name(td.aspreq_data.dc_req_pkg);
        CDEBUG_LOG("add media apk name info bs");
    }

    if (g_switches_on(sdk_applist_xbox)) {
        for (size_t i = 0; i < td.applist_from_sdklog_vec.size(); ++i) {
            as_general_trans_info->add_applist_from_sdklog(td.applist_from_sdklog_vec[i]);
            CDEBUG_LOG("set sdk applist %lu succ",td.applist_from_sdklog_vec[i]);
        }
    }

    if (g_switches_on(bes_bs_assistq_xbox)) {
        for (uint32_t bs_assistq : td.bes_bs_assistq_vector) {
            as_general_trans_info->add_bes_bs_assistq_vector(bs_assistq);
        }
        CDEBUG_LOG("bes_bs_assistq trans bes_bs_assistq_vector size[%u] to bsproxy",
                as_general_trans_info->bes_bs_assistq_vector_size());
    }
    
    // 将智能人群这块后移到获得嗅探状态后
    if (!g_switches_on(bes_remark_feedproxy_post)) {
        // 再营销离线词表查询，如果命中会替换 td.bes_target_tag_vec
        if (g_switches_on(bes_remarket_v6)) {
            const feed::feedas::new_dict::z::BesRemarkTagDict::V* dict_result_ptr = NULL;
            
            // 使用小写后的md5进行查询，与之前UC查询对齐
            std::string md5_deviceid = td.aspreq_data.device_id;
            std::transform(md5_deviceid.begin(), md5_deviceid.end(), md5_deviceid.begin(), ::tolower);
        
            char tmp_str[NORMAL_BUFFER_LEN];
            if (md5_deviceid.length() != 32) {
                tmp_str[0] = '\0';
                MDString(tmp_str, const_cast<char*>(md5_deviceid.c_str()));
                md5_deviceid = tmp_str;
            }
            CDEBUG_LOG("FeedproxyProcessModule: parse request get deviceid[%s] md5_deviceid[%s]", 
                    td.aspreq_data.device_id, md5_deviceid.c_str());

            // 使用 md5_deviceid 查询离线词表，如果命中则替换 bes_target_tag_vec 中的tag
            if ((dict_result_ptr = BesRemarkTagDict::seek(md5_deviceid.c_str())) != NULL) {
            
                uint32_t bes_remark_tag = dict_result_ptr->bes_target_tag();

                td.bes_target_tag_vec.clear();
                td.bes_target_tag_vec.emplace_back(bes_remark_tag);

                CDEBUG_LOG("(FeedproxyProcessModule)BesRemarkTagDict: find md5_deviceid[%s]->bes_remark_tag[%u]", 
                        md5_deviceid.c_str(), bes_remark_tag);
            } else {
                CDEBUG_LOG("(FeedproxyProcessModule)BesRemarkTagDict: not find");
            }
        }

        // ****** 后续该块废弃 ****** //
        int bes_target_tag_userid_cnt = 0;  //统计透传userid数目，判断是否小于阈值
        std::set<uint64_t> bes_target_tag_userid_set;  //存储透传userid，用于去重
        //联盟智能定向产品升级，存储 userid与tag+优先级 的对应关系
        std::map<uint64_t, std::pair<uint32_t, uint32_t> >& automedia_userid_tag_priority
                                                            = td._automedia_userid_tag_priority;
        automedia_userid_tag_priority.clear();
        //联盟智能定向产品升级，存储 userid与mining_type 的对应关系
        std::map<uint64_t, uint32_t>& automedia_userid_mining_type = td._automedia_userid_mining_type;
        automedia_userid_mining_type.clear();

        //联盟智能定向产品升级v3, 使用vector存储 tag -> priority的关系, 用于tag后续遍历的排序
        std::vector<std::pair<uint32_t, uint32_t>>& automedia_tag_priority_vec = td._automedia_tag_priority_vec;
        automedia_tag_priority_vec.clear();

        // 整合智能人群召回功能, 后续替代前面的代码
        if (g_switches_on(auto_media_update_feedas_v4)) {

            // 0.初始化
            // 保存tag -> priority 的关系，为了后续sort后进行遍历
            std::vector<std::pair<uint32_t, uint32_t>>& automedia_tag_priority_vec = td._automedia_tag_priority_vec;
            automedia_tag_priority_vec.clear();
            // 记录透传userid->tag的映射，后续来做cache流量中bes_target_tag的补充打点
            std::unordered_map<uint64_t, uint32_t>& automedia_userid_map_tag = td._automedia_userid_map_tag;
            automedia_userid_map_tag.clear();
            // 记录透传userid的set，保证一个userid只透传一次
            std::set<uint64_t>& bes_target_tag_userid_set = td._bes_target_tag_userid_set;
            bes_target_tag_userid_set.clear();

            // 1.遍历人群tag_list
            for (size_t i = 0; i < td.bes_target_tag_vec.size(); ++i) {

                // 人群tag
                uint32_t tmp_bes_target_tag = td.bes_target_tag_vec[i];
                const feed::feedas::new_dict::z::AutoMediaMiningtypeUseridDict::V* dict_result_ptr = NULL;
                if ((dict_result_ptr = AutoMediaMiningtypeUseridDict::seek(tmp_bes_target_tag)) != NULL) {
                    CDEBUG_LOG("in automedia_miningtype_userid_dict (FeedproxyProcessModule) "
                            "found bes_target_tag[%u]", tmp_bes_target_tag);

                    //根据tag查询词典，获取tag优先级
                    uint32_t tmp_tag_priority = dict_result_ptr->tag_priority();

                    // 存储<tag, priority> 后续按priority排序
                    automedia_tag_priority_vec.push_back(std::pair<uint32_t, uint32_t>
                            (tmp_bes_target_tag, tmp_tag_priority));
                    CDEBUG_LOG("auto_media_update_feedas_v4->automedia_tag_priority_vec push <%u, %u>",
                            tmp_bes_target_tag, tmp_tag_priority);

                }
            }

            // 2. 透传automedia_userid_miningtype -> <userid, mining_type, tag>
        
            // 利用优先级对tag进行排序
            sort(automedia_tag_priority_vec.begin(), automedia_tag_priority_vec.end(), tag_priority_compare);
        
            // 透传userid的限制
            int auto_media_userid_cnt = 0;  //联盟智能定向产品升级，统计透传userid数目，判断是否小于阈值
            uint32_t bes_target_tag_to_userid_num_limit = 0;
            if (PD()->global_params_conf->has_bes_target_tag_to_userid_num_limit()) {
                bes_target_tag_to_userid_num_limit =
                    PD()->global_params_conf->bes_target_tag_to_userid_num_limit();  //透传userid数目上限
            }

            // 遍历tag，每个tag后续挂载的广告按字典读取的顺序进行透传，注意需要去重
            std::vector<std::pair<uint32_t, uint32_t>>::iterator it = automedia_tag_priority_vec.begin();
            for (; it != automedia_tag_priority_vec.end(); ++it) {

                if (auto_media_userid_cnt >= bes_target_tag_to_userid_num_limit) {
                    // 目前的userid数目已达到上限，不继续添加userid
                    break;
                }

                uint32_t tmp_bes_target_tag = it->first;
                const feed::feedas::new_dict::z::AutoMediaMiningtypeUseridDict::V* dict_result_ptr = NULL;
                if ((dict_result_ptr = AutoMediaMiningtypeUseridDict::seek(tmp_bes_target_tag)) != NULL) {
                    CDEBUG_LOG("auto_media_update_feedas_v4, automedia_miningtype_userid_dict (FeedproxyProcessModule) "
                            "found bes_target_tag[%u]", tmp_bes_target_tag);

                    // 字典对应的mining_type
                    uint32_t tmp_mining_type = dict_result_ptr->tag_mining_type();

                    // 根据tag查询词典，获取userid_list
                    uint32_t user_id_size = dict_result_ptr->user_id_size();
                    for (int idx = 0; idx < user_id_size; ++idx) {

                        if (auto_media_userid_cnt >= bes_target_tag_to_userid_num_limit) {
                            // 目前的userid数目已达到上限，不继续添加userid
                            break;
                        }

                        uint64_t tmp_user_id = dict_result_ptr->user_id(idx);  //获取userid
                        // 同一个userid，只传送一次(优先级最高的)
                        if (bes_target_tag_userid_set.find(tmp_user_id) != bes_target_tag_userid_set.end()) {
                            CDEBUG_LOG("auto_media_update_feedas_v4, "
                                    "userid[%llu] already in bes_target_tag_userid_set", tmp_user_id);
                            continue;
                        } else {
                            bes_target_tag_userid_set.insert(tmp_user_id);
                            CDEBUG_LOG("auto_media_update_feedas_v4, "
                                    "userid[%llu] add in bes_target_tag_userid_set", tmp_user_id);
                        }

                        // 记录userid->tag的映射关系, 之前已经确定userid的唯一性
                        automedia_userid_map_tag[tmp_user_id] = tmp_bes_target_tag;
                        CDEBUG_LOG("auto_media_update_feedas_v4, "
                                "automedia_userid_map_tag[%llu] = [%u]", tmp_user_id, tmp_bes_target_tag);

                        // 透传 <userid, mining_type, bes_tag_target>
                        auto_media_userid_cnt++;
                        AutomediaUseridMiningtype* automedia_userid_miningtype =
                            as_general_trans_info->add_automedia_userid_miningtype();
                        if (automedia_userid_miningtype != NULL) {
                            automedia_userid_miningtype->set_userid(tmp_user_id);
                            automedia_userid_miningtype->set_tag_mining_type(tmp_mining_type);
                            automedia_userid_miningtype->set_bes_target_tag(tmp_bes_target_tag);
                        
                            CDEBUG_LOG("in (FeedproxyProcessModule) parse as_general_trans_info "
                                    "automedia_userid_miningtype idx[%u] "
                                    "set userid[%lu] mining_type[%u] bes_target_tag[%u]",
                                    auto_media_userid_cnt,
                                    tmp_user_id, tmp_mining_type, tmp_bes_target_tag);
                        }
                    }
                }
            }

        }
    }

    if (g_switches_on(enable_cuid_tag_and_user_source)) {
        // 如果开关开启则透传cuid_tag_new, 否则透传cuid_tag
        uint32_t src_id = td.aspreq_data.src_id[0];
        std::string haokan_cuid_tag_srcids = PD()->global_params_conf->haokan_cuid_tag_srcids();
        if (FLAGS_enable_xbox_haokan_cuid_tag 
                && is_src_in_config(haokan_cuid_tag_srcids, src_id)) {
            as_general_trans_info->set_cuid_tag(td.cuid_tag_new);
            CDEBUG_LOG("common_info as_general_trans_info set cuid_tag:[%u] by cuid_tag_new",
                    td.cuid_tag_new);
        } else {
            as_general_trans_info->set_cuid_tag(td.cuid_tag);
            CDEBUG_LOG("common_info as_general_trans_info set cuid_tag:[%u]",
                    td.cuid_tag);
        }
    }

    // 透传passport_user_id_ums到feedbs
    if (td.aspreq_data.passport_user_id_ums > 0) {
        as_general_trans_info->set_passport_user_id_ums(td.aspreq_data.passport_user_id_ums);
        CDEBUG_LOG("common_info as_general_trans_info set passport_user_id_ums:[%lu]",
                td.aspreq_data.passport_user_id_ums);
    }

    uint32_t is_low_quality_control = 0;
    const SrcConf* src_conf = PD()->get_freq_control_src_conf(src_id);
    if (src_conf != NULL && src_conf->has_is_low_quality_control()) {
        is_low_quality_control = src_conf->is_low_quality_control();
    }

    if (is_low_quality_control == 1) {
        as_general_trans_info->set_freq_click_num(uc_ctx->get_freq_click_cnt()); 
        as_general_trans_info->set_dt_asset(wise_dt_attr_info.asset_id); 
        as_general_trans_info->set_dt_income(wise_dt_attr_info.income_id); 
        as_general_trans_info->set_dt_consumption(wise_dt_attr_info.consumption_id); 
        CDEBUG_LOG("common_info as_general_trans_info set low_quality_control info:" 
                "click_cnt[%u] asset_id[%u], income[%u], consumption_id[%u]",
                as_general_trans_info->freq_click_num(),
                as_general_trans_info->dt_asset(),
                as_general_trans_info->dt_income(),
                as_general_trans_info->dt_consumption()
                );

    }

    CDEBUG_LOG("Use common_info as_general_trans_info");
    if (strlen(td.aspreq_data.dislike_no_dsp) > 0 && 
            td.aspreq_data.dislike_no_dsp[0] == '1') {
        as_general_trans_info->set_dislike_no_dsp(1);
        CDEBUG_LOG("common_info as_general_trans_info set dislike_no_dsp:[1]");
    }

    if (strlen(td.aspreq_data.bes_arti_id) > 0) {
        as_general_trans_info->set_bes_arti_id(td.aspreq_data.bes_arti_id);
        CDEBUG_LOG("common_info as_general_trans_info set bes_arti_id:[%s]",
                td.aspreq_data.bes_arti_id);
    }
    if (strlen(td.aspreq_data.bes_arti_author_id) > 0) {
        as_general_trans_info->set_bes_arti_author_id(td.aspreq_data.bes_arti_author_id);
        CDEBUG_LOG("common_info as_general_trans_info set bes_arti_author_id:[%s]",
                td.aspreq_data.bes_arti_author_id);
    }
    if (strlen(td.aspreq_data.bes_arti_source) > 0) {
        as_general_trans_info->set_bes_arti_source(td.aspreq_data.bes_arti_source);
        CDEBUG_LOG("common_info as_general_trans_info set bes_arti_source:[%s]",
                td.aspreq_data.bes_arti_source);
    }
    if (strlen(td.aspreq_data.bes_arti_title) > 0) {
        as_general_trans_info->set_bes_arti_title(td.aspreq_data.bes_arti_title);
        CDEBUG_LOG("common_info as_general_trans_info set bes_arti_title:[%s]",
                td.aspreq_data.bes_arti_title);
    }
    if (strlen(td.aspreq_data.bes_arti_category) > 0) {
        as_general_trans_info->set_bes_arti_category(td.aspreq_data.bes_arti_category);
        CDEBUG_LOG("common_info as_general_trans_info set bes_arti_category:[%s]",
                td.aspreq_data.bes_arti_category);
    }
    if (strlen(td.aspreq_data.bes_arti_label) > 0) {
        as_general_trans_info->set_bes_arti_label(td.aspreq_data.bes_arti_label);
        CDEBUG_LOG("common_info as_general_trans_info set bes_arti_label:[%s]",
                td.aspreq_data.bes_arti_label);
    }
    as_general_trans_info->set_media_id(td.aspreq_data.media_id);
    CDEBUG_LOG("common_info as_general_trans_info set media_id:[%lu]", td.aspreq_data.media_id);

    if (g_switches_on(add_trace_tag) && td.aspreq_data.mri_trace_tag >= 0) {
        as_general_trans_info->set_trace_tag(td.aspreq_data.mri_trace_tag);
        CDEBUG_LOG("as_general_trans_info set trace_tag:[%ld]", td.aspreq_data.mri_trace_tag);
	}
    if (g_switches_on(bes_mt_transform_type_flag)) {
        as_general_trans_info->set_mt_transform_type(td.bes_mt_transform_type);
        CDEBUG_LOG("new type interface common_info as_general_trans_info set bes_mt_transform_type:[%lu]",
                td.bes_mt_transform_type);
    }

    if (g_switches_on(trans_article_nid_to_bs)) {
        as_general_trans_info->set_article_nid(td.aspreq_data.article_nid);
        CDEBUG_LOG("set_article_nid to bs nid[%s]", td.aspreq_data.article_nid);
    }

    if (g_switches_on(pass_device_id_encrypt_type)) {
        if (td.aspreq_data.device_id_encrypt_type != NULL && td.aspreq_data.device_id_encrypt_type[0] != '\0'){
            as_general_trans_info->set_device_id_encrypt_type(td.aspreq_data.device_id_encrypt_type);
            CDEBUG_LOG("set_device_id_encrypt_type[%s]", td.aspreq_data.device_id_encrypt_type);
        }
    }

    as_general_trans_info->set_sp_page_id(td.aspreq_data.sp_page_id);
    CDEBUG_LOG("as_general_trans_info set_sp_page_id[%lu]", as_general_trans_info->sp_page_id());
    
    as_general_trans_info->set_sp_wd_title(td.aspreq_data.sp_wd_title);
    CDEBUG_LOG("as_general_trans_info set_sp_wd_title[%s]", as_general_trans_info->sp_wd_title().c_str());

    if (g_switches_on(enable_feedunifysortq)) {
        feeduserq_if::FeedUserqRes* feedunifysortq_res = as_general_trans_info->mutable_feedunifysortq_res();
        uint32_t vec_len = td._feedunifysortq_res.vec_len();
        feedunifysortq_res->set_vec_len(vec_len);

        for (uint32_t i = 0; i < vec_len; ++i) {
            feeduserq_if::UserVector* p_user_vector = feedunifysortq_res->add_user_vector();
            if (p_user_vector != NULL) {
                p_user_vector->set_idx(i);
                p_user_vector->set_weight(td._feedunifysortq_res.user_vector(i).weight());
                CDEBUG_LOG("feedunifysortq, idx[%lu], weight[%f]", i,
                           td._feedunifysortq_res.user_vector(i).weight());
            }
        }
        CDEBUG_LOG("as_general_trans_info add feedunifysortq uservec, size[%u]", vec_len);
    }

    // 向bs透传查询mtq所需的userq & xbox_name
    if (g_switches_on(trans_mtqusrq_to_bs)
        && g_switches_on(program_idea)) {
        
        // set mapper_user_data
        feeduserq_if::FeedUserqRes* mtquserq_res = as_general_trans_info->mutable_mtquserq_res();
        if (g_switches_on(enable_credit_imageuserq)) {
            uint32_t vec_len = td._imageuserq_res.vec_len() + td._credit_imageuserq_res.vec_len();
            mtquserq_res->set_vec_len(vec_len);

            for (uint32_t i = 0; i < vec_len; ++i) {
                feeduserq_if::UserVector* p_user_vector = mtquserq_res->add_user_vector();
                if (p_user_vector != NULL) {
                    p_user_vector->set_idx(i);
                    if (i < td._imageuserq_res.vec_len()) {
                        p_user_vector->set_weight(td._imageuserq_res.user_vector(i).weight());
                    } else {
                        p_user_vector->set_weight(td._credit_imageuserq_res.user_vector(i - td._imageuserq_res.vec_len()).weight());
                    }
                }
            }
            CDEBUG_LOG("as_general_trans_info add imageq uservec, size[%u]", vec_len);
        } else {
            uint32_t vec_len = td._imageuserq_res.vec_len();
            mtquserq_res->set_vec_len(vec_len);

            for (uint32_t i = 0; i < vec_len; ++i) {
                feeduserq_if::UserVector* p_user_vector = mtquserq_res->add_user_vector();
                if (p_user_vector != NULL) {
                    p_user_vector->set_idx(i);
                    p_user_vector->set_weight(td._imageuserq_res.user_vector(i).weight());
                }
            }
            CDEBUG_LOG("as_general_trans_info add imageq uservec, size[%u]", vec_len);
        }
        // xbox name
        as_general_trans_info->set_mtq_xbox_name(td.mtq_xbox_name);
        CDEBUG_LOG("as_general_trans_info set_mtq_xbox_name[%s]", td.mtq_xbox_name.c_str());
    }
    
    if (g_switches_on(add_bs_deep_mtq_xbox)) {
        as_general_trans_info->set_deep_mtq_xbox_name(td.deep_mtq_xbox_name);
        CDEBUG_LOG("as_general_trans_info set_deep_mtq_xbox_name[%s]", td.deep_mtq_xbox_name.c_str());
        as_general_trans_info->set_deep_mtq_uservec_loc(td.deep_mtq_uservec_loc);
        CDEBUG_LOG("as_general_trans_info set_deep_mtq_uservec_loc[%s]", td.deep_mtq_uservec_loc.c_str());
    }

    if (g_switches_on(enable_set_primary_mtq_uservec_len)) {
        as_general_trans_info->set_primary_mtq_uservec_len(td.primary_mtq_uservec_len);
        CDEBUG_LOG("as_general_trans_info set_primary_mtq_uservec_len[%u]", td.primary_mtq_uservec_len);
    }

    //向bs透传bs deeproiq所需要的userq & xbox name
    if (FLAGS_enable_bs_deeproiq && g_switches_on(enable_bs_deeproiq)) {
        // set mapper_user_data
        feeduserq_if::FeedUserqRes* bs_deeproiuserq_res = as_general_trans_info->mutable_bs_deeproiuserq_res();
        uint32_t vec_len = td._bs_deeproiuserq_res.vec_len();
        bs_deeproiuserq_res->set_vec_len(vec_len);

        for (uint32_t i = 0; i < vec_len; ++i) {
            feeduserq_if::UserVector* p_user_vector = bs_deeproiuserq_res->add_user_vector();
            if (p_user_vector != NULL) {
                p_user_vector->set_idx(i);
                p_user_vector->set_weight(td._bs_deeproiuserq_res.user_vector(i).weight());
            }
        }
        CDEBUG_LOG("as_general_trans_info add bs deeproiuserq uservec, size[%u]", vec_len);
        // xbox name
        as_general_trans_info->set_bs_deeproiq_xbox_name(td.bs_deeproiq_xbox_name);
        CDEBUG_LOG("as_general_trans_info set_bs_deeproiq_xbox_name[%s]", td.bs_deeproiq_xbox_name.c_str());
    }

    //向bs透传mtq eplay所需要的userq & xbox name
    if (g_switches_on(enable_mtq_eplay)) {
        // set mapper_user_data
        feeduserq_if::FeedUserqRes* mtq_eplay_res = as_general_trans_info->mutable_mtq_eplay_res();
        uint32_t vec_len = td._mtq_eplay_res.vec_len();
        mtq_eplay_res->set_vec_len(vec_len);

        for (uint32_t i = 0; i < vec_len; ++i) {
            feeduserq_if::UserVector* p_user_vector = mtq_eplay_res->add_user_vector();
            if (p_user_vector != NULL) {
                p_user_vector->set_idx(i);
                p_user_vector->set_weight(td._mtq_eplay_res.user_vector(i).weight());
            }
        }
        CDEBUG_LOG("as_general_trans_info add mtq eplay uservec, size[%u]", vec_len);
        // xbox name
        as_general_trans_info->set_mtq_eplay_xbox_name(td.mtq_eplay_xbox_name);
        CDEBUG_LOG("as_general_trans_info set_mtq_eplay_xbox_name[%s]", td.mtq_eplay_xbox_name.c_str());
    }

    if (g_switches_on(enable_mtq_comb_data)) {
        as_general_trans_info->set_mtq_cmd_name(td.mtq_cmd_name);
        as_general_trans_info->set_mtq_comb_feasign(td.mtq_comb_feasign);
    }

    if (g_switches_on(prog_super_framework)) {
        as_general_trans_info->set_is_prog_super_framework(td.is_prog_super_framework);
        CDEBUG_LOG("as_general_trans_info set_is_prog_super_framework[%u]", td.is_prog_super_framework);
    }

    if (g_switches_on(mt_mulit_size_info)) {
        if (!td.aspreq_data.mt_group_list.empty()) {
            for (size_t i = 0; i < td.aspreq_data.mt_group_list.size(); ++i) {
                mt_style_info mt_style_info_t = td.aspreq_data.mt_group_list[i]; 
                feed::MtSizeInfo* mt_size_info_t = as_general_trans_info->add_mt_size_info();
                if (mt_size_info_t != NULL) {
                    mt_size_info_t->set_mt_id(mt_style_info_t.mt_id.c_str());
                    mt_size_info_t->set_width(mt_style_info_t.width);
                    mt_size_info_t->set_height(mt_style_info_t.height);
                    CDEBUG_LOG("set mt_id[%s] width[%u] height[%u]",
                        mt_style_info_t.mt_id.c_str(), mt_style_info_t.width, mt_style_info_t.height);
                }
            }
        }

        if (g_switches_on(enable_bes_comp_mt_whitelist)) {
            uint32_t src_id = td.aspreq_data.src_id[0];
            const char* tu = td.aspreq_data.chargelog[0].tu;
            for (size_t i = 0; i < td.aspreq_data.mt_group_list.size(); ++i) {
                mt_style_info mt_style_info_t = td.aspreq_data.mt_group_list[i];
                uint32_t mt_id = 0;
                if (convert_to_uint32(mt_style_info_t.mt_id.c_str(), &mt_id) == 0) {
                    auto* res_ptr = BesNewstyleMtWhitelistDict::seek(src_id, tu, mt_id);
                    if (!res_ptr) {
                        res_ptr = BesNewstyleMtWhitelistDict::seek(src_id, "*", mt_id);
                    }
                    if (!res_ptr) {
                        continue;
                    }

                    for (size_t j = 0; j < res_ptr->newstyle_mt_list_size(); ++j) {
                        uint32_t comp_mt_id = res_ptr->newstyle_mt_list(j);
                        std::string mt_id_with_comp_id;
                        base::string_printf(&mt_id_with_comp_id, "%u,%u", mt_id, comp_mt_id);
                        feed::MtSizeInfo* mt_size_info_t = as_general_trans_info->add_mt_size_info();
                        if (mt_size_info_t != NULL) {
                            mt_size_info_t->set_mt_id(mt_id_with_comp_id.c_str());
                            mt_size_info_t->set_width(mt_style_info_t.width);
                            mt_size_info_t->set_height(mt_style_info_t.height);
                            CDEBUG_LOG("set mt_id[%s] width[%u] height[%u]",
                                                mt_id_with_comp_id.c_str(), mt_style_info_t.width, mt_style_info_t.height);
                        }
                    }
                }
            }
        }

        const MtStrategyDesc* mt_strategy_desc = PD()->get_mt_strategy_desc("advanced_user_mt_adj_video");
        if (mt_strategy_desc
                && as_general_trans_info->mt_size_info_size() == 0
                && is_src_in_config(mt_strategy_desc->src_id_list(), td.aspreq_data.src_id[0])
                && is_filter_id_in_config(mt_strategy_desc->filter_id_list(), td._ums_advanced_user)) {
            CDEBUG_LOG("src_id[%d] in mt_strategy_conf advanced_user_mt_adj_video", td.aspreq_data.src_id[0]);
            const char* str_to_split = mt_strategy_desc->mt_id_list().c_str();
            for (base::StringSplitter s(str_to_split, ','); s; ++s) {
                std::string mt_str(s.field(), s.length());
                feed::MtSizeInfo* mt_size_info_t = as_general_trans_info->add_mt_size_info();
                if (mt_size_info_t != NULL) {
                    mt_size_info_t->set_mt_id(mt_str.c_str());
                    CDEBUG_LOG("feedproxy_req mt_group advanced_user_adj [%s]", mt_str.c_str());
                }
            }
        }
    }
    

    if (g_switches_on(enable_risk_trade)) {
        if (!td.aspreq_data.risk_trade_id_list.empty()) {
            for (size_t i = 0; i < td.aspreq_data.risk_trade_id_list.size(); ++i) {
               as_general_trans_info->add_risk_control_trade_id(td.aspreq_data.risk_trade_id_list[i]);
               CDEBUG_LOG("set trade_id[%u] for aspreq", td.aspreq_data.risk_trade_id_list[i]);
            }
        }
    }

    if (g_switches_on(budget_exp)) {
        switch (td.aspreq_data.budget_bucket_id) {
            case BASE_BUCKET_ID: //大盘组:8001
                as_general_trans_info->set_budget_id(FLAGS_base_budget_id);
                break;
            case EXP_BUCKET_ID: //实验组:8002
                as_general_trans_info->set_budget_id(FLAGS_exp_budget_id);
                break;
            case DZ_BUCKET_ID: //对照组:8003
                as_general_trans_info->set_budget_id(FLAGS_dz_budget_id);
                break;
            default: //其余非法值:8001 大盘组
                as_general_trans_info->set_budget_id(FLAGS_base_budget_id);
                break;
        }
        CDEBUG_LOG("budget control exp framework, budget id:%u", as_general_trans_info->budget_id());
    }
    common_info->set_advanced_user(td._ums_advanced_user);
    CDEBUG_LOG("common_info set advanced_user[%u]", common_info->advanced_user());
    as_general_trans_info->set_education_weight(upin_ctx->get_wise_dt_attr_info().education_weight);
    CDEBUG_LOG("as_general_trans_info set education_weight[%u]", as_general_trans_info->education_weight());
    common_info->set_need_funnel_info(td.aspreq_data.need_funnel_info);
    if (g_switches_on(enable_mri_second_sample)) {
        common_info->set_need_funnel_info(td.mri_need_trace);
    }
    CDEBUG_LOG("common_info set need_funnel_info[%u]", td.aspreq_data.need_funnel_info);
    common_info->set_need_simulation_log(td.aspreq_data.need_simulation_info);
    CDEBUG_LOG("common_info set need_simulation_info[%u]", td.aspreq_data.need_simulation_info);
    common_info->set_need_all_simulation_log(td.aspreq_data.need_all_simulation_info);
    CDEBUG_LOG("common info set need_all_simulation_info[%u]", td.aspreq_data.need_all_simulation_info);

    if (g_switches_on(auto_diagnose_pblog)) {
        common_info->set_auto_diagnose_log_used(td.aspreq_data.need_auto_diagnose_info == 0 ? false : true);
        CDEBUG_LOG("common_info set auto_diagnose_log_used [%d]",
                td.aspreq_data.need_auto_diagnose_info);
    }

    bool ignore_rta = td.aspreq_data.bes_stra.ignore_feedas_module & TU_IGNORE_RTA;
    if (ignore_rta && g_switches_on(pass_ignore_rta_to_proxy)) {
        td.aspreq_data.bes_stra.ignore_proxy_module |= feed::feedproxy::IGNORE_MODULE_RTABS;
    }

    common_info->set_ignore_module(td.aspreq_data.bes_stra.ignore_proxy_module);
    CDEBUG_LOG("ignore_module is:[%u]", td.aspreq_data.bes_stra.ignore_proxy_module);

    as_general_trans_info->set_education_confidence(upin_ctx->get_wise_dt_attr_info().edu_confidence);
    as_general_trans_info->set_marriage_confidence(upin_ctx->get_wise_dt_attr_info().marriage_confidence);
    CDEBUG_LOG("as_general_trans_info set education_confidence[%u], marriage_confidence[%u]", 
            as_general_trans_info->education_confidence(), as_general_trans_info->marriage_confidence());

    if (g_switches_on(add_getui_iad_ex)) {
        add_getui_iad_ex(q_ctx);
    }

    if (g_switches_on(add_iad_ex)) {
        for (int i = 0; i < td.aspreq_data.iad_ex_list.size(); ++i) {
            as_general_trans_info->add_iad_ex(td.aspreq_data.iad_ex_list[i]);
            CDEBUG_LOG("add genneral iad:%u", as_general_trans_info->iad_ex(i));
        }  
    }
    if (g_switches_on(add_float_blue_word)) {
        for (int i = 0; i < td.aspreq_data.float_blue_word_list.size(); ++i) {
            as_general_trans_info->add_float_blue_word_list(td.aspreq_data.float_blue_word_list[i]);
            CDEBUG_LOG("add genneral blue word:%s", as_general_trans_info->float_blue_word_list(i).c_str());
        }  
    }
    if (g_switches_on(add_did)) {
        as_general_trans_info->set_did(td.intent_did);
        CDEBUG_LOG("intent_did:%d", as_general_trans_info->did());
    }

    if (g_switches_on(enable_fc_click_ad)) {
        for (size_t i = 0; i < td._fc_click_ad_list.size(); ++i) {
            as_general_trans_info->add_fc_click_ad_list(td._fc_click_ad_list[i]);
            CDEBUG_LOG("as_general_trans_info set fc_click_ad %llu succ",td._fc_click_ad_list[i]);
        }
    }

    if (g_switches_on(enable_fc_conv_ad)) {
        for (size_t i = 0; i < td._fc_conv_ad_list.size(); ++i) {
            as_general_trans_info->add_fc_conv_ad_list(td._fc_conv_ad_list[i]);
            CDEBUG_LOG("as_general_trans_info set fc_conv_ad %llu succ",td._fc_conv_ad_list[i]);
        }
    }

    if( g_switches_on(enable_parse_bes_feed_fc_clk_title) || g_switches_on(enable_parse_bes_feed_fc_clk_title_lite_intent) ){
        for (size_t i = 0; i < td.click_titles_180days.size(); ++i){
            as_general_trans_info->add_bes_fc_feed_title_180day(td.click_titles_180days[i].c_str());
            CDEBUG_LOG("as_general_trans_info add bes_fc_feed_title_180day [%s]", td.click_titles_180days[i].c_str());
        }
    }

    if( g_switches_on(enable_parse_bes_appstore_search_query) || g_switches_on(enable_parse_bes_appstore_search_query_lite_intent) || g_switches_on(enable_parse_bes_appstore_search_query_fix)){
        std::set<std::string> sd_query_dedup_set;
        for (size_t i = 0; i < td.appstore_search_query_list_long.size(); ++i){
            if(sd_query_dedup_set.find(td.appstore_search_query_list_long[i]) == sd_query_dedup_set.end()) {
                as_general_trans_info->add_bes_app_store_query(td.appstore_search_query_list_long[i]);
                sd_query_dedup_set.insert(td.appstore_search_query_list_long[i]);
                CDEBUG_LOG("as_general_trans_info add bes_app_store_query [%s]", td.appstore_search_query_list_long[i].c_str());
            }
        }
    }

    if (g_switches_on(enable_add_isp_id)) {
        if (td.aspreq_data.adx_trans_req.has_mobile()) {
            if (td.aspreq_data.adx_trans_req.mobile().has_isp_id()) {
                uint32_t isp_id = td.aspreq_data.adx_trans_req.mobile().isp_id();
                as_general_trans_info->set_isp_id(isp_id);
                CDEBUG_LOG("as_general_trans_info add isp_id [%u]", isp_id);
            } else if (g_switches_on(enable_parse_operators) || g_switches_on(enable_parse_operators_lite_intent)) {
                if (td.is_parse_operator_id && td.operator_id > 0) {
                    uint32_t isp_id = td.operator_id;
                    as_general_trans_info->set_isp_id(isp_id);
                    CDEBUG_LOG("as_general_trans_info add isp_id [%u] from intent service", isp_id);
                }
            } else {
                as_general_trans_info->set_isp_id(0);
                CDEBUG_LOG("as_general_trans_info add isp_id error, isp_id value error");
            }
        } else if (g_switches_on(enable_parse_operators) || g_switches_on(enable_parse_operators_lite_intent)) {
            if (td.is_parse_operator_id && td.operator_id > 0) {
                uint32_t isp_id = td.operator_id;
                as_general_trans_info->set_isp_id(isp_id);
                CDEBUG_LOG("as_general_trans_info add isp_id [%u] from intent service", isp_id);
            }
        } else {
            CDEBUG_LOG("as_general_trans_info add isp_id error, mobile info error");
            as_general_trans_info->set_isp_id(0);
        }
        // 使用 意图返回的设备信息补余
        if (g_switches_on(enable_append_isp_id) && as_general_trans_info->isp_id() == 0 &&
                                    (td.is_parse_operator_id && td.operator_id > 0)) {
                uint32_t isp_id = td.operator_id;
                as_general_trans_info->set_isp_id(isp_id);
                CDEBUG_LOG("as_general_trans_info add isp_id [%u] from intent service", isp_id);
        }

    }

    if (g_switches_on(enable_bes_phone_loc_log)) {
        uint32_t merged_phone_loc_pid = td.merged_phone_loc_pid;
        as_general_trans_info->set_bes_mobilephone_pid(merged_phone_loc_pid);
        CDEBUG_LOG("as_general_trans_info add bes_mobilephone_pid [%u]", merged_phone_loc_pid);
    }


    if (g_switches_on(rta_to_feedproxy)) {
        if (td.aspreq_data.oaid[0] != 0) {
            common_info->set_oaid(td.aspreq_data.oaid);
            CDEBUG_LOG("set oaid[%s] to feedproxy", common_info->oaid().c_str());

            if (g_switches_on(enable_bes_req_dump)) {
                baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                add_req_id->set_stage(AS_PROXY);
                add_req_id->set_id_type(DUMP_OAID);
                add_req_id->set_id_value(feedproxy_request->common_info().oaid());
                CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
            }
        }
        if (td.aspreq_data.device_id_encrypt_type != NULL
                && td.aspreq_data.device_id_encrypt_type[0] != '\0'){
            common_info->set_device_id_encrypt_type(td.aspreq_data.device_id_encrypt_type);
            CDEBUG_LOG("set_device_id_encrypt_type[%s] to feedproxy", td.aspreq_data.device_id_encrypt_type);
        }
        // 向proxy传是否要请求rtabs
        if (is_src_in_config(PD()->global_params_conf->rta_new_framework_src_list(), TD(q_ctx).aspreq_data.src_id[0])) {
            common_info->set_is_already_request_rta(false);
            CDEBUG_LOG("set_is_already_request_rta[false]");
        } else {
            common_info->set_is_already_request_rta(true);
            CDEBUG_LOG("set_is_already_request_rta[true]");
        }
        const std::string& req_besrtabs_by_srcid = PD()->global_params_conf->req_besrtabs_by_srcid();
        if (is_src_in_config(req_besrtabs_by_srcid, td.aspreq_data.src_id[0])) {
            common_info->set_req_besrta_in_proxy_gray(true);
            CDEBUG_LOG("set_req_besrta_in_proxy_gray[true]");
        } else {
            common_info->set_req_besrta_in_proxy_gray(false);
            CDEBUG_LOG("set_req_besrta_in_proxy_gray[false]");
        }
        if (td.aspreq_data.user_ip_str[0] != '\0') {
            common_info->set_user_ipv4_str(td.aspreq_data.user_ip_str);
            CDEBUG_LOG("set_user_ipv4_str[%s]", td.aspreq_data.user_ip_str);
        }

    }
    // 将智能人群这块后移到获得嗅探状态后
    if (g_switches_on(bes_remark_feedproxy_post)) {
        // 再营销离线词表查询，如果命中会替换 td.bes_target_tag_vec
        if (g_switches_on(bes_remarket_v6)) {
            const feed::feedas::new_dict::z::BesRemarkTagDict::V* dict_result_ptr = NULL;
            
            // 使用小写后的md5进行查询，与之前UC查询对齐
            std::string md5_deviceid = td.aspreq_data.device_id;
            std::transform(md5_deviceid.begin(), md5_deviceid.end(), md5_deviceid.begin(), ::tolower);
        
            char tmp_str[NORMAL_BUFFER_LEN];
            if (md5_deviceid.length() != 32) {
                tmp_str[0] = '\0';
                MDString(tmp_str, const_cast<char*>(md5_deviceid.c_str()));
                md5_deviceid = tmp_str;
            }
            CDEBUG_LOG("FeedproxyProcessModule: parse request get deviceid[%s] md5_deviceid[%s]", 
                    td.aspreq_data.device_id, md5_deviceid.c_str());

            // 使用 md5_deviceid 查询离线词表，如果命中则替换 bes_target_tag_vec 中的tag
            if ((dict_result_ptr = BesRemarkTagDict::seek(md5_deviceid.c_str())) != NULL) {
            
                uint32_t bes_remark_tag = dict_result_ptr->bes_target_tag();

                td.bes_target_tag_vec.clear();
                td.bes_target_tag_vec.emplace_back(bes_remark_tag);

                CDEBUG_LOG("(FeedproxyProcessModule)BesRemarkTagDict: find md5_deviceid[%s]->bes_remark_tag[%u]", 
                        md5_deviceid.c_str(), bes_remark_tag);
            } else {
                CDEBUG_LOG("(FeedproxyProcessModule)BesRemarkTagDict: not find");
            }
        }

        // 安装再营销判断嗅探状态
        if (g_switches_on(bes_remark_iad_ex)) {
            // 先判断是再营销的人群，再营销人群tag是唯一的
            if (td.bes_target_tag_vec.size() == 1) {
                const feed::feedas::new_dict::z::BesRemarkInstalledIadexDict::V* dict_result_ptr = NULL;
                uint32_t bes_remark_tag = td.bes_target_tag_vec[0];
                
                CDEBUG_LOG("(FeedproxyProcessModule)bes_remark_iad_ex->bes_remark_tag[%u]", bes_remark_tag);
                
                if ((dict_result_ptr = BesRemarkInstalledIadexDict::seek(bes_remark_tag)) != NULL) {
                    
                    uint32_t bes_remark_installed_appbit = dict_result_ptr->appbit();
                    uint32_t iad_ex_idx = bes_remark_installed_appbit >> REALTIME_APP_IAD_ID_POS_SHIFT;
                    
                    CDEBUG_LOG("(FeedproxyProcessModule)bes_remark_iad_ex->"
                            "bes_remark_tag[%u] dict_appbit[%u] iad_ex_idx[%u]",
                            bes_remark_tag, bes_remark_installed_appbit, iad_ex_idx);
                    
					if (g_switches_on(bes_remark_iad_ex_v2) && 
                            td.aspreq_data.iad_ex_list.size() == 0) {
                        CDEBUG_LOG("(FeedproxyProcessModule)bes_remark_iad_ex->"
                                "bes_remark_tag[%u] iad_ex_size[%u]==0",
                                bes_remark_tag, td.aspreq_data.iad_ex_list.size());
                        td.bes_target_tag_vec.clear();
                    } else if (iad_ex_idx < td.aspreq_data.iad_ex_list.size()) {
                        uint64_t iad_id = td.aspreq_data.iad_ex_list[iad_ex_idx];
                        uint32_t bit_idx = bes_remark_installed_appbit & REALTIME_APP_IAD_ID_POS_MASK;
                        uint64_t iad_id_match = iad_id & (((uint64_t) 1) << bit_idx);
                        
                        CDEBUG_LOG("(FeedproxyProcessModule)bes_remark_iad_ex->"
                                "bes_remark_tag[%u] iad_id[%llu] bit_idx[%u] iad_id_match[%llu]",
                                bes_remark_tag, iad_id, bit_idx, iad_id_match);
                        
                        if (iad_id_match > 0) {
                            CDEBUG_LOG("(FeedproxyProcessModule)bes_remark_iad_ex->"
                                    "bes_remark_tag[%u] iad_id_match[%llu] pass !!!",
                                    bes_remark_tag, iad_id_match);
                        } else {
                            CDEBUG_LOG("(FeedproxyProcessModule)bes_remark_iad_ex->"
                                    "bes_remark_tag[%u] iad_id_match[%llu] clear !!!",
                                    bes_remark_tag, iad_id_match);
                            td.bes_target_tag_vec.clear();
                        }
                    }
                }
            } else {
                CDEBUG_LOG("(FeedproxyProcessModule)bes_remark_iad_ex->bes_remark_tag empty !!!");
            }
        }
        
        // bes_remark_tu_blacklist
        if (g_switches_on(bes_remark_tu_blacklist)) {
            const char* tu = td.aspreq_data.chargelog[0].tu;
            if (BesRemarkTuBlacklist::seek(tu) != NULL) {
                td.bes_target_tag_vec.clear();
                CDEBUG_LOG("tu[%s] is in bes_remark_tu_blacklist, bes_target_tag_vec[%d] clear!!!",
                        tu, td.bes_target_tag_vec.size());
            }
        }

        // ****** 后续该块废弃 ****** //
        int bes_target_tag_userid_cnt = 0;  //统计透传userid数目，判断是否小于阈值
        std::set<uint64_t> bes_target_tag_userid_set;  //存储透传userid，用于去重
        //联盟智能定向产品升级，存储 userid与tag+优先级 的对应关系
        std::map<uint64_t, std::pair<uint32_t, uint32_t> >& automedia_userid_tag_priority
                                                            = td._automedia_userid_tag_priority;
        automedia_userid_tag_priority.clear();
        //联盟智能定向产品升级，存储 userid与mining_type 的对应关系
        std::map<uint64_t, uint32_t>& automedia_userid_mining_type = td._automedia_userid_mining_type;
        automedia_userid_mining_type.clear();

        //联盟智能定向产品升级v3, 使用vector存储 tag -> priority的关系, 用于tag后续遍历的排序
        std::vector<std::pair<uint32_t, uint32_t>>& automedia_tag_priority_vec = td._automedia_tag_priority_vec;
        automedia_tag_priority_vec.clear();

        // 整合智能人群召回功能, 后续替代前面的代码
        if (g_switches_on(auto_media_update_feedas_v4)) {

            // 0.初始化
            // 保存tag -> priority 的关系，为了后续sort后进行遍历
            std::vector<std::pair<uint32_t, uint32_t>>& automedia_tag_priority_vec = td._automedia_tag_priority_vec;
            automedia_tag_priority_vec.clear();
            // 记录透传userid->tag的映射，后续来做cache流量中bes_target_tag的补充打点
            std::unordered_map<uint64_t, uint32_t>& automedia_userid_map_tag = td._automedia_userid_map_tag;
            automedia_userid_map_tag.clear();
            // 记录透传userid的set，保证一个userid只透传一次
            std::set<uint64_t>& bes_target_tag_userid_set = td._bes_target_tag_userid_set;
            bes_target_tag_userid_set.clear();

            // 1.遍历人群tag_list
            for (size_t i = 0; i < td.bes_target_tag_vec.size(); ++i) {

                // 人群tag
                uint32_t tmp_bes_target_tag = td.bes_target_tag_vec[i];
                const feed::feedas::new_dict::z::AutoMediaMiningtypeUseridDict::V* dict_result_ptr = NULL;
                if ((dict_result_ptr = AutoMediaMiningtypeUseridDict::seek(tmp_bes_target_tag)) != NULL) {
                    CDEBUG_LOG("in automedia_miningtype_userid_dict (FeedproxyProcessModule) "
                            "found bes_target_tag[%u]", tmp_bes_target_tag);

                    //根据tag查询词典，获取tag优先级
                    uint32_t tmp_tag_priority = dict_result_ptr->tag_priority();

                    // 存储<tag, priority> 后续按priority排序
                    automedia_tag_priority_vec.push_back(std::pair<uint32_t, uint32_t>
                            (tmp_bes_target_tag, tmp_tag_priority));
                    CDEBUG_LOG("auto_media_update_feedas_v4->automedia_tag_priority_vec push <%u, %u>",
                            tmp_bes_target_tag, tmp_tag_priority);

                }
            }

            // 2. 透传automedia_userid_miningtype -> <userid, mining_type, tag>
        
            // 利用优先级对tag进行排序
            sort(automedia_tag_priority_vec.begin(), automedia_tag_priority_vec.end(), tag_priority_compare);
        
            // 透传userid的限制
            int auto_media_userid_cnt = 0;  //联盟智能定向产品升级，统计透传userid数目，判断是否小于阈值
            uint32_t bes_target_tag_to_userid_num_limit = 0;
            if (PD()->global_params_conf->has_bes_target_tag_to_userid_num_limit()) {
                bes_target_tag_to_userid_num_limit =
                    PD()->global_params_conf->bes_target_tag_to_userid_num_limit();  //透传userid数目上限
            }

            // 遍历tag，每个tag后续挂载的广告按字典读取的顺序进行透传，注意需要去重
            std::vector<std::pair<uint32_t, uint32_t>>::iterator it = automedia_tag_priority_vec.begin();
            for (; it != automedia_tag_priority_vec.end(); ++it) {

                if (auto_media_userid_cnt >= bes_target_tag_to_userid_num_limit) {
                    // 目前的userid数目已达到上限，不继续添加userid
                    break;
                }

                uint32_t tmp_bes_target_tag = it->first;
                const feed::feedas::new_dict::z::AutoMediaMiningtypeUseridDict::V* dict_result_ptr = NULL;
                if ((dict_result_ptr = AutoMediaMiningtypeUseridDict::seek(tmp_bes_target_tag)) != NULL) {
                    CDEBUG_LOG("auto_media_update_feedas_v4, automedia_miningtype_userid_dict (FeedproxyProcessModule) "
                            "found bes_target_tag[%u]", tmp_bes_target_tag);

                    // 字典对应的mining_type
                    uint32_t tmp_mining_type = dict_result_ptr->tag_mining_type();

                    // 根据tag查询词典，获取userid_list
                    uint32_t user_id_size = dict_result_ptr->user_id_size();
                    for (int idx = 0; idx < user_id_size; ++idx) {

                        if (auto_media_userid_cnt >= bes_target_tag_to_userid_num_limit) {
                            // 目前的userid数目已达到上限，不继续添加userid
                            break;
                        }

                        uint64_t tmp_user_id = dict_result_ptr->user_id(idx);  //获取userid
                        // 同一个userid，只传送一次(优先级最高的)
                        if (bes_target_tag_userid_set.find(tmp_user_id) != bes_target_tag_userid_set.end()) {
                            CDEBUG_LOG("auto_media_update_feedas_v4, "
                                    "userid[%llu] already in bes_target_tag_userid_set", tmp_user_id);
                            continue;
                        } else {
                            bes_target_tag_userid_set.insert(tmp_user_id);
                            CDEBUG_LOG("auto_media_update_feedas_v4, "
                                    "userid[%llu] add in bes_target_tag_userid_set", tmp_user_id);
                        }

                        // 记录userid->tag的映射关系, 之前已经确定userid的唯一性
                        automedia_userid_map_tag[tmp_user_id] = tmp_bes_target_tag;
                        CDEBUG_LOG("auto_media_update_feedas_v4, "
                                "automedia_userid_map_tag[%llu] = [%u]", tmp_user_id, tmp_bes_target_tag);

                        // 透传 <userid, mining_type, bes_tag_target>
                        auto_media_userid_cnt++;
                        AutomediaUseridMiningtype* automedia_userid_miningtype =
                            as_general_trans_info->add_automedia_userid_miningtype();
                        if (automedia_userid_miningtype != NULL) {
                            automedia_userid_miningtype->set_userid(tmp_user_id);
                            automedia_userid_miningtype->set_tag_mining_type(tmp_mining_type);
                            automedia_userid_miningtype->set_bes_target_tag(tmp_bes_target_tag);
                        
                            CDEBUG_LOG("in (FeedproxyProcessModule) parse as_general_trans_info "
                                    "automedia_userid_miningtype idx[%u] "
                                    "set userid[%lu] mining_type[%u] bes_target_tag[%u]",
                                    auto_media_userid_cnt,
                                    tmp_user_id, tmp_mining_type, tmp_bes_target_tag);
                        }
                    }
                }
            }

        }
    }

    if (FLAGS_get_union_id && g_switches_on(get_union_id)) {
        if (td.union_id.size() != 0) {
            common_info->set_union_id(td.union_id.c_str());
            CDEBUG_LOG("set union_id[%s] to feedproxy", td.union_id.c_str());
        }
    }

    if (g_switches_on(proxy_device_id2) && td.aspreq_data.device_id2[0] != '\0') {
        common_info->set_device_id2(td.aspreq_data.device_id2);
        CDEBUG_LOG("set common_info->device_id2[%s] to proxy", td.aspreq_data.device_id2);
    }

    {
        // 百青藤流量下发RTA预取结果rta_request
        RtaserverProcessQueryCtx* rtaserver_ctx = dynamic_cast<RtaserverProcessQueryCtx*>
            (GET_MODULE_CONTEXT(q_ctx, RtaserverProcessModule));
        if (rtaserver_ctx == NULL) {
            CFATAL_LOG("rtaserver_ctx is null");
            return;
        }

        if (g_switches_on(enable_rtaserver) && rtaserver_ctx->is_rtaserver_valid()) {
            feed::rtaserver::RtaServerResponse* rtaserver_res = common_info->mutable_rtaserver_res();
            rtaserver_res->CopyFrom(*(rtaserver_ctx->get_rtaserver_res()));
            CDEBUG_LOG("copy rtaserver_res from rtaserver_ctx for feedproxy");
        }
        if (g_switches_on(enable_rtaserver)) {
            common_info->set_is_rta_feed_prefetch(true);
        } else {
            common_info->set_is_rta_feed_prefetch(false);
        }
        if (g_switches_on(enable_rtaserver) && rtaserver_ctx->is_rtaserver_valid()) {
            feed::rtaserver::CommonInfo* rtaserver_req_common = common_info->mutable_rtaserver_req_commoninfo();
            if (rtaserver_ctx->get_rtaserver_req() != NULL) {
                rtaserver_req_common->CopyFrom(rtaserver_ctx->get_rtaserver_req()->common_info());
                CDEBUG_LOG("copy rtaserver_req common_info from rtaserver_ctx for rtabs");
            }
        }
    }

    common_info->set_baidulite(td.aspreq_data.baidulite);
    CDEBUG_LOG("common_info set baidulite[%u]", common_info->baidulite());
    common_info->set_osbranch(td.aspreq_data.osbranch);
    common_info->set_submatrix(td.aspreq_data.submatrix);
    CDEBUG_LOG("common_info set osbranch[%s] submatrix[%s]",
            common_info->osbranch().c_str(), common_info->submatrix().c_str());

    if (g_switches_on(cold_boot_pv_tag)) {
        if (td._cold_boot_info.cold_boot_tag() == COLD_BOOT_PV) {
            uint32_t adplus_only = (~feed::feedproxy::IGNORE_MODULE_FEEDADPLUS);
            common_info->set_ignore_module(adplus_only);
            CDEBUG_LOG("cold boot proxy ignore module is [%u]", common_info->ignore_module());
        }
    }

    if (g_switches_on(proxy_assistq_model) && td.is_need_proxy_assistq) {
        std::map<AssistQUnionModelInfo, float> assistq_map;
        for (auto const& model_q : td.xbox_qvalue_by_cuid) {
            assistq_map.emplace(model_q);
        }
        for (auto const& model_q : td.xbox_qvalue_by_modelid) {
            assistq_map.emplace(model_q);
        }
        for (auto const& model_q : assistq_map) {
            AssistQUnionModel* model = common_info->add_assist_union_model_list();
            model->set_assistq_type(model_q.first.assistq_type);
            model->set_model_id(model_q.first.model_id);
            model->set_q_value(model_q.second);
            CDEBUG_LOG("add assistq info [%s]", model->ShortDebugString().c_str());
        }
    }

    std::string xpd_querycate_srcids = PD()->global_params_conf->xpd_querycate_srcids();
    if (is_src_in_config(xpd_querycate_srcids, src_id)) {
        std::string xpd_querycate_str = td.aspreq_data.xpd_querycate;
        as_general_trans_info->set_sp_wd_title(xpd_querycate_str);
        CDEBUG_LOG("as_general_trans_info set_sp_wd_title[%s]", as_general_trans_info->sp_wd_title().c_str());
    } else {
        CDEBUG_LOG("srcid not in xpd_querycate_srcids");
    }

    if (g_switches_on(parse_hc_fenlei)) {
        const char *huichuan_fenlei_vn = td.aspreq_data.huichuan_vn.c_str();
        if ('\0' != huichuan_fenlei_vn[0]) {
            // 将vn字段解析成int通过page_id传到基础检索
            uint64_t huichuan_vn_int = 0;
            if (0 != convert_to_uint64(td.aspreq_data.huichuan_vn.c_str(), &huichuan_vn_int)) {
                CDEBUG_LOG("convert huichuan_vn[%s] failed, use 0 instead", td.aspreq_data.huichuan_vn.c_str());
            }
            as_general_trans_info->set_sp_page_id(huichuan_vn_int);
            CDEBUG_LOG("as_general_trans_info set_sp_page_id[%lu]", as_general_trans_info->sp_page_id());
        } else {
            CDEBUG_LOG("aspreq_data.huichuan_vn is empty");
        }
    }
    
    // 对指定流量，将前链query通过wd_title下传到bs
    if (g_switches_on(regard_ori_query_as_wd_title)) {
        uint32_t src_id = td.aspreq_data.src_id[0];
        std::string ori_query_as_wd_title_srcids = PD()->global_params_conf->ori_query_as_wd_title_srcids();
        if (is_src_in_config(ori_query_as_wd_title_srcids, src_id)) {
            as_general_trans_info->set_sp_wd_title(td.aspreq_data.befor_minning_original_query);
            CDEBUG_LOG("as_general_trans_info set_sp_wd_title[%s]", as_general_trans_info->sp_wd_title().c_str());
        } else {
            CDEBUG_LOG("srcid not in ori_query_as_wd_title_srcids");
        }
    }

    if (g_switches_on(enable_game_crowd)) {
        as_general_trans_info->set_game_crowd_id(td.game_crowd_id);
        CDEBUG_LOG("as_general_trans_info set_game_crowd_id[%u]", td.game_crowd_id);
    }

    if (make_upin_info_request(q_ctx, feedproxy_request, upin_ctx, kaiwu_ctx) != REMIX_GO_ON) {
        CFATAL_LOG("make_upin_info_request failed");
        return;
    }

    if (make_freq_control_info_request(q_ctx, feedproxy_request, upin_ctx, uc_ctx, kaiwu_ctx) != REMIX_GO_ON) {
        CFATAL_LOG("make_freq_control_info_request failed");
        return;
    }

    if (make_bs_request(q_ctx, feedproxy_request, upin_ctx, uc_ctx, kaiwu_ctx) != REMIX_GO_ON) {
        CFATAL_LOG("make_bs_request failed");
        return;
    }

    if (make_pamixer_request(q_ctx, feedproxy_request, upin_ctx, kaiwu_ctx) != REMIX_GO_ON) {
        CFATAL_LOG("make_pamixer_request failed");
        return;
    }

    if (FLAGS_enable_geed && g_switches_on(enable_geed)) {
        if (make_geed_request(q_ctx, feedproxy_request, upin_ctx, kaiwu_ctx) != REMIX_GO_ON) {
            CFATAL_LOG("make_geed_request failed");
            return;
        }
    }

    if (FLAGS_enable_redis && g_switches_on(enable_redis)) {
        if (g_switches_on(cache_info_split) && td.filter_q_cache_need_update) {
            if (make_filter_q_cache_info(q_ctx, feedproxy_request) != im::remix::REMIX_GO_ON) {
                CWARNING_LOG("add make_filter_q_cache_info to feedproxy_request fail");
            }
        }

        if (PD()->is_redis_inited() && td.need_redis_update) {
            if (make_cache_info(q_ctx, feedproxy_request) != im::remix::REMIX_GO_ON) {
                CWARNING_LOG("add cache info to feedproxy_request fail");
                // 若请求feedproxy添加缓存信息失败，继续，不影响正常检索流程
            }
        } else {
            CDEBUG_LOG("redis not inited or no need update redis");
        }
    }

    if (g_switches_on(send_user_intention_list_to_bs)) {
        // add user_intention_ad_list
        add_user_intention_to_bs_request(td.user_intention_ad_list,
            boost::bind(&AsGeneralTransInfo::add_user_intention_list, common_info->mutable_as_general_trans_info()), "user_intention_ad_list");
        // add  user_intention_query_list
        add_user_intention_to_bs_request(td.user_intention_query_list,
            boost::bind(&AsGeneralTransInfo::add_user_intention_list, common_info->mutable_as_general_trans_info()), "user_intention_query_list");
        if (g_switches_on(app_entity)) {
            // add  user_intention_app_list
            add_user_intention_to_bs_request(td.user_intention_app_list,
                boost::bind(&AsGeneralTransInfo::add_user_intention_list, common_info->mutable_as_general_trans_info()), "user_intention_app_list");
        }
        // add  user_intention_merged_list
        add_user_intention_to_bs_request(td.user_intention_merged_list,
            boost::bind(&AsGeneralTransInfo::add_user_intention_list, common_info->mutable_as_general_trans_info()), "user_intention_merged_list");
    }

    const SrcInfoDesc* src_info = PD()->get_src_info_conf(td.aspreq_data.src_id[0]);
    if (src_info == NULL) {
	// 不退出
        CWARNING_LOG("src_info is null");
    }

    // send realtime_ad_list to feedproxy
    if (td._realtime_ad_list.size() > 0) {
        CDEBUG_LOG("send realtime_ad_list to feedproxy, size=[%u]", td._realtime_ad_list.size());
        
        uint32_t intentservice_realtime_ad_max_num = PD()->global_params_conf->intentservice_realtime_ad_max_num();
        uint32_t realtime_num = 0;
        for (uint32_t i = 0; i < td._realtime_ad_list.size() && i < intentservice_realtime_ad_max_num; ++i) {
            auto ad_info = as_general_trans_info->add_realtime_ad_list();
            if (ad_info == NULL) {
                CFATAL_LOG("add_realtime_ad_list failed, ad_info is NULL!");
                return;
            }
            const auto& realtime_ad = td._realtime_ad_list[i];
            ad_info->set_cmatch(realtime_ad.cmatch);
            ad_info->set_unitid(realtime_ad.unitid);
            ad_info->set_ideaid(realtime_ad.ideaid);
            ad_info->set_is_click(realtime_ad.is_click);
            ad_info->set_is_eplay(realtime_ad.is_eplay);
            ad_info->set_play_time(realtime_ad.play_time);
            ad_info->set_video_time(realtime_ad.video_time);
            CDEBUG_LOG("add realtime_ad to feedproxy_request, "
                    "cmatch[%u] unitid[%lu] ideaid[%lu] is_click[%d] "
                    "is_eplay[%d] play_time[%u] video_time[%u]", 
                    ad_info->cmatch(),
                    ad_info->unitid(),
                    ad_info->ideaid(),
                    ad_info->is_click(),
                    ad_info->is_eplay(),
                    ad_info->play_time(),
                    ad_info->video_time());
            realtime_num++;
            
            ad_info->set_is_like(realtime_ad.is_like);
            ad_info->set_is_share(realtime_ad.is_share);
            CDEBUG_LOG("add realtime_ad to feedproxy_request, "
                    "is_like[%d] is_share[%d]", 
                    ad_info->is_like(),
                    ad_info->is_share());
                
            if (g_switches_on(enable_realtime_ad_like_as_click) && realtime_ad.is_like) {
                ad_info->set_is_click(realtime_ad.is_like);
                CDEBUG_LOG("add realtime_ad to feedproxy_request, make is_like as is_click");
            }

        } 
        CDEBUG_LOG("add realtime_ad_proxy_len monitor: [%u]", realtime_num);
        ubmonitor::monitor_record_general_value(q_ctx, realtime_num * 1.0, "realtime_ad_proxy_len", "realtime_ad");
    }

    //CDEBUG_LOG("feedproxy_request[%s]", feedproxy_request->DebugString().c_str());
}

void FeedProxyProcessModule::add_getui_iad_ex(QueryContext* q_ctx) {
    if (q_ctx == nullptr) {
        CFATAL_LOG("q_ctx is nullptr");
        return;
    }
    ThreadData& td = TD(q_ctx);
    IntentServiceProcessQueryCtx* intent_ctx = 
        dynamic_cast<IntentServiceProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (intent_ctx == nullptr) {
        CFATAL_LOG("intent ctx is nullptr");
        return;
    } 

    uint32_t src_id = td.aspreq_data.src_id[0];
    if (!PD()->global_params_conf->has_bes_use_getui_add_iad_srcids()) {
        return;
    }
    CDEBUG_LOG("getui_add_ex");

    std::string bes_use_getui_add_iad_srcids = PD()->global_params_conf->bes_use_getui_add_iad_srcids();
    if (!is_src_in_config(bes_use_getui_add_iad_srcids, src_id)) {
        CDEBUG_LOG("src_id[%u] not in bes_user_getui_add_iad_srcids[%s]", src_id, bes_use_getui_add_iad_srcids.c_str());
        return;
    }

    uint32_t os_id = td.aspreq_data.os_id;
    char* sdk_v = td.aspreq_data.chargelog[0].sdk_v;
    bool is_sdk_access_type_api = (os_id == MOB_OS_ID_ANDROID && strncmp(sdk_v, SDK_ACCESS_TYPE_API, strlen(sdk_v)) == 0);
    std::string api_getui_applist_strategy_srcids = PD()->global_params_conf->api_getui_applist_strategy_srcids();
    bool is_api_strategy = is_sdk_access_type_api && is_src_in_config(api_getui_applist_strategy_srcids, src_id);
    CDEBUG_LOG("os_id[%u], sdk_v[%s], src_id[%u], is_api_strategy[%d]", os_id, sdk_v, src_id, is_api_strategy);

    // 获取app sid等数据, 并判断是否需要做gt补余
    aspreq_data_t& aspreq_data = td.aspreq_data;

    const char*  app_sid = aspreq_data.chargelog[0].app_sid;
    bool is_access_type_api = 0 == strncmp(sdk_v, SDK_ACCESS_TYPE_API, strlen(sdk_v));
    bool use_gt_complement = !is_string_in_config(
                                    PD()->global_params_conf->gt_not_complement_app_sids(), app_sid);

    // API流量，如果不需要gt对嗅探补余，直接返回
    if (is_access_type_api
            && g_switches_on(enable_gt_complement_by_appsid)) {
        if (!use_gt_complement) {
            CDEBUG_LOG("in enable_gt_complement_by_appsid，match apps in black list, give up to using gt complement!!");
            return;
        }
        CDEBUG_LOG("in enable_gt_complement_by_appsid, and use gt to complement!!");
    } else {
        // 进行实验，测试仅使用媒体回传applist的效果
        if (g_switches_on(api_not_add_getui_applist) && is_api_strategy) {
            CDEBUG_LOG("api not add getui applist");
            return;
        }
    }

    std::vector<uint64_t>& iad_ex_list = td.aspreq_data.iad_ex_list;
    if (g_switches_on(use_iad_id_to_fix_iad_ex) && iad_ex_list.size() == 0) {
        iad_ex_list.emplace_back(td.aspreq_data.iad_id);
        CDEBUG_LOG("iad_ex_list add iad_id, iad_ex[%lu]", iad_ex_list[0]);
    }

    if (iad_ex_list.size() == 0 && !g_switches_on(fix_iad_ex_list_size)) {
        return;
    }

    yacl::YaclConfPtr<IadApplistConf>& iad_applist_conf = PD()->iad_applist_conf;
    std::map<uint64_t, uint32_t> appid_bit_map;
    for (int i = 0; i < iad_applist_conf->iad_app_conf_size(); ++i) {
        const IadAppConf& iad_app_conf = iad_applist_conf->iad_app_conf(i);
        uint32_t appbit = iad_app_conf.appbit(); 
        if (os_id == MOB_OS_ID_ANDROID && iad_app_conf.has_android_app_id()) {
            appid_bit_map.emplace(std::pair<uint64_t, uint32_t>(iad_app_conf.android_app_id(), appbit));
        } else if (os_id == MOB_OS_ID_IPHONE && iad_app_conf.has_ios_app_id()) {
            appid_bit_map.emplace(std::pair<uint64_t, uint32_t>(iad_app_conf.ios_app_id(), appbit));
        }
    }

    if (g_switches_on(enable_resize_iadex_len)) {
        //iad_ex扩容，resize到(iad_app_conf_size()/63 +1)
        uint32_t MAX_IAD_EX_NUM = (iad_applist_conf->iad_app_conf_size() >> REALTIME_APP_IAD_ID_POS_SHIFT) +1;
        CDEBUG_LOG("proxy  iadex MAX_IAD_EX_NUM:[%lu]", MAX_IAD_EX_NUM);
        if ((iad_ex_list.size() > 0 || g_switches_on(fix_iad_ex_list_size)) && iad_ex_list.size() < MAX_IAD_EX_NUM) {
            CDEBUG_LOG("proxy before resize, size[%lu]", iad_ex_list.size());
            iad_ex_list.resize(MAX_IAD_EX_NUM);
            CDEBUG_LOG("proxy  resize size:[%lu]", iad_ex_list.size());
        }
    }

    // 仅使用合作数据的applist，将原iad_ex_list值重置为0
    if (g_switches_on(api_just_use_getui_applist) && is_api_strategy) {
        std::fill(iad_ex_list.begin(), iad_ex_list.end(), 0ul);
        CDEBUG_LOG("api just use getui applist");
    }

    std::vector<uint64_t> new_iad_ex_list(iad_ex_list.size());
    bool api_getui_applist_first_tag = true;
    
    //合作数据补充iadex的iadid 
    for (size_t i = 0; i < intent_ctx->_getui_applist.size(); ++i) {
        uint64_t appid = intent_ctx->_getui_applist[i];
        const auto& iter = appid_bit_map.find(appid);
        if (iter == appid_bit_map.end()) {
            continue;
        }

        uint32_t appbit = iter->second;
        uint32_t iad_ex_idx = appbit >> REALTIME_APP_IAD_ID_POS_SHIFT;
        if (iad_ex_idx >= iad_ex_list.size()) {
            continue;
        }

        // api流量只有媒体回传与合作数据均显示已安装，才认为已安装
        if (g_switches_on(api_intersect_getui_applist) && is_api_strategy) {
            uint32_t bit_idx = appbit & REALTIME_APP_IAD_ID_POS_MASK;
            new_iad_ex_list[iad_ex_idx] |= iad_ex_list[iad_ex_idx] & (1ul << bit_idx);
            continue;
        }

        // api流量融合数据优先
        if (g_switches_on(api_getui_applist_first) && is_api_strategy) {
            if (api_getui_applist_first_tag) {
                std::fill(iad_ex_list.begin(), iad_ex_list.end(), 0ul);
                api_getui_applist_first_tag = false;
            }
            CDEBUG_LOG("proxy api getui applist first, before iad_ex_list[%u]:[%lu]", iad_ex_idx, iad_ex_list[iad_ex_idx]);
            uint32_t bit_idx = appbit & REALTIME_APP_IAD_ID_POS_MASK;
            iad_ex_list[iad_ex_idx] |= 1ul << bit_idx;
            CDEBUG_LOG("bit_idx[%u] appid[%lu]", bit_idx, appid);
            CDEBUG_LOG("proxy api getui applist first, after iad_ex_list[%u]:[%lu]", iad_ex_idx, iad_ex_list[iad_ex_idx]);
            continue;
        }

        if (g_switches_on(enable_ios_getui_complement) && os_id == MOB_OS_ID_IPHONE) {
            CDEBUG_LOG("collect ios active unknown apps");
            // 全量ios数据补嗅探开关打开且当前嗅探位无效
            if (g_switches_on(enable_ios_invalid_getui_complement) && (iad_ex_list[iad_ex_idx] & 1) == 0) {
                uint32_t bit_idx = appbit & REALTIME_APP_IAD_ID_POS_MASK;
                iad_ex_list[iad_ex_idx] |= 1ul << bit_idx;
                CDEBUG_LOG("after merge invalid iad_ex and getui apps in ios iad_id[%lu]", iad_ex_list[iad_ex_idx]);
            } else {
                // ios用户的采集时间在最近5天内的appid集合
                std::set<uint64_t> latest_5days_unknown_getui_appids_set;
                for (size_t i = 0; i < intent_ctx->_getui_applist_info.size(); ++i) {
                    getui_app_info_t& getui_app_info = intent_ctx->_getui_applist_info[i];
                    uint64_t app_id = getui_app_info.app_id;
                    if (getui_app_info._getui_unknown_days.size() == 5
                            && getui_app_info._getui_unknown_days[4] <= 5) {
                        latest_5days_unknown_getui_appids_set.insert(app_id);
                    }
                }
                CDEBUG_LOG("ios 5 days unknown apps size: [%u]", latest_5days_unknown_getui_appids_set.size());
                if (latest_5days_unknown_getui_appids_set.find(appid) != latest_5days_unknown_getui_appids_set.end()) {
                    // ios流量，只用采集时间在最近5天的app与嗅探取并
                    CDEBUG_LOG("before merge iad_ex and getui unknown apps in ios iad_id[%lu]", iad_ex_list[iad_ex_idx]);

                    uint32_t bit_idx = appbit & REALTIME_APP_IAD_ID_POS_MASK;
                    iad_ex_list[iad_ex_idx] |= 1ul << bit_idx;

                    CDEBUG_LOG("after merge iad_ex and getui unknown apps in ios iad_id[%lu]", iad_ex_list[iad_ex_idx]);
                }
            }
        } else {
            bool is_iad_id_valid = (iad_ex_list[iad_ex_idx] & 1) == 0;
            // 用android最近n天app集合开发打开 且 (嗅探为空或者api流量)
            if (g_switches_on(enable_android_invalid_getui_complement) && 
                (is_iad_id_valid || (g_switches_on(enable_sdk_access_type_api) && is_sdk_access_type_api))) {
                CDEBUG_LOG("gap days: [%u]", PD()->global_params_conf->android_app_action_gap_days());
                // android用户的采集时间在最近n天内的appid集合
                std::set<uint64_t> android_latest_days_unknown_getui_appids_set;
                for (size_t i = 0; i < intent_ctx->_getui_applist_info.size(); ++i) {
                    getui_app_info_t& getui_app_info = intent_ctx->_getui_applist_info[i];
                    uint64_t app_id = getui_app_info.app_id;
                    if (getui_app_info._getui_unknown_days.size() == 5
                            && getui_app_info._getui_unknown_days[4] <= PD()->global_params_conf->android_app_action_gap_days()) {
                        android_latest_days_unknown_getui_appids_set.insert(app_id);
                    }
                }
                CDEBUG_LOG("android n days unknown apps size: [%u]", android_latest_days_unknown_getui_appids_set.size());
                if (android_latest_days_unknown_getui_appids_set.find(appid) != android_latest_days_unknown_getui_appids_set.end()) {
                    // android流量，只用采集时间在最近n天的app与嗅探取并
                    CDEBUG_LOG("before merge iad_ex and getui unknown apps in android iad_id[%lu]", iad_ex_list[iad_ex_idx]);

                    uint32_t bit_idx = appbit & REALTIME_APP_IAD_ID_POS_MASK;
                    iad_ex_list[iad_ex_idx] |= 1ul << bit_idx;

                    CDEBUG_LOG("after merge iad_ex and getui unknown apps in android iad_id[%lu]", iad_ex_list[iad_ex_idx]);
                }
            } else {
                if (is_iad_id_valid) {
                    uint32_t bit_idx = appbit & REALTIME_APP_IAD_ID_POS_MASK;
                    iad_ex_list[iad_ex_idx] |= 1ul << bit_idx;
                } else if (g_switches_on(enable_sdk_access_type_api) && is_sdk_access_type_api) {
                    // 安卓api接入流量和嗅探iadid取并
                    CDEBUG_LOG("proxy api iadex merge getui  and xiutan befor iad_id[%lu]", iad_ex_list[iad_ex_idx]);
                    CDEBUG_LOG("bes api os_id[%lu] sdk_v[%s]",  os_id, sdk_v);
                    uint32_t bit_idx = appbit & REALTIME_APP_IAD_ID_POS_MASK;
                    iad_ex_list[iad_ex_idx] |= 1ul << bit_idx;
                    CDEBUG_LOG("proxy api iadex merge getui  and xiutan after iad_id[%lu]", iad_ex_list[iad_ex_idx]);
                }
            }
        }
    }

    if (g_switches_on(api_intersect_getui_applist) && is_api_strategy) {
        iad_ex_list.swap(new_iad_ex_list);
        CDEBUG_LOG("api intersect getui applist");
    }

    // 第0位为是否有效标志位
    for(size_t i = 0; i < iad_ex_list.size(); ++i) {
        if (iad_ex_list[i] != 0) {
            iad_ex_list[i] |= 1ul;
            CDEBUG_LOG("add getui iadex after:td.aspreq_data.iad_ex_list[%lu]:[%lu]", i, iad_ex_list[i]);
        }
    }

    if (g_switches_on(api_getui_applist_first) && is_api_strategy && iad_ex_list.size() > 0) {
        td.aspreq_data.iad_id = iad_ex_list[0];
        CDEBUG_LOG("proxy api getui applist first, modify iad_id[%lu]", td.aspreq_data.iad_id);
    }
}

void FeedProxyProcessModule::merge_jianfang_ad_userid_list(QueryContext* q_ctx,
        feed::feedproxy::CommonInfo* jianfang_common_info,
        ThreadData& td) {
    CDEBUG_LOG("adding jianfang ad userid into common_info");
    for (size_t i = 0; i < td._jianfang_userid_list.size(); i++) {
        jianfang_common_info->add_adv_expo_userid_list(td._jianfang_userid_list[i]);
        CDEBUG_LOG("adding ad userid [%lu]", td._jianfang_userid_list[i]);
    }
}

remix_ret_t FeedProxyProcessModule::make_upin_info_request(QueryContext* q_ctx,
        feed::feedproxy::FeedProxyRequest* feedproxy_request,
        UpinProcessQueryCtx* upin_ctx,
        KaiwuProcessQueryCtx* kaiwu_ctx)
{
    if (!q_ctx || !feedproxy_request || !upin_ctx || !kaiwu_ctx) {
       return REMIX_ERROR;
    }

    feed::feedproxy::UpinInfo *upin_info = feedproxy_request->mutable_upin_info();
    if (!upin_info) {
        CFATAL_LOG("mutable_upin_info failed");
        return REMIX_ERROR;
    }

    ThreadData& td = TD(q_ctx);
    const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();

    if (g_switches_on(add_litesearch_redis_module) && TD(q_ctx)._ls_cache_info.cache_type != 0) {
        std::vector<HighQualityAdvItem>& advs_from_redis = TD(q_ctx)._ls_cache_info._advs_from_redis;
        for (std::vector<HighQualityAdvItem>::iterator it = advs_from_redis.begin();
            it != advs_from_redis.end(); ++it) {
            feed::HighQualityAdvItem* high_quality_adv_item = upin_info->add_high_quality_adv_item_list_new();
            high_quality_adv_item->set_ideaid((*it).ideaid);
            high_quality_adv_item->set_matchtype((*it).matchtype);
            high_quality_adv_item->set_winfoid((*it).winfoid);
            high_quality_adv_item->set_bucket((*it).bucket);
            if (g_switches_on(cache_adv_add_fields)) {
                high_quality_adv_item->set_unitid((*it).unitid);
                high_quality_adv_item->set_planid((*it).planid);
                CDEBUG_LOG("add HighQualityAdvItem ideaid[%lu] with unitid[%lu] planid[%lu]",
                        (*it).ideaid, (*it).unitid, (*it).planid);
            }
            if (FLAGS_enable_cache_multi_product && g_switches_on(enable_cache_multi_product)) {
                high_quality_adv_item->set_ad_type((*it).ad_type);
                if (((FLAGS_enable_cache_pa && g_switches_on(enable_cache_pa)) || 
                        (FLAGS_enable_cache_pa_common && g_switches_on(enable_cache_pa_common))) &&
                        ((*it).ad_type == AD_TYPE_PA)) {
                    high_quality_adv_item->set_product_set_id((*it).product_set_id);
                    for (int i = 0; i < (*it).product_list.size(); ++ i) {
                        feed::ProductInfo* product_item = high_quality_adv_item->add_product_list();
                        product_item->set_product_id((*it).product_list[i].product_id);
                        product_item->set_trigger_channel((*it).product_list[i].trigger_channel);
                        product_item->set_pdsq((*it).product_list[i].pdsq);
                    }
                    for (int i = 0; i < (*it).store_list.size(); ++ i) {
                        feed::StoreInfo* product_item = high_quality_adv_item->add_store_list();
                        product_item->set_store_id((*it).store_list[i].store_id);
                        product_item->set_page_id((*it).store_list[i].page_id);
                    }
                }
            }
            if (g_switches_on(bes_cache_add_mining_type)) {
                high_quality_adv_item->set_mining_type((*it).mining_type);
                CDEBUG_LOG("add redis advs ideaid[%lu], matchtype[%u] winfoid[%lu] bucket[%u] mining_type[%u]",
                    (*it).ideaid, (*it).matchtype, (*it).winfoid, (*it).bucket, (*it).mining_type);
            }
            CDEBUG_LOG("add qimao redis advs ideaid[%lu], matchtype[%u] winfoid[%lu] bucket[%u]",
                (*it).ideaid, (*it).matchtype, (*it).winfoid, (*it).bucket);

            if (g_switches_on(record_mining_type_list)) {
                for (int i = 0; i < (*it).mining_type_trigger_list.size(); i++) {
                    high_quality_adv_item->add_mining_type_trigger_list((*it).mining_type_trigger_list[i]);
                }
            }
        }
        
    } else {
        CDEBUG_LOG("explore_detail_page_data_transfer");
        uint32_t explore_detail_page_truncate = PD()->global_params_conf->explore_detail_page_truncate();
        std::vector<HighQualityAdvItem> &high_quality_advs = TD(q_ctx)._high_quality_advs;
        std::sort(high_quality_advs.begin(), high_quality_advs.end(),
            std::greater<HighQualityAdvItem>());
        uint32_t truncate_num = 0;
        CDEBUG_LOG("explore_detail_page_data high_quality_advs'size[%u]", high_quality_advs.size());
        for (std::vector<HighQualityAdvItem>::iterator it = high_quality_advs.begin();
            it != high_quality_advs.end(); ++it) {
            truncate_num ++;
            if (truncate_num > explore_detail_page_truncate) {
                 break;
            }
            feed::HighQualityAdvItem* high_quality_adv_item = upin_info->add_high_quality_adv_item_list_new();
            high_quality_adv_item->set_ideaid((*it).ideaid);
            high_quality_adv_item->set_matchtype((*it).matchtype);
            high_quality_adv_item->set_winfoid((*it).winfoid);
            high_quality_adv_item->set_bucket((*it).bucket);
            if (g_switches_on(cache_adv_add_fields)) {
                high_quality_adv_item->set_unitid((*it).unitid);
                high_quality_adv_item->set_planid((*it).planid);
                CDEBUG_LOG("add HighQualityAdvItem ideaid[%lu] with unitid[%lu] planid[%lu]",
                        (*it).ideaid, (*it).unitid, (*it).planid);
            }
            CDEBUG_LOG("high_quality_adv_item ideaid[%lu], matchtype[%u] winfoid[%lu] bucket[%u]",
                (*it).ideaid, (*it).matchtype, (*it).winfoid, (*it).bucket);

            if (g_switches_on(record_mining_type_list)) {
                for (int i = 0; i < (*it).mining_type_trigger_list.size(); i++) {
                    high_quality_adv_item->add_mining_type_trigger_list((*it).mining_type_trigger_list[i]);
                }
            }
        }

    }
    if (g_switches_on(rta_session_cache_to_proxy)) {
        std::vector<HighQualityAdvItem> &rta_advs_from_redis = td._ls_cache_info._rta_advs_from_redis;
        for (auto &item : rta_advs_from_redis) {
            feed::HighQualityAdvItem* high_quality_adv_item = upin_info->add_high_quality_adv_item_list_new();
            high_quality_adv_item->set_ideaid(item.ideaid);
            high_quality_adv_item->set_matchtype(item.matchtype);
            high_quality_adv_item->set_winfoid(item.winfoid);
            high_quality_adv_item->set_bucket(item.bucket);
            high_quality_adv_item->set_mining_type(item.mining_type);
            high_quality_adv_item->set_ad_type(item.ad_type);
            if (g_switches_on(cache_adv_add_fields)) {
                high_quality_adv_item->set_unitid(item.unitid);
                high_quality_adv_item->set_planid(item.planid);
                CDEBUG_LOG("add HighQualityAdvItem ideaid[%lu] with unitid[%lu] planid[%lu]",
                        item.ideaid, item.unitid, item.planid);
            }
            CDEBUG_LOG("rta high_quality_adv_item_new ideaid[%lu], matchtype[%u] winfoid[%lu] bucket[%u]",
                item.ideaid, item.matchtype, item.winfoid, item.bucket);

            if (g_switches_on(record_mining_type_list)) {
                for (int i = 0; i < item.mining_type_trigger_list.size(); i++) {
                    high_quality_adv_item->add_mining_type_trigger_list(item.mining_type_trigger_list[i]);
                }
            }
        }
    }

    // xbox_ideaid_dedup
    for (std::set<uint64_t>::iterator it = td.xbox_ideaid_dedup_set.begin();
           it != td.xbox_ideaid_dedup_set.end(); it++) {
        upin_info->add_xbox_ideaid_dedup(*it);
    }

    // dt_applist
    const std::vector<dt_app_info_t>& dt_applist = wise_dt_attr_info.dt_applist;
    for (int i = 0; i < dt_applist.size(); i++) {
        feed::feedproxy::UpinInfo::DtAppInfo *app_info =
            upin_info->add_dt_applist();
        if (app_info) {
            app_info->set_app_name(dt_applist[i].app_name);
            app_info->set_recent_use_frequency(dt_applist[i].recent_use_frequency);
            app_info->set_last_in(dt_applist[i].last_in);
            app_info->set_last_use(dt_applist[i].last_use);
            for (int j = 0; j < dt_applist[i].package_name.size(); j++) {
                app_info->add_package_name(dt_applist[i].package_name[j]);
            }
        }
    }

    // history_ideaid_table
    std::map<uint64_t, uint32_t>::iterator idea_it = td._history_ideaid_table.begin();
    for (; idea_it != td._history_ideaid_table.end(); idea_it++) {
        feed::feedproxy::UpinInfo::HistoryIdeaIdPair *pair =
            upin_info->add_history_ideaid_table();
        if (pair) {
            pair->set_key_id(idea_it->first);
            pair->set_num(idea_it->second);
        }
    }

    // first_history_search_query
    std::vector<std::string> *seven_days_query_list =
        upin_ctx->get_history_search_query_mod();
    if (seven_days_query_list && seven_days_query_list->size() > 0) {
        upin_info->set_first_history_search_query((*seven_days_query_list)[0]);
        // history_search_query
        for (int i = 0; i < seven_days_query_list->size(); i++) {
            upin_info->add_history_search_query((*seven_days_query_list)[i]);
            CDEBUG_LOG("feedproxy_request_upin_info_history_search_query[%s], index[%u]", (*seven_days_query_list)[i].c_str(), i);
        }
    }

    return REMIX_GO_ON;
}

char BES_USER_CLICK_CONTROL[] = "bes_user_click_control";
char CLICK_CONTROL_COMPANY_USER[] = "click_control_company_user";
remix_ret_t FeedProxyProcessModule::make_freq_control_info_request(
        QueryContext* q_ctx,
        feed::feedproxy::FeedProxyRequest* feedproxy_request,
        UpinProcessQueryCtx* upin_ctx,
        UserCenterProcessQueryCtx* uc_ctx,
        KaiwuProcessQueryCtx* kaiwu_ctx)
{
    if (!q_ctx || !feedproxy_request || !upin_ctx || !uc_ctx || !kaiwu_ctx) {
       return REMIX_ERROR;
    }

    ThreadData& td = TD(q_ctx);

    ReqProcessQueryCtx* req_q_ctx = dynamic_cast<ReqProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));

    aspreq_data_t* asp_req = &(td.aspreq_data);
    if (!asp_req) {
        return REMIX_ERROR;
    }
    uint32_t src_id = asp_req->src_id[0];
    const SrcConf* src_freq_conf = PD()->get_freq_control_src_conf(src_id);

    if (req_q_ctx == NULL) {
        CFATAL_LOG("req process ctx is null");
        return REMIX_ERROR;
    }
    feed::FreqControlInfo *control_info = feedproxy_request->mutable_freq_control_info();
    if (!control_info) {
        CFATAL_LOG("mutable_control_info failed");
        return REMIX_ERROR;
    }

    if (TD(q_ctx).is_uc_freq_succ) {
        // upin_winfo_dedup
        std::set<uint64_t>& upin_winfo_dedup_set = uc_ctx->get_upin_winfo_dedup_set();
        for (std::set<uint64_t>::iterator winfo_it = upin_winfo_dedup_set.begin();
                winfo_it != upin_winfo_dedup_set.end(); winfo_it++) {
            control_info->add_upin_winfo_dedup(*winfo_it);
        }
    }
    // upin_user_dedup
    std::set<uint32_t>& upin_user_dedup_set = TD(q_ctx).is_uc_freq_succ ?
        uc_ctx->get_upin_user_dedup_set() :
        upin_ctx->get_upin_user_dedup_set();
    for (std::set<uint32_t>::iterator user_it = upin_user_dedup_set.begin();
            user_it != upin_user_dedup_set.end(); user_it++) {
        control_info->add_upin_user_dedup(*user_it);
        if (g_switches_on(vc_adv_user_click_control) && asp_req->is_feed_vc) {
            td.vc_upin_user_dedup_set.insert(*user_it);
        }
    }
    if (g_switches_on(bes_adv_user_click_control)) {
        std::string sea_dev;
        if (asp_req->device_id[0] != '\0') {
            sea_dev = asp_req->device_id;
        } else {
            sea_dev = "0";
        }
        const feed::feedas::new_dict::z::BesUserClickControl::V* bes_user_click_crontrl_ptr = NULL;
        const feed::feedas::new_dict::z::ClickControlCompanyUser::V* click_control_company_user_ptr = NULL;
        if ((bes_user_click_crontrl_ptr = BesUserClickControl::seek(sea_dev.c_str())) != NULL){
            int com_list_size = bes_user_click_crontrl_ptr->com_list_size();
            CDEBUG_LOG("parse bes_user_click_crontrl size[%d]", com_list_size);
            for (int i = 0; i < com_list_size; i++) {
                const char* company = bes_user_click_crontrl_ptr->com_list(i).c_str();
                if ((click_control_company_user_ptr = ClickControlCompanyUser::seek(company)) != NULL){
                    int user_size = click_control_company_user_ptr->user_id_size();
                    for (int j = 0; j < user_size; j++) {
                        uint64_t user_id = click_control_company_user_ptr->user_id(j);
                        control_info->add_upin_user_dedup(user_id);
                        CDEBUG_LOG("put user_id[%llu] in upin_user_dedup", user_id);
                    }
                }
            }
        }
    }

    // 垂类UV频控
    if (g_switches_on(vc_adv_user_click_control) && asp_req->is_feed_vc) {
        std::string dev_id;
        if (asp_req->device_id[0] != '\0') {
            dev_id = asp_req->device_id;
        } else {
            dev_id = "0";
        }

        const feed::feedas::new_dict::z::VcDeviceCompanyDict::V* vc_device_company_ptr = NULL;
        const feed::feedas::new_dict::z::VcCompanyUserDict::V* vc_company_user_ptr = NULL;

        if ((vc_device_company_ptr = VcDeviceCompanyDict::seek(dev_id.c_str())) != NULL){
            size_t com_list_size = vc_device_company_ptr->com_list_size();
            CDEBUG_LOG("parse vc_device_company size[%d]", com_list_size);
            for (size_t i = 0; i < com_list_size; i++) {
                const char* company = vc_device_company_ptr->com_list(i).c_str();
                if ((vc_company_user_ptr = VcCompanyUserDict::seek(company)) != NULL){
                    size_t user_size = vc_company_user_ptr->user_id_size();
                    for (size_t j = 0; j < user_size; j++) {
                        uint64_t user_id = vc_company_user_ptr->user_id(j);
                        control_info->add_upin_user_dedup(user_id);
                        td.vc_upin_user_dedup_set.insert(user_id);
                        CDEBUG_LOG("put user_id[%llu] in upin_user_dedup", user_id);
                    }
                }
            }
        }

        CDEBUG_LOG("get vc_upin_user_dedup_set[%lu]", td.vc_upin_user_dedup_set.size());
    }

    // upin_ideaid_dedup
    std::set<uint64_t>& upin_ideaid_dedup_set = TD(q_ctx).is_uc_freq_succ ?
        uc_ctx->get_upin_ideaid_dedup_set() :
        upin_ctx->get_upin_ideaid_dedup_set();
    for (std::set<uint64_t>::iterator it = upin_ideaid_dedup_set.begin();
            it != upin_ideaid_dedup_set.end(); it++) {
        control_info->add_upin_ideaid_dedup(*it);
    }

    // upin_planid_dedup
    std::set<uint64_t>& upin_planid_dedup_set = TD(q_ctx).is_uc_freq_succ ?
        uc_ctx->get_upin_planid_dedup_set() :
        upin_ctx->get_upin_planid_dedup_set();
    for (std::set<uint64_t>::iterator it = upin_planid_dedup_set.begin();
            it != upin_planid_dedup_set.end(); it++) {
        control_info->add_upin_planid_dedup(*it);
    }
    // ocpc_plus_upin_winfo_dedup
    if (g_switches_on(ocpc_plus_freq_control_winfo_dedup_proxy) && TD(q_ctx).is_uc_freq_succ) {
        std::set<uint64_t>& ocpc_plus_upin_winfo_dedup_set = uc_ctx->get_ocpc_plus_upin_winfo_dedup_set();
        for (std::set<uint64_t>::iterator winfo_it = ocpc_plus_upin_winfo_dedup_set.begin();
             winfo_it != ocpc_plus_upin_winfo_dedup_set.end(); winfo_it++) {
            control_info->add_ocpc_plus_upin_winfo_dedup(*winfo_it);
            CDEBUG_LOG("add_ocpc_plus_upin_winfo_dedup[%u]", *winfo_it);
        }
    }
    // ocpc_plus_upin_user_dedup
    if (g_switches_on(ocpc_plus_freq_control_user_dedup_proxy) && TD(q_ctx).is_uc_freq_succ){
        std::set<uint32_t>& ocpc_plus_upin_user_dedup_set = uc_ctx->get_ocpc_plus_upin_user_dedup_set();
        for (std::set<uint32_t>::iterator user_it = ocpc_plus_upin_user_dedup_set.begin();
             user_it != ocpc_plus_upin_user_dedup_set.end(); user_it++) {
            control_info->add_ocpc_plus_upin_user_dedup(*user_it);
            CDEBUG_LOG("add_ocpc_plus_upin_user_dedup[%u]", *user_it);
        }
    }
    // ocpc_plus_upin_ideaid_dedup
    if (g_switches_on(ocpc_plus_freq_control_idea_dedup_proxy) && TD(q_ctx).is_uc_freq_succ) {
        std::set<uint64_t>& ocpc_plus_upin_ideaid_dedup_set = uc_ctx->get_ocpc_plus_upin_ideaid_dedup_set();
        for (std::set<uint64_t>::iterator it = ocpc_plus_upin_ideaid_dedup_set.begin();
             it != ocpc_plus_upin_ideaid_dedup_set.end(); it++) {
            control_info->add_ocpc_plus_upin_ideaid_dedup(*it);
            CDEBUG_LOG("add_ocpc_plus_upin_ideaid_dedup[%u]", *it);
        }
    }
    // ocpc_plus_upin_planid_dedup
    if (g_switches_on(ocpc_plus_freq_control_plan_dedup_proxy) && TD(q_ctx).is_uc_freq_succ) {
        std::set<uint64_t>& ocpc_plus_upin_planid_dedup_set = uc_ctx->get_ocpc_plus_upin_planid_dedup_set();
        for (std::set<uint64_t>::iterator it = ocpc_plus_upin_planid_dedup_set.begin();
             it != ocpc_plus_upin_planid_dedup_set.end(); it++) {
            control_info->add_ocpc_plus_upin_planid_dedup(*it);
            CDEBUG_LOG("add_ocpc_plus_upin_planid_dedup[%lu]", *it);
        }
    }
    if (TD(q_ctx).is_uc_freq_succ) {
        // upin_title_sign_dedup
        std::set<uint64_t>& upin_title_sign_dedup_set = uc_ctx->get_upin_title_sign_dedup_set();
        for (std::set<uint64_t>::iterator it = upin_title_sign_dedup_set.begin();
                it != upin_title_sign_dedup_set.end(); it++) {
            control_info->add_upin_title_sign_dedup(*it);
        }
    }

    if (g_switches_on(entity_density_limit)) {
        std::vector<std::pair<uint64_t, uint64_t> >& upin_title_sign_eshow_time_vec =
            uc_ctx->get_upin_title_sign_eshow_time_vec();
        for (std::vector<pair<uint64_t, uint64_t> >::iterator
             it = upin_title_sign_eshow_time_vec.begin();
             it != upin_title_sign_eshow_time_vec.end(); ++it) {
            feed::TitleSignEshowInfo* new_item = control_info->add_title_sign_eshow_info();
            if (NULL == new_item) {
                CWARNING_LOG("add title_sign_eshow_info failed!");
                continue;
            }
            new_item->set_title_sign(it->first);
            new_item->set_eshow_time(it->second);
            CDEBUG_LOG("add eshow info new item title_sign[%lu], eshow_time[%lu]",
                       new_item->title_sign(), new_item->eshow_time());
        } 
    }
    if (g_switches_on(send_entity_click_to_proxy)) {
        std::vector<EntityEshowClickItem>& upin_entity_eshow_click_vec =
            uc_ctx->get_upin_entity_eshow_click_vec();
        for (std::vector<EntityEshowClickItem>::iterator
             it = upin_entity_eshow_click_vec.begin();
             it != upin_entity_eshow_click_vec.end(); ++it) {
            feed::EntityEshowInfo* new_item = control_info->add_entity_eshow_info();
            if (NULL == new_item) {
                CWARNING_LOG("add entity_eshow_info failed!");
                continue;
            }
            new_item->set_entity(it->entity);
            new_item->set_eshow_time(it->eshow_time);
            new_item->set_is_click(it->is_click);
            CDEBUG_LOG("add entity info new item entity[%s], eshow_time[%lu], click[%d]",
                       new_item->entity().c_str(), new_item->eshow_time(), new_item->is_click());
        }

    }

    if (g_switches_on(showninfo_freq_title_sign)) {
        std::set<uint64_t>& showninfo_title_sign_dedup_set =
            req_q_ctx->get_showninfo_title_sign_dedup_set();
        for (std::set<uint64_t>::iterator it = showninfo_title_sign_dedup_set.begin();
            it != showninfo_title_sign_dedup_set.end(); it++) {
            if (!(src_freq_conf != NULL && src_freq_conf->fix_showninfo_with_non_trueview() && 
                    showninfo_hit_non_trueview(*it, std::string("title_sign"), q_ctx))){
                control_info->add_upin_title_sign_dedup(*it);
                CDEBUG_LOG("showninfo title_sign[%lu] added to title_sign_dedup set", *it);
            }
        }
    }
    // upin_subject_dedup
    if (TD(q_ctx).is_uc_freq_succ) {
        std::set<bsl::string>& upin_subject_dedup_set =
            uc_ctx->get_upin_subject_dedup_set();
        for (std::set<bsl::string>::iterator it = upin_subject_dedup_set.begin();
                it != upin_subject_dedup_set.end(); ++it) {
            control_info->add_upin_subject_dedup(it->c_str());
        }
        if (g_switches_on(upin_csid_freq_control)) {
            std::set<uint64_t>& upin_csid_dedup_set = uc_ctx->get_upin_csid_dedup_set();
            for (std::set<uint64_t>::iterator it = upin_csid_dedup_set.begin();
                it != upin_csid_dedup_set.end(); it++) {
                control_info->add_upin_csid_dedup(*it);
                CDEBUG_LOG("upin_csid_dedup add csid[%lu]", (*it));
            }
        }
    }

    std::set<uint64_t>& showninfo_csid_dedup_set =
        req_q_ctx->get_showninfo_csid_dedup_set();
    for (std::set<uint64_t>::iterator it = showninfo_csid_dedup_set.begin();
        it != showninfo_csid_dedup_set.end(); it++) {
        control_info->add_upin_csid_dedup(*it);
        CDEBUG_LOG("feedproxy showninfo csid[%lu] added to csid_dedup set", *it);
    }

    std::set<uint64_t>& showninfo_video_sign_dedup_set =
        req_q_ctx->get_showninfo_video_sign_dedup_set();
    for (std::set<uint64_t>::iterator it = showninfo_video_sign_dedup_set.begin();
        it != showninfo_video_sign_dedup_set.end(); it++) {
        control_info->add_upin_video_sign_dedup(*it);
        CDEBUG_LOG("feedproxy showninfo video_sign[%lu] added to video_sign_dedup set", *it);
    }

    if (TD(q_ctx).is_uc_freq_succ) {
        std::set<uint64_t>& upin_video_sign_dedup_set = uc_ctx->get_upin_video_sign_dedup_set();
        for (std::set<uint64_t>::iterator it = upin_video_sign_dedup_set.begin();
            it != upin_video_sign_dedup_set.end(); it++) {
            control_info->add_upin_video_sign_dedup(*it);
            CDEBUG_LOG("upin_video_sign_dedup add video_sign[%lu]", (*it));
        }
        // upin_brand_sign_dedup
        std::set<uint64_t>& upin_brand_sign_dedup_set = uc_ctx->get_upin_brand_sign_dedup_set();
        for (std::set<uint64_t>::iterator it = upin_brand_sign_dedup_set.begin();
                it != upin_brand_sign_dedup_set.end(); it++) {
            control_info->add_upin_brand_sign_dedup(*it);
        }
    }

    if (g_switches_on(showninfo_freq_brand_sign)) {
        std::set<uint64_t>& showninfo_brand_sign_dedup_set =
            req_q_ctx->get_showninfo_brand_sign_dedup_set();
        for (std::set<uint64_t>::iterator it = showninfo_brand_sign_dedup_set.begin();
            it != showninfo_brand_sign_dedup_set.end(); it++) {

            if (!(src_freq_conf != NULL && src_freq_conf->fix_showninfo_with_non_trueview() &&
                    showninfo_hit_non_trueview(*it, std::string("brand_sign"),q_ctx))){
                control_info->add_upin_brand_sign_dedup(*it);
                CDEBUG_LOG("showninfo brand_sign[%lu] added to brand_sign_dedup set", *it);
            }
        }
    }
    // upin_trade2_dedup
    std::set<uint32_t>& upin_trade2_dedup_set = TD(q_ctx).is_uc_freq_succ ?
        uc_ctx->get_upin_trade2_dedup_set() :
        upin_ctx->get_upin_trade2_dedup_set();
    for (std::set<uint32_t>::iterator it = upin_trade2_dedup_set.begin();
            it != upin_trade2_dedup_set.end(); it++) {
        control_info->add_upin_trade2_dedup(*it);
    }

    // showninfo_winfo_dedup
    std::set<uint64_t>& showninfo_winfo_dedup_set =
        req_q_ctx->get_showninfo_winfo_dedup_set();
    set<uint64_t>::iterator winfo_it;
    for (winfo_it = showninfo_winfo_dedup_set.begin();
            winfo_it != showninfo_winfo_dedup_set.end(); winfo_it++) {
        // if the adv is non-trueview, drop it from showninfo freq_dedup set
        if (!(src_freq_conf != NULL && src_freq_conf->fix_showninfo_with_non_trueview() && showninfo_hit_non_trueview(*winfo_it, std::string("winfoid"), q_ctx))) {
            control_info->add_showninfo_winfo_dedup(*winfo_it);
            CDEBUG_LOG("showninfo winfoid[%lu] added to winfo_dedup set", *winfo_it);
        }
    }

    // showninfo_user_dedup
    std::set<uint32_t>& showninfo_user_dedup_set =
        req_q_ctx->get_showninfo_user_dedup_set();
    set<uint32_t>::iterator user_it;
    for (user_it = showninfo_user_dedup_set.begin();
            user_it != showninfo_user_dedup_set.end(); user_it++) {

        if (!(src_freq_conf != NULL && src_freq_conf->fix_showninfo_with_non_trueview() && showninfo_hit_non_trueview(*user_it, std::string("userid"), q_ctx))) {
            control_info->add_showninfo_user_dedup(*user_it);
            CDEBUG_LOG("showninfo user[%u] added to user_dedup set", *user_it);
        }
    }

    // showninfo_ideaid_dedup
    std::set<uint64_t>& showninfo_ideaid_dedup_set =
        req_q_ctx->get_showninfo_ideaid_dedup_set();
    for (set<uint64_t>::iterator it = showninfo_ideaid_dedup_set.begin();
            it != showninfo_ideaid_dedup_set.end(); it++) {

        if (!(src_freq_conf != NULL && src_freq_conf->fix_showninfo_with_non_trueview() && showninfo_hit_non_trueview(*it, std::string("ideaid"), q_ctx))) {
            control_info->add_showninfo_ideaid_dedup(*it);
            CDEBUG_LOG("showninfo ideaid[%lu] added to ideaid_dedup set", *it);
        }
    }


    // showninfo_fdmcid_dedup
    std::set<std::string>& showninfo_fdmcid_dedup_set =
        req_q_ctx->get_showninfo_fdmcid_dedup_set();
    for (set<std::string>::iterator it = showninfo_fdmcid_dedup_set.begin();
            it != showninfo_fdmcid_dedup_set.end(); it++) {
        control_info->add_showninfo_fdmcid_dedup(*it);
    }

    // showninfo_trade2_dedup
    std::set<uint32_t>& showninfo_trade2_dedup_set =
        req_q_ctx->get_showninfo_trade2_dedup_set();
    for (std::set<uint32_t>::iterator it = showninfo_trade2_dedup_set.begin();
            it != showninfo_trade2_dedup_set.end(); it++) {
        control_info->add_showninfo_trade2_dedup(*it);
    }

    // iqiyi userid freq control set
    if (g_switches_on(enable_parse_blocked_ads_ids_filter)) { 
        std::set<uint64_t>& userid_freq_control_set = req_q_ctx->get_userid_freq_control_set();
        for (std::set<uint64_t>::iterator it = userid_freq_control_set.begin();
                it != userid_freq_control_set.end(); ++it) {
            control_info->add_userid_dedup(*it);
            CDEBUG_LOG("feedproxy get user=[%u] from userid_freq_control_set", *it);
        }
    }

    // iqiyi url sign freq control set
    if (g_switches_on(enable_parse_iqiyi_url_sign_filter)) { 
        std::set<uint64_t>& iqiyi_url_sign_freq_control_set = req_q_ctx->get_iqiyi_url_sign_freq_control_set();
        for (std::set<uint64_t>::iterator it = iqiyi_url_sign_freq_control_set.begin();
            it != iqiyi_url_sign_freq_control_set.end(); ++it) {
            // reuse(uint64) userid_dedup from feedbs.proto.FreqControlInfo
            control_info->add_userid_dedup(*it);
            CDEBUG_LOG("feedproxy get url_sign=[%lu] from iqiyi_url_sign_freq_control_set", *it);
        }
    }

    if (g_switches_on(video_dur_frep_control)) {
       control_info->set_video_duration_15s_cnt(uc_ctx->get_video_duration_15s_cnt());
       control_info->set_video_duration_30s_cnt(uc_ctx->get_video_duration_30s_cnt());
       CDEBUG_LOG("control_info set video_duration_15s_cnt[%u],video_duration_30s_cnt[%u]", 
               control_info->video_duration_15s_cnt(), control_info->video_duration_30s_cnt());
    }

    if (g_switches_on(program_freq_control)) {
        //7 kinds of sets(brand_sign, subject, user, winfo, planid, ideaid, trade2)
        //will be transport to feedproxy and feedbs for frequent control
        //the time intervals are different from that of other sets
        //with independent configs in freq_control.conf
        //showninfo will also be added into the sets respectively if any
        CDEBUG_LOG("program trans freq sets to bs");
        //brand sign freq control for program ideas, add showninfo
        std::set<uint64_t>& prog_brand_sign_dedup_set = uc_ctx->get_prog_brand_sign_dedup_set();
        for (std::set<uint64_t>::iterator it = prog_brand_sign_dedup_set.begin();
            it != prog_brand_sign_dedup_set.end(); ++it) {
            control_info->add_prog_brand_sign_dedup(*it);
        }
        std::set<uint64_t>& showninfo_brand_sign_dedup_set = req_q_ctx->get_showninfo_brand_sign_dedup_set();
        for (std::set<uint64_t>::iterator it = showninfo_brand_sign_dedup_set.begin();
            it != showninfo_brand_sign_dedup_set.end(); ++it) {
            control_info->add_prog_brand_sign_dedup(*it);
        }
        //subject freq control for program ideas, no showninfo
        std::set<std::string>& prog_subject_dedup_set = uc_ctx->get_prog_subject_dedup_set();
        for (std::set<std::string>::iterator it = prog_subject_dedup_set.begin();
                it != prog_subject_dedup_set.end(); ++it) {
            control_info->add_prog_subject_dedup(*it);
        }
        //user freq control for program ideas, add showninfo
        std::set<uint32_t>& prog_user_dedup_set = uc_ctx->get_prog_user_dedup_set();
        for (std::set<uint32_t>::iterator it = prog_user_dedup_set.begin();
                it != prog_user_dedup_set.end(); ++it) {
            control_info->add_prog_user_dedup(*it);
        }
        std::set<uint32_t>& showninfo_user_dedup_set = req_q_ctx->get_showninfo_user_dedup_set();
        for (set<uint32_t>::iterator it = showninfo_user_dedup_set.begin();
                it != showninfo_user_dedup_set.end(); ++it) {
            control_info->add_prog_user_dedup(*it);
        }
        //winfo freq control for program ideas, add showninfo
        std::set<uint64_t>& prog_winfo_dedup_set = uc_ctx->get_prog_winfo_dedup_set();
        for (std::set<uint64_t>::iterator it = prog_winfo_dedup_set.begin();
                it != prog_winfo_dedup_set.end(); ++it) {
            control_info->add_prog_winfo_dedup(*it);
        }
        std::set<uint64_t>& showninfo_winfo_dedup_set = req_q_ctx->get_showninfo_winfo_dedup_set();
        for (std::set<uint64_t>::iterator it = showninfo_winfo_dedup_set.begin();
                it != showninfo_winfo_dedup_set.end(); ++it) {
            control_info->add_prog_winfo_dedup(*it);
        }
        //planid freq control for program ideas, no showninfo
        std::set<uint64_t>& prog_planid_dedup_set = uc_ctx->get_prog_planid_dedup_set();
        for (std::set<uint64_t>::iterator it = prog_planid_dedup_set.begin();
                it != prog_planid_dedup_set.end(); ++it) {
            control_info->add_prog_planid_dedup(*it);
        }
        //ideaid freq control for program ideas, add showninfo
        std::set<uint64_t>& prog_ideaid_dedup_set = uc_ctx->get_prog_ideaid_dedup_set();
        for (std::set<uint64_t>::iterator it = prog_ideaid_dedup_set.begin();
                it != prog_ideaid_dedup_set.end(); ++it) {
            control_info->add_prog_ideaid_dedup(*it);
        }
        std::set<uint64_t>& showninfo_ideaid_dedup_set = req_q_ctx->get_showninfo_ideaid_dedup_set();
        for (set<uint64_t>::iterator it = showninfo_ideaid_dedup_set.begin();
                it != showninfo_ideaid_dedup_set.end(); ++it) {
            control_info->add_prog_ideaid_dedup(*it);
        }
        //trade2 freq control for program ideas, add showninfo
        std::set<uint32_t>& prog_trade2_dedup_set = uc_ctx->get_prog_trade2_dedup_set();
        for (std::set<uint32_t>::iterator it = prog_trade2_dedup_set.begin();
                it != prog_trade2_dedup_set.end(); ++it) {
            control_info->add_prog_trade2_dedup(*it);
        }
        std::set<uint32_t>& showninfo_trade2_dedup_set = req_q_ctx->get_showninfo_trade2_dedup_set();
        for (std::set<uint32_t>::iterator it = showninfo_trade2_dedup_set.begin();
                it != showninfo_trade2_dedup_set.end(); ++it) {
            control_info->add_prog_trade2_dedup(*it);
        }
    }

    if (g_switches_on(ocpc_deep_freq_control)) {
        CDEBUG_LOG("begin to pass ocpc deep freq_control info to proxy");
        std::map<uint32_t, std::pair<uint32_t, uint32_t>> _ocpc_deep_user_dedup_map = 
            uc_ctx->get_ocpc_deep_user_dedup_map(); 
        uint32_t ocpc_deep_eshow_threshold = src_freq_conf->ocpc_deep_eshow_threshold();
        uint32_t ocpc_deep_click_threshold = src_freq_conf->ocpc_deep_click_threshold();
        for (std::map<uint32_t, std::pair<uint32_t, uint32_t>>::iterator it =_ocpc_deep_user_dedup_map.begin(); 
                it != _ocpc_deep_user_dedup_map.end(); ++it) {
            uint32_t shows = (it->second).first;
            uint32_t clicks = (it->second).second;
            uint32_t userid = it->first;
            if (shows >= ocpc_deep_eshow_threshold || clicks >= ocpc_deep_click_threshold) {
                control_info->add_ocpc_deep_user_dedup(userid);

                if (g_switches_on(ocpc_reshow) || g_switches_on(ocpc_reshow_prepos)) {
                    TD(q_ctx).reshow_userid_exclusion_set.insert(userid);
                }
                CDEBUG_LOG("userid[%u] shows[%u] clicks[%u] add by threshold show[%u] click[%u]", 
                        userid, shows, clicks, ocpc_deep_eshow_threshold, ocpc_deep_click_threshold);
            }
        }
    }


    return REMIX_GO_ON;
}

char FEED_ATTENTION_CLASS_WEIGHT[] = "feed_attention_class_weight_dict";

int fill_xbox_keywords_content(
        const vector<ums_common_item> & ums_common_item_list,
        uint32_t ums_list_nums,
        std::map<std::string, std::string>& xbox_keywords_content){
    size_t size = ums_common_item_list.size();
    int cnt = 0;
    for (size_t i = 0; i < size; i++) {
        if (ums_common_item_list[i].term[0] != '\0') {
            std::string curr_term = ums_common_item_list[i].term;
            if (cnt >= ums_list_nums) {
                break;
            }
            if (xbox_keywords_content.find(curr_term) == xbox_keywords_content.end()) {
                // lookup local dict
                const feed::feedas::new_dict::z::FeedAttentionClassWeightDict::V* result_ptr = NULL;
                if ((result_ptr = FeedAttentionClassWeightDict::seek(curr_term.c_str())) != NULL) {
                    // valid value content in xbox
                    if (!result_ptr->content().empty()) {
                        std::string curr_content = result_ptr->content().c_str();
                        xbox_keywords_content[curr_term] = curr_content;
                        cnt++;
                    } else {
                        CDEBUG_LOG("AttentionClassWeight word[%s] match but dictionary is null", curr_term.c_str());
                    }
                } else {
                    CDEBUG_LOG("curr_ums_word[%s] is not exist in dict", curr_term.c_str());
                }
            } else {
                CDEBUG_LOG("curr_term[%s] is exist in xbox_keywords_content", curr_term.c_str());
            }
        }
    }
    return 0;
}

char BES_LOOKLIKE_CROWDS_DICT[] = "bes_looklike_crowds_dict";
int bes_kaiwu_lookelike_filter(QueryContext* q_ctx,
        std::vector<kaiwu::kaiwu4nad::UserProfile>& kw_lookalike_crowds) {
    if (!q_ctx) {
        return -1;
    }
    bool is_notice_crowd_id = false;
    bsl::string crowd_notice_bef_filter;
    bsl::string crowd_notice_aft_filter;
    {
        CDEBUG_LOG("before kaiwu_looklike_filter, length[%u]", kw_lookalike_crowds.size());
        std::vector<kaiwu::kaiwu4nad::UserProfile> kw_lookalike_crowds_tmp;
        for (std::vector<kaiwu::kaiwu4nad::UserProfile>::iterator iter = kw_lookalike_crowds.begin();
                iter != kw_lookalike_crowds.end();) {
            if (BesLooklikeCrowdsDict::seek(iter->tag_id()) != NULL) {
                kw_lookalike_crowds_tmp.push_back(*iter);
            } else {
                CDEBUG_LOG("tag_id[%lu] can not be found from bes tagid dict", iter->tag_id());
            }
            iter++;
        }
        kw_lookalike_crowds = kw_lookalike_crowds_tmp;

        CDEBUG_LOG("after kaiwu_looklike_filter, length[%u]", kw_lookalike_crowds.size());
    }
    return 0;
}

extern void GenerateStyleDetailNew(im::remix::QueryContext* q_ctx,advt_data_t* adv,
    feed::tianlu::TemplateOptimizeResult & style_optimization_res,
    const std::string & template_res);

extern void CalStyleCombination(std::vector<std::vector<std::string>> & tVec,
        std::vector<std::string> * tOut,
        const std::string & template_id,
        const std::string & sep1,
        const std::string & sep2);

remix_ret_t FeedProxyProcessModule::make_bs_request(QueryContext* q_ctx,
        feed::feedproxy::FeedProxyRequest* feedproxy_request,
        UpinProcessQueryCtx* upin_ctx,
        UserCenterProcessQueryCtx* uc_ctx,
        KaiwuProcessQueryCtx* kaiwu_ctx)
{
    if (!q_ctx || !feedproxy_request || !upin_ctx || !uc_ctx || !kaiwu_ctx) {
       return REMIX_ERROR;
    }
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (intent_ctx == NULL) {
        CFATAL_LOG("intent ctx is null");
        return REMIX_ERROR;
    }

    ThreadData& td = TD(q_ctx);

    const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
    
    // ums_ctx for user attention
    UmsProcessQueryCtx* ums_ctx = dynamic_cast<UmsProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UmsProcessModule));
    if (ums_ctx == NULL) {
        CWARNING_LOG( "UmsProcessQueryCtx is null");
        return REMIX_ERROR;
    }
    const ums_attr_t& ums_attr = ums_ctx->get_ums_attr_t();

    //FeedInfo
    feed::feedproxy::FeedInfo* feed_info = feedproxy_request->mutable_feed_info();
    feed::feedproxy::CommonInfo* common_info = feedproxy_request->mutable_common_info();
    if (!feed_info || !common_info) {
        CFATAL_LOG("feed_info or common_info is null");
        return REMIX_ERROR;
    }
    AsGeneralTransInfo* as_general_trans_info = common_info->mutable_as_general_trans_info();
    if (nullptr == as_general_trans_info) {
        CFATAL_LOG("as_general_trans_info is null");
        return REMIX_ERROR;
    }
    if (g_switches_on(add_litesearch_redis_module) && td._ls_cache_info.cache_type != 0) {
        if (FLAGS_enable_cache_multi_product && g_switches_on(enable_cache_multi_product)) {
            common_info->set_cache_product(td._ls_cache_info.cache_product);
            CDEBUG_LOG("trans proxy cache product[%u]", common_info->cache_product());
        }
    }

    // flow_type
    feed_info->set_flow_type(feed::FLOW_TYPE_WISE_SEARCH_FEEDS);
    uint32_t src_id = td.aspreq_data.src_id[0];
    feed_info->set_flow_type(feed::FLOW_TYPE_WISE_SEARCH_FEEDS); // bs_flow_type for bes ALL.

    feed::feedproxy::GeedInfo* geed_info = NULL;
    const SrcGeedDesc* src_geed_desc = PD()->get_src_geed_desc(src_id);
    if (g_switches_on(new_gd_interest)) {
        geed_info = feedproxy_request->mutable_geed_info();
        if (!geed_info) {
            CFATAL_LOG("geed_info is null");
            return REMIX_ERROR;
        }
    }

    // edu
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        if (intent_ctx->_kaiwu_education != 0) {
            CDEBUG_LOG("kaiwu_user_education is on");
            feed_info->set_edu((uint32_t) intent_ctx->_kaiwu_education);
        }
    } else {
        if (kaiwu_ctx->_kaiwu_education != 0) {
            CDEBUG_LOG("kaiwu_user_education is on");
            feed_info->set_edu((uint32_t) kaiwu_ctx->_kaiwu_education);
        }
    }

    // interests
    CDEBUG_LOG("DYNC_interests_dedup is on");
    std::set<uint64_t> interest_dedup_set;
    uint32_t add_upin_interest_num = 0;
    // for BCA-Cpp check
    if (upin_ctx == NULL) {
        CWARNING_LOG( "UpinProcessQueryCtx is null");
        return REMIX_ERROR;
    }
    uint32_t feed_add_num = 0;
    std::set<uint64_t> interest_dedup_set_second_level;

    if (g_switches_on(use_goldengate_interest)) {         
        for (uint32_t idx = 0; idx < td._interest_list.size(); idx++) {
            uint64_t interest_id = td._interest_list[idx].id;
            uint32_t i_weight    = td._interest_list[idx].weight;
            uint32_t interest_q  = DEFAULT_INTEREST_Q;
           
            uint64_t interest_id_second_level = interest_id/10000;
            if (!g_switches_on(no_dedup_in_new_interest)) {
                if (interest_dedup_set_second_level.find(interest_id_second_level) 
                        != interest_dedup_set_second_level.end()) {
                        CDEBUG_LOG("goldengate interest_id second level:[%lu] already exists, dedup", interest_id_second_level);
                    continue;
                }
            }
            else {
                // interest id of new product 
                if (interest_id < 1000000) { 
                    if (interest_dedup_set.find(interest_id) != interest_dedup_set.end()) {
                        CDEBUG_LOG("goldengate interest_id :[%lu] already exists, dedup", interest_id);
                        continue;
                    } 
                }
                // interest id of old product
                else {
                    if (interest_dedup_set_second_level.find(interest_id_second_level)
                            != interest_dedup_set_second_level.end()) {
                        CDEBUG_LOG("goldengate interest_id second level:[%lu] already exists, dedup", 
                            interest_id_second_level);
                        continue;
                    }
                }
            }
            
            InterestInfo* interest_info = NULL;
            if (g_switches_on(enable_split_interest)) {
                // interest id of new product
                if (interest_id < 1000000) {
                    interest_info = feed_info->add_trade_tags();
                    CDEBUG_LOG("goldengate add new interest_id [%lu] ", interest_id);
                }
                else {
                    interest_info = feed_info->add_interests();    
                }
            }
            else {
                interest_info = feed_info->add_interests();
            }
            if (interest_info == NULL) {
                CFATAL_LOG("interest_info is null");
                continue;
            }

            interest_info->set_id(interest_id);
            interest_info->set_weight(i_weight);
            CDEBUG_LOG("goldengate set interest_id[%lu], weight[%u]", interest_id, i_weight);

            if (td._interest_list[idx].source < INTEREST_INFO_SOURCE_COUNT) {
                interest_info->set_source(feed::InterestInfoSource(td._interest_list[idx].source));
            } else {
                interest_info->set_source(DEFAULT);
            }
            CDEBUG_LOG("feedgoldengate set interest_info interest_id[%lu], source[%u]",
                    interest_id, interest_info->source());

            if (g_switches_on(add_pa_interest) && interest_id < 1000000) {
                InterestInfo* pa_new_interest = as_general_trans_info->add_new_interests();
                if (pa_new_interest != NULL) {
                    pa_new_interest->CopyFrom(*interest_info); 
                }
            }
            
            if (g_switches_on(new_gd_interest) && interest_id < 1000000) {
                //GD采用新兴趣
                if (g_switches_on(geed_interest_weight) && src_geed_desc != NULL) {
                    for (int j = 0; j < src_geed_desc->interest_conf_size(); j++) {
                        if (src_geed_desc->interest_conf(j).type() == 0 
                        && interest_id == src_geed_desc->interest_conf(j).interest_id() 
                        && i_weight >= src_geed_desc->interest_conf(j).min_weight()) {
                            geed::assist::UserProfile *geed_interest = geed_info->add_user_interests();
                            if (geed_interest) {
                                geed_interest->set_tag_id(interest_id);
                                geed_interest->set_weight(i_weight);
                                CDEBUG_LOG("geed add equal new interest_id[%d] weight[%d]", interest_id, i_weight);
                            }
                        } else if (src_geed_desc->interest_conf(j).type() == 1 
                        && src_geed_desc->interest_conf(j).interest_id() > 0
                        && interest_id % src_geed_desc->interest_conf(j).interest_id() == 0 
                        && i_weight >= src_geed_desc->interest_conf(j).min_weight()) {
                            geed::assist::UserProfile *geed_interest = geed_info->add_user_interests();
                            if (geed_interest) {
                                geed_interest->set_tag_id(interest_id);
                                geed_interest->set_weight(i_weight);
                                CDEBUG_LOG("geed add mod equal new interest_id[%d] weight[%d]", interest_id, i_weight);
                            }
                        }
                    }
                } else {
                    //默认情况下兴趣全部取
                    geed::assist::UserProfile *geed_interest = geed_info->add_user_interests();
                    if (geed_interest) {
                        geed_interest->set_tag_id(interest_id);
                        geed_interest->set_weight(i_weight);
                        CDEBUG_LOG("geed add all new interest_id[%d] weight[%d]", interest_id, i_weight);
                    }
                }
            }

            feed_add_num += 1;
            if (!g_switches_on(no_dedup_in_new_interest)) {
                interest_dedup_set_second_level.insert(interest_id_second_level);
            }
            else {
                interest_dedup_set_second_level.insert(interest_id_second_level);
                interest_dedup_set.insert(interest_id);
            }
        }
        CDEBUG_LOG("feedbs add goldengate interest num:[%u]",feed_add_num);
    }
    if (g_switches_on(use_feed_interest)) {
        std::string feed_interest_srcids = PD()->global_params_conf->feed_interest_feature_srcids();
        
        if (is_src_in_config(feed_interest_srcids, (int)src_id)) {
            std::vector<haokan_interest_t>& feed_interest_vec = upin_ctx->get_feed_interest_feature();
            CDEBUG_LOG("feed xbox interest_id size:[%u]", feed_interest_vec.size());
            for (uint32_t idx = 0; idx < feed_interest_vec.size(); idx++) {
                uint64_t interest_id = feed_interest_vec[idx].id;
                uint32_t i_weight    = feed_interest_vec[idx].weight;
                uint32_t interest_q  = DEFAULT_INTEREST_Q;
               
                uint64_t interest_id_second_level = interest_id/10000;
                if (!g_switches_on(no_dedup_in_new_interest)) {
                    if (interest_dedup_set_second_level.find(interest_id_second_level) 
                            != interest_dedup_set_second_level.end()) {
                        CDEBUG_LOG("feed interest_id second level:[%lu] already exists, dedup", interest_id_second_level);
                        continue;
                    }
                }
                else {
                    // interest id of new product
                    if (interest_id < 1000000) {
                        if (interest_dedup_set.find(interest_id) != interest_dedup_set.end()) {
                            CDEBUG_LOG("feed interest_id :[%lu] already exists, dedup", interest_id);
                            continue;
                        }
                    }
                    // interest id of old product
                    else {
                        if (interest_dedup_set_second_level.find(interest_id_second_level)
                                != interest_dedup_set_second_level.end()) {
                            CDEBUG_LOG("feed interest_id second level:[%lu] already exists, dedup",
                                interest_id_second_level);
                            continue;
                        }
                    }
                }
                
                InterestInfo* interest_info = NULL;
                if (g_switches_on(enable_split_interest)) {
                    // interest id of new product
                    if (interest_id < 1000000) {
                        interest_info = feed_info->add_trade_tags();
                        CDEBUG_LOG("feed add new interest_id [%lu] ", interest_id);
                    }
                    else {
                        interest_info = feed_info->add_interests();
                    }
                }
                else {
                    interest_info = feed_info->add_interests();
                }
                if (interest_info == NULL) {
                    continue;
                }

                interest_info->set_id(interest_id);
                interest_info->set_weight(i_weight);
                CDEBUG_LOG("feed set interest_id[%lu], weight[%u]", interest_id, i_weight);

                interest_info->set_source(FEEDS);
                CDEBUG_LOG("feed set interest_info interest_id[%lu], source[%u]",
                        interest_id, interest_info->source());

                if (g_switches_on(add_pa_interest) && interest_id < 1000000) {
                    InterestInfo* pa_new_interest = as_general_trans_info->add_new_interests();
                    if (pa_new_interest != NULL) {
                        pa_new_interest->CopyFrom(*interest_info); 
                    }
                }

                if (g_switches_on(new_gd_interest) && interest_id < 1000000) {
                    //GD采用新兴趣
                    if (g_switches_on(geed_interest_weight) && src_geed_desc != NULL) {
                        for (int j = 0; j < src_geed_desc->interest_conf_size(); j++) {
                            if (src_geed_desc->interest_conf(j).type() == 0 
                            && interest_id == src_geed_desc->interest_conf(j).interest_id() 
                            && i_weight >= src_geed_desc->interest_conf(j).min_weight()) {
                                geed::assist::UserProfile *geed_interest = geed_info->add_user_interests();
                                if (geed_interest) {
                                    geed_interest->set_tag_id(interest_id);
                                    geed_interest->set_weight(i_weight);
                                    CDEBUG_LOG("geed add equal new interest_id[%d] weight[%d]", interest_id, i_weight);
                                }
                            } else if (src_geed_desc->interest_conf(j).type() == 1 
                            && src_geed_desc->interest_conf(j).interest_id() > 0
                            && interest_id % src_geed_desc->interest_conf(j).interest_id() == 0 
                            && i_weight >= src_geed_desc->interest_conf(j).min_weight()) {
                                geed::assist::UserProfile *geed_interest = geed_info->add_user_interests();
                                if (geed_interest) {
                                    geed_interest->set_tag_id(interest_id);
                                    geed_interest->set_weight(i_weight);
                                    CDEBUG_LOG("geed add mod equal new interest_id[%d] weight[%d]", interest_id, i_weight);
                                }
                            }
                        }
                    } else {
                        //默认情况下兴趣全部取
                        geed::assist::UserProfile *geed_interest = geed_info->add_user_interests();
                        if (geed_interest) {
                            geed_interest->set_tag_id(interest_id);
                            geed_interest->set_weight(i_weight);
                            CDEBUG_LOG("geed add all new interest_id[%d] weight[%d]", interest_id, i_weight);
                        }
                    }
                }

                feed_add_num += 1;
                if (!g_switches_on(no_dedup_in_new_interest)) {
                    interest_dedup_set_second_level.insert(interest_id_second_level);
                }
                else {
                    interest_dedup_set_second_level.insert(interest_id_second_level);
                    interest_dedup_set.insert(interest_id);
                }
                CDEBUG_LOG("interest_dedup_set insert interest_id second level:[%lu]", interest_id_second_level);
            }//end of for
        }//end of src_id if
        CDEBUG_LOG("feedbs add feed interest num:[%u]",feed_add_num);
    }//end of feeds if

    uint32_t feed_interest_online_add_num = 0;
    if (g_switches_on(feed_online_interest_feature)) {
        std::string feed_interest_srcids = PD()->global_params_conf->feed_online_interest_srcids();
        if (is_src_in_config(feed_interest_srcids, (int)src_id)) {
            const std::vector<haokan_interest_t>& feed_online_interest_vec = upin_ctx->get_feed_online_interest_feature();
            CDEBUG_LOG("feed interest online add query num is :[%u]", feed_online_interest_vec.size());
            for (uint32_t idx = 0; idx < feed_online_interest_vec.size(); ++idx) {
                uint64_t interest_id = feed_online_interest_vec[idx].id;
                uint32_t i_weight    = feed_online_interest_vec[idx].weight;
                uint32_t interest_q  = DEFAULT_INTEREST_Q;
                // 二级兴趣去重
                uint64_t interest_id_second_level = interest_id/10000;
                if (interest_dedup_set_second_level.find(interest_id_second_level)
                        != interest_dedup_set_second_level.end()) {
                    CDEBUG_LOG("feed online interest_id second level:[%lu] already exists, dedup",
                        interest_id_second_level);
                    continue;
                }
                InterestInfo* interest_info = feed_info->add_interests();
                if (interest_info == NULL) {
                    continue;
                }
                interest_info->set_id(interest_id);
                interest_info->set_weight(i_weight);
                interest_info->set_source(HISTORY_ACTION_EMBEDDING_VEC);
                feed_interest_online_add_num += 1;
                interest_dedup_set_second_level.insert(interest_id_second_level);
            }//end of for
        }//end of src_id if
        CDEBUG_LOG("feedbs add feed online interest num:[%u]",feed_interest_online_add_num);
    }//end of feeds if

    uint32_t add_haokan_interest_num = 0;
    if (g_switches_on(haokan_interest_feature)) {
        std::string haokan_interest_srcids = PD()->global_params_conf->haokan_interest_feature_srcids();
        if (is_src_in_config(haokan_interest_srcids, (int)src_id)) {
            std::vector<haokan_interest_t>& haokan_interest_vec = upin_ctx->get_haokan_interest_feature();
            CDEBUG_LOG("original haokan xbox interest_id size:[%u]", haokan_interest_vec.size());
            for (uint32_t idx = 0; idx < haokan_interest_vec.size(); idx++) {
                uint64_t interest_id = haokan_interest_vec[idx].id;
                uint32_t i_weight    = haokan_interest_vec[idx].weight;
                uint32_t interest_q  = DEFAULT_INTEREST_Q;

                uint64_t interest_id_second_level = interest_id / 10000;
                if (g_switches_on(use_feed_interest)) {
                    if (!g_switches_on(no_dedup_in_new_interest)) {
                        if (interest_dedup_set_second_level.find(interest_id_second_level) 
                                != interest_dedup_set_second_level.end()) {
                            CDEBUG_LOG("haokan interest_id second level:[%lu] already exists, dedup", 
                                interest_id_second_level);
                            continue;
                        }
                    }
                    else {
                        // interest id of new product
                        if (interest_id < 1000000) {
                            if (interest_dedup_set.find(interest_id) != interest_dedup_set.end()) {
                                CDEBUG_LOG("haokan interest_id :[%lu] already exists, dedup", interest_id);
                                continue;
                            }
                        }
                        // interest id of old product
                        else {
                            if (interest_dedup_set_second_level.find(interest_id_second_level)
                                    != interest_dedup_set_second_level.end()) {
                                CDEBUG_LOG("haokan interest_id second level:[%lu] already exists, dedup",
                                    interest_id_second_level);
                                continue;
                            }
                        }
                    }
                }

                if (!g_switches_on(use_feed_interest)) {
                    if (interest_dedup_set.find(interest_id) != interest_dedup_set.end()) {
                        CDEBUG_LOG("haokan interest_id:[%lu] already exists, dedup", interest_id);
                        continue;
                    }
                }
                InterestInfo* interest_info = feed_info->add_interests();
                interest_info->set_id(interest_id);
                interest_info->set_weight(i_weight);
                CDEBUG_LOG("haokan set interest_id[%lu], weight[%u]", interest_id, i_weight);

                interest_info->set_source(UPIN);
                CDEBUG_LOG("haokan set interest_info interest_id[%lu], source[%u]",
                        interest_id, interest_info->source());

                add_haokan_interest_num += 1;
                interest_dedup_set.insert(interest_id);
                CDEBUG_LOG("interest_dedup_set insert interest_id:[%lu]", interest_id);
                if (g_switches_on(use_feed_interest)) {
                    interest_dedup_set_second_level.insert(interest_id_second_level);
                    CDEBUG_LOG("haokan_interest_dedup_set insert interest_id second level:[%lu]", interest_id_second_level);
                }
            }
        }
        CDEBUG_LOG("feedbs add haokan interest num:%u", add_haokan_interest_num);
    }


    {
        for (uint32_t idx = 0; idx < wise_dt_attr_info.dt_interest_vector.size(); idx++) {
            uint64_t interest_id = wise_dt_attr_info.dt_interest_vector[idx].id;
            uint32_t interest_q = DEFAULT_INTEREST_Q;
            uint64_t interest_id_second_level = 0;

            if (g_switches_on(use_feed_interest)) {
                interest_id_second_level = interest_id/10000;
                if (interest_dedup_set_second_level.find(interest_id_second_level) 
                        != interest_dedup_set_second_level.end()) {
                    CDEBUG_LOG("upin interest_id second level:[%lu] already exists, dedup", 
                    interest_id_second_level);
                    continue;
                }
            }

            uint32_t i_weight = 0;
            i_weight = wise_dt_attr_info.dt_interest_vector[idx].weight;

            if (!g_switches_on(use_feed_interest)) {
                if (interest_dedup_set.find(interest_id) != interest_dedup_set.end()) {
                    CDEBUG_LOG("upin interest_id:[%lu] already exists, dedup", interest_id);
                    continue;
                }
            }
            InterestInfo* interest_info = NULL;
            if (g_switches_on(enable_split_interest)) {
                if (interest_id < 1000000) { // interest id of new product
                    interest_info = feed_info->add_trade_tags();
                    CDEBUG_LOG("upin add new interest_id [%lu] ", interest_id);
                }
                else {
                    interest_info = feed_info->add_interests();
                }
             }
             else {
                interest_info = feed_info->add_interests();
             }

            interest_info->set_id(interest_id);
            interest_info->set_weight(i_weight);
            CDEBUG_LOG("upin set interest_id[%lu], weight[%u]", interest_id, i_weight);

            interest_info->set_source(UPIN);
            CDEBUG_LOG("upin set interest_id[%lu], source[%u]",
                    interest_id, interest_info->source());

            if (g_switches_on(add_pa_interest) && interest_id < 1000000) {
                InterestInfo* pa_new_interest = as_general_trans_info->add_new_interests();
                if (pa_new_interest != NULL) {
                    pa_new_interest->CopyFrom(*interest_info); 
                }
            }
            add_upin_interest_num += 1;
            interest_dedup_set.insert(interest_id);
            CDEBUG_LOG("interest_dedup_set insert interest_id:[%lu]", interest_id);
            CDEBUG_LOG("no ratio interest id=%lu", interest_id);

            if (g_switches_on(use_feed_interest)) {
                interest_dedup_set_second_level.insert(interest_id_second_level);
                CDEBUG_LOG("upin_interest_dedup_set insert interest_id second level:[%lu]", interest_id_second_level);
            }
        }
    }
    CDEBUG_LOG("feedproxy add wise_dt_attr_info interest num:%u", add_upin_interest_num);
    if (g_switches_on(write_index_log)) {
        INDEX_LOG(TD(q_ctx), g_index_name(bs_upin_interest_num), add_upin_interest_num);
    }

    if (g_switches_on(use_feed_interest)) {
        CDEBUG_LOG("merge upin_interest_num[%u] and feed_interest_num[%u] together", add_upin_interest_num, feed_add_num);
        add_upin_interest_num += feed_add_num;
        CDEBUG_LOG("the merged num[%u]", add_upin_interest_num);
    }
    if (g_switches_on(feed_online_interest_feature)) {
        CDEBUG_LOG("merge upin_interest_num[%u] and feed_interest_online_num[%u] together", add_upin_interest_num, feed_interest_online_add_num);
        add_upin_interest_num += feed_interest_online_add_num;
        CDEBUG_LOG("the merged num[%u]", add_upin_interest_num);
    }

    if (g_switches_on(haokan_interest_feature)) {
        CDEBUG_LOG("merge upin_interest_num[%u] and add_haokan_interest_num[%u] together", 
                add_upin_interest_num, add_haokan_interest_num);
        add_upin_interest_num += add_haokan_interest_num;
        CDEBUG_LOG("after haokan merged num[%u]", add_upin_interest_num);
    }

    if (g_switches_on(use_feed_interest)) {
        bsl::string final_interest_info;
        uint32_t ori_interest_num = feed_info->interests_size();
        TD(q_ctx).ori_interest_num = ori_interest_num;
        for (uint32_t i = 0; i < ori_interest_num; i++) {
            final_interest_info.appendf("%lu|", (feed_info->interests(i)).id());
        }
        CDEBUG_LOG("after the method, interest list is :%s", final_interest_info.c_str());
    }

    // intent_trigger_info.query_list
    if (g_switches_on(new_branch_info)) {
        if (g_switches_on(feedbs_query_select)) {
            uint32_t src_id = td.aspreq_data.src_id[0];
            if (g_switches_on(proxy_add_query_profile)) {
                if (g_switches_on(enable_bes_not_visit_goldengate)) {
                    if (upin_ctx != NULL) {
                            const wise_dt_attr_info_t& upin_dt_res = upin_ctx->get_wise_dt_attr_info();
                            const std::string& query_profile_str = upin_dt_res.query_profile;        
                            
                            if (g_switches_on(add_intent_query_bidword)
                                    && g_switches_on(enable_intent_bidword_to_rec_query)) {
                                if (g_switches_on(enable_other_bidwords_into_branchids)) {
                                    add_query_profile_to_query_list_and_queryprofile_list_with_branchid_process(query_profile_str,
                                                                    td.query_list, td.queryprofile_list, td._idx_process_query_list);
                                } else {
                                    add_query_profile_to_query_list_and_queryprofile_list(query_profile_str,
                                                                    td.query_list, td.queryprofile_list);
                                }
                            } else {
                                add_query_profile_to_query_list(query_profile_str, td.query_list);
                            }
                            CDEBUG_LOG("bes add query_profile to query_list");
                    }
                } else {
                 
                    if (is_src_in_config(PD()->global_params_conf->litegoldengate_src_list(), src_id)) {
                        if (upin_ctx != NULL) {
                            const wise_dt_attr_info_t& upin_dt_res = upin_ctx->get_wise_dt_attr_info();
                            const std::string& query_profile_str = upin_dt_res.query_profile;        
                            
                            if (g_switches_on(add_intent_query_bidword)
                                    && g_switches_on(enable_intent_bidword_to_rec_query)) {
                                if (g_switches_on(enable_other_bidwords_into_branchids)) {
                                    add_query_profile_to_query_list_and_queryprofile_list_with_branchid_process(query_profile_str,
                                                                    td.query_list, td.queryprofile_list, td._idx_process_query_list);
                                } else {
                                    add_query_profile_to_query_list_and_queryprofile_list(query_profile_str,
                                                                    td.query_list, td.queryprofile_list);
                                }
                            } else {
                                add_query_profile_to_query_list(query_profile_str, td.query_list);
                            }
                            CDEBUG_LOG("add query_profile to query_list");
                        }
                    }
                }
            }

            if (g_switches_on(add_intent_query_bidword) && g_switches_on(add_intent_title_bidword)) {
                try {
                        const conf::SrcConfig* src_config = NULL;
                        yacl::YaclConfPtr<conf::QueryProcessConf>& query_process_conf
                            = PD()->query_process_conf;
                        for (int i = 0; i < td.aspreq_data.src_num && src_config == NULL; ++i) {
                            for (int j = 0; j < query_process_conf->src_config_size(); ++j) {
                                if (query_process_conf->src_config(j).src_id() == td.aspreq_data.src_id[i]) {
                                    src_config = &(query_process_conf->src_config(j));
                                    break;
                                }
                            }
                        }
                        if (NULL == src_config) {
                            CWARNING_LOG("src config is null");
                        } else {
                            CDEBUG_LOG("src config is found");

                            uint32_t cur_num_of_intent_query_bidword = 0;
                            uint32_t cur_num_of_intent_title_bidword = 0;
                            uint32_t cur_num_of_bidword_from_goldengate = 0;

                            get_bidword_size_of_multiSources(q_ctx, src_config, cur_num_of_intent_query_bidword, cur_num_of_intent_title_bidword, cur_num_of_bidword_from_goldengate);

                            CDEBUG_LOG("config loaded, intent_query_bidword_num [%u], intent_title_bidword_num [%u], goldengate_bidword_num [%u]",
                                    cur_num_of_intent_query_bidword, cur_num_of_intent_title_bidword, cur_num_of_bidword_from_goldengate);

                            if (!g_switches_on(bidword_cpm_merge)) {
                                merge_intent_bidword_of_query_and_title_to_goldengate_bidword_with_branchid_process(td.query_list, td.user_query_bidword_list, 
                                        td.user_title_bidword_list, cur_num_of_intent_query_bidword, cur_num_of_intent_title_bidword, 
                                        cur_num_of_bidword_from_goldengate, td._idx_process_query_list);
                            } else {
                                try {
                                    cpm_merge_bidword_with_branchid_process(td.query_list, td.user_query_bidword_list, 
                                        td.user_title_bidword_list, td._idx_process_query_list, td.cpm_query_list);

                                    uint32_t conf_max_num = src_config->max_num_of_bidword();
                                    if (td.cpm_query_list.size() != 0) {
                                        td.query_list.clear();
                                        td.query_list.assign(td.cpm_query_list.begin(), td.cpm_query_list.end());

                                        CDEBUG_LOG("before resize, query_list size [%u]", td.query_list.size());
                                        if(td.query_list.size() > conf_max_num) { 
                                            td.query_list.resize(conf_max_num);
                                        }
                                        CDEBUG_LOG("after resize, query_list size [%u]", td.query_list.size());
                                    }
                                } catch (...) {
                                    CWARNING_LOG("merge bidword exception");
                                }

                            }

                        }
                } catch (...) {
                        CWARNING_LOG("other exception");
                }
            } else {
                if (g_switches_on(add_intent_query_bidword)) {
                    try {
                        const conf::SrcConfig* src_config = NULL;
                        yacl::YaclConfPtr<conf::QueryProcessConf>& query_process_conf
                            = PD()->query_process_conf;
                        for (int i = 0; i < td.aspreq_data.src_num && src_config == NULL; ++i) {
                            for (int j = 0; j < query_process_conf->src_config_size(); ++j) {
                                if (query_process_conf->src_config(j).src_id() == td.aspreq_data.src_id[i]) {
                                    src_config = &(query_process_conf->src_config(j));
                                    break;
                                }
                            }
                        }

                        if (NULL == src_config) {
                            CWARNING_LOG("src config is null");
                        } else {
                            CDEBUG_LOG("src config is found");
                            double conf_intent_bidword_ratio = src_config->intent_bidword_ratio();
                            conf_intent_bidword_ratio = conf_intent_bidword_ratio <= 1.0 ? conf_intent_bidword_ratio : 1.0;
                            uint32_t conf_max_num = src_config->max_num_of_bidword();
                            uint32_t num_of_intent_bidword = td.user_query_bidword_list.size(); 
                            uint32_t num_of_bidword_from_goldengate = td.query_list.size(); 
                            uint32_t cur_num_of_intent_bidword = num_of_intent_bidword;
                            uint32_t cur_num_of_bidword_from_goldengate = num_of_bidword_from_goldengate;

                            CDEBUG_LOG("intent_bidword_ratio [%f], max_num_of_bidword [%u]", conf_intent_bidword_ratio, conf_max_num);
                            CDEBUG_LOG("intent_bidword_ratio [%f], max_num_of_bidword [%u]", conf_intent_bidword_ratio, conf_max_num);

                            if (num_of_intent_bidword + num_of_bidword_from_goldengate >= conf_max_num) {
                                uint32_t truncated_num_of_intent_bidword = (uint32_t)(conf_max_num * conf_intent_bidword_ratio);
                                uint32_t truncated_num_of_bidword_from_goldengate = (uint32_t)(conf_max_num - truncated_num_of_intent_bidword);
                                cur_num_of_intent_bidword = truncated_num_of_intent_bidword > num_of_intent_bidword ? num_of_intent_bidword : truncated_num_of_intent_bidword;
                                cur_num_of_bidword_from_goldengate = 
                                    truncated_num_of_bidword_from_goldengate > num_of_bidword_from_goldengate ? num_of_bidword_from_goldengate : truncated_num_of_bidword_from_goldengate;
                            }
                            if (g_switches_on(enable_other_bidwords_into_branchids)) {
                                merge_intent_bidword_and_goldengate_bidword_with_branchid_process(td.query_list, td.user_query_bidword_list, 
                                                                                cur_num_of_intent_bidword, cur_num_of_bidword_from_goldengate, td._idx_process_query_list);
                            } else {
                                merge_intent_bidword_and_goldengate_bidword(td.query_list, td.user_query_bidword_list, 
                                                                                cur_num_of_intent_bidword, cur_num_of_bidword_from_goldengate);
                            }

                        }
                    } catch (...) {
                        CWARNING_LOG("other exception");
                    }
     

                }
            }
            td.feedbs_query_list = intent_trigger_select_key(td.query_list, src_id, MATCH_TYPE_QUERY);
            add_intent_info_bs_list_new(q_ctx,
                    boost::bind(&IntentTriggerInfo::add_query_list,
                        feed_info->mutable_intent_trigger_info()), td.feedbs_query_list);
            if (g_switches_on(write_index_log)) {
                INDEX_LOG(TD(q_ctx), g_index_name(bs_intent_trigger_query_size), td.feedbs_query_list.size());
            }
            get_self_context(q_ctx)->_bs_intent_trigger_size_t.query_list_size =
                    td.feedbs_query_list.size();
        } else {
            add_intent_info_bs_list_new(q_ctx,
                    boost::bind(&IntentTriggerInfo::add_query_list,
                        feed_info->mutable_intent_trigger_info()), td.query_list);
            if (g_switches_on(write_index_log)) {
                INDEX_LOG(TD(q_ctx), g_index_name(bs_intent_trigger_query_size), td.query_list.size());
            }
            get_self_context(q_ctx)->_bs_intent_trigger_size_t.query_list_size =
                    td.query_list.size();
        }
        if (g_switches_on(truncate_time_log)) {
            q_ctx->_all_mods_query_time.end();
            get_self_context(q_ctx)->_bs_intent_trigger_size_t.query_handle_time =
                    q_ctx->_all_mods_query_time.usec_elapsed();
        }
    }

    if (FLAGS_enable_force_attribution && g_switches_on(enable_force_attribution)) {
        ThreadData& td = TD(q_ctx);
        ls_cache_info& ls_cache_info = td._ls_cache_info;

        if (ls_cache_info.force_attribution_redis_send 
                && ls_cache_info.force_attribution_redis_recv 
                && (!ls_cache_info.force_attribution_brand.empty() || ls_cache_info.force_attribution_brand_set.size() > 0)) {
            feed::HierarchyTriggerSignals force_attribution_brands_item;
            force_attribution_brands_item.set_signal_type("force_attribution_brands");

            if (g_switches_on(enable_force_attribution_update) && ls_cache_info.force_attribution_brand_set.size() > 0) {
                for (const std::string& brand: ls_cache_info.force_attribution_brand_set) {
                    force_attribution_brands_item.add_signals(brand);
                }
                CDEBUG_LOG("hierarchy_trigger_signals add item force_attribution_brands size: [%d]", force_attribution_brands_item.signals_size());
            } else if (!ls_cache_info.force_attribution_brand.empty()) {
                force_attribution_brands_item.add_signals(ls_cache_info.force_attribution_brand);
                CDEBUG_LOG("hierarchy_trigger_signals add item force_attribution_brands [%s]", force_attribution_brands_item.signals(0).c_str());
            }
            
            td._hierarchy_trigger_signals.emplace_back(std::move(force_attribution_brands_item));
        }

    }

    if (g_switches_on(enable_redis_get_device_pv)) {
        handle_bes_pv_get_response(q_ctx);
    }

    if (g_switches_on(bes_device_pv_trigger)) {
        ThreadData& td = TD(q_ctx);
        int64_t deviceid_pv = td.bes_deviceid_pv;
        std::string top = "top_pv";
        std::string middle = "middle_pv";
        std::string tail = "tail_pv";
    
        feed::HierarchyTriggerSignals device_pv_top_item;
        feed::HierarchyTriggerSignals device_pv_middle_item;
        feed::HierarchyTriggerSignals device_pv_tail_item;
        device_pv_top_item.set_signal_type("device_pv_top");
        device_pv_middle_item.set_signal_type("device_pv_middle");
        device_pv_tail_item.set_signal_type("device_pv_tail");
    
        if ((deviceid_pv >= 0) && (deviceid_pv < 10)) {
            device_pv_top_item.add_signals(top.c_str());
            td._hierarchy_trigger_signals.emplace_back(std::move(device_pv_top_item));
        } else if ((deviceid_pv >= 10) && (deviceid_pv < 20)) {
            device_pv_middle_item.add_signals(middle.c_str());
            td._hierarchy_trigger_signals.emplace_back(std::move(device_pv_middle_item));
        } else {
            device_pv_tail_item.add_signals(tail.c_str());
            td._hierarchy_trigger_signals.emplace_back(std::move(device_pv_tail_item));
        }
        
        CDEBUG_LOG("hierarchy_trigger_signals add device pv [%ld]", deviceid_pv);
    }

    
    // intent_trigger_info.package_list
    if (FLAGS_multiquery_interface_update) {
        uint32_t src_id = td.aspreq_data.src_id[0];
        if (g_switches_on(new_branch_info)) {
            if (g_switches_on(feedbs_package_select)) {
                uint32_t src_id = td.aspreq_data.src_id[0];
                td.feedbs_package_list = intent_trigger_select_key(td.package_list, src_id, MATCH_TYPE_PACKAGE);
                add_intent_info_bs_list_new(q_ctx,
                        boost::bind(&IntentTriggerInfo::add_package_list,
                            feed_info->mutable_intent_trigger_info()), td.feedbs_package_list);
                if (g_switches_on(write_index_log)) {
                    INDEX_LOG(TD(q_ctx), g_index_name(bs_intent_trigger_package_size), td.feedbs_package_list.size());
                }
                get_self_context(q_ctx)->_bs_intent_trigger_size_t.package_list_size =
                        td.feedbs_package_list.size();
            } else {
                get_self_context(q_ctx)->_bs_intent_trigger_size_t.package_list_size =
                        td.package_list.size();
            }
            if (g_switches_on(truncate_time_log)) {
                q_ctx->_all_mods_query_time.end();
                get_self_context(q_ctx)->_bs_intent_trigger_size_t.package_handle_time =
                        q_ctx->_all_mods_query_time.usec_elapsed();
            }
        }
    }

    // intent_trigger_info.search_keyword_list
    if (g_switches_on(new_branch_info)) {
        CDEBUG_LOG("length of searchkeyword is [%d]", td.search_keyword_list.size());
        add_intent_info_bs_list_new(q_ctx,
                boost::bind(&IntentTriggerInfo::add_search_keyword_list, feed_info->mutable_intent_trigger_info()), td.search_keyword_list);
        if (g_switches_on(write_index_log)) {
            INDEX_LOG(TD(q_ctx), g_index_name(bs_intent_trigger_skw_size), td.search_keyword_list.size());
        }
    }
    get_self_context(q_ctx)->_bs_intent_trigger_size_t.search_keyword_list_size =
            td.search_keyword_list.size();

    // intent_trigger_info.intent_keyword_list
    if (g_switches_on(new_branch_info)) {
        if (!g_switches_on(use_kg_service)) {
            add_intent_info_bs_list_new(q_ctx,
                    boost::bind(&IntentTriggerInfo::add_intent_keyword_list, feed_info->mutable_intent_trigger_info()), td.intent_keyword_list);
            if (g_switches_on(write_index_log)) {
                INDEX_LOG(TD(q_ctx), g_index_name(bs_intent_trigger_ikw_size), td.intent_keyword_list.size());
            }
            get_self_context(q_ctx)->_bs_intent_trigger_size_t.intent_keyword_size =
                    td.intent_keyword_list.size();
        }
    }
   
    // set rewrite query for huichuan youxi
    src_id = TD(q_ctx).aspreq_data.src_id[0];
    std::string huichuan_game_midpage_srcids = PD()->global_params_conf->huichuan_game_midpage_srcids();
    std::string encourage_video_structured_srcids = 
        PD()->global_params_conf->encourage_video_structured_srcids();
    if (is_src_in_config(huichuan_game_midpage_srcids, src_id) || 
            is_src_in_config(encourage_video_structured_srcids, src_id)) {
        CDEBUG_LOG("search rewrite_query and categoy and subject to huichuan youxi");
        add_vertical_info(q_ctx,
                boost::bind(&IntentTriggerInfo::add_vertical_keyword_list, feed_info->mutable_intent_trigger_info()));
    }

    // lt_intent_crowds
    int lt_intent_size = kaiwu_ctx->_kaiwu_attr.lt_intent_crowds_vector.size();
    for (int i = 0; i < lt_intent_size; i++) {
        uint64_t id = kaiwu_ctx->_kaiwu_attr.lt_intent_crowds_vector[i].id;
        int32_t weight = kaiwu_ctx->_kaiwu_attr.lt_intent_crowds_vector[i].weight;
        feed::InterestInfo* lt_intent = feed_info->add_lt_intent_crowds();
        lt_intent->set_id(id);
        lt_intent->set_weight(weight);
    }
    CDEBUG_LOG("set feedbs lt_intent_crowds num=[%d]", lt_intent_size);
    if (g_switches_on(write_index_log)){
         INDEX_LOG(TD(q_ctx),g_index_name(bs_intent_crowds_num), lt_intent_size);
    }

    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        bes_kaiwu_lookelike_filter(q_ctx, intent_ctx->_looklike_crowds);
    } else {
        bes_kaiwu_lookelike_filter(q_ctx, kaiwu_ctx->_looklike_crowds);
    }
    // looklike_crowds
    yacl::YaclConfPtr<OtpaConfig>& otpa_config = PD()->otpa_conf;
    if (g_switches_on(looklike_merge_strategy) && g_switches_on(lookalike_merge_strategy_new)) {
        int kw_lookalike_crowds_size = 0;
        if (g_switches_on(add_new_intent) && td._is_req_intent) {
            kw_lookalike_crowds_size = intent_ctx->_looklike_crowds.size();
        } else {
            kw_lookalike_crowds_size = kaiwu_ctx->_looklike_crowds.size();
        }
        if (g_switches_on(write_index_log)) {
            INDEX_LOG(TD(q_ctx), g_index_name(bs_looklike_crowds_num), kw_lookalike_crowds_size);
        }
        if (g_switches_on(add_new_intent) && td._is_req_intent) {
            if (g_switches_on(enable_yifang_crowdid_from_xbox)) {
                CDEBUG_LOG("get yifang crowdid from xbox");
                merge_lookalike_by_kw_otpa_new(q_ctx, intent_ctx->_looklike_crowds, feed_info);
            } else {
                merge_lookalike_by_kw_otpa(intent_ctx->_looklike_crowds, feed_info);
            }
        } else {
            if (g_switches_on(enable_yifang_crowdid_from_xbox)) {
                CDEBUG_LOG("kaiwu_ctx: get yifang crowdid from xbox");
                merge_lookalike_by_kw_otpa_new(q_ctx, kaiwu_ctx->_looklike_crowds, feed_info);
            } else {
                merge_lookalike_by_kw_otpa(kaiwu_ctx->_looklike_crowds, feed_info);
            }
            
        }
    } else {
        //lookalike
        int looklike_crowds_size = 0;
        if (g_switches_on(add_new_intent) && td._is_req_intent) {
            looklike_crowds_size = intent_ctx->_looklike_crowds.size();
        } else {
            looklike_crowds_size = kaiwu_ctx->_looklike_crowds.size();
        }
        if (g_switches_on(write_index_log)) {
            INDEX_LOG(TD(q_ctx), g_index_name(bs_looklike_crowds_num), looklike_crowds_size);
        }
        for (int i = 0; i < looklike_crowds_size; ++i) {
            kaiwu::kaiwu4nad::UserProfile* kaiwu_looklike_item;
            if (g_switches_on(add_new_intent) && td._is_req_intent) {
                kaiwu_looklike_item = &(intent_ctx->_looklike_crowds[i]);
            } else {
                kaiwu_looklike_item = &(kaiwu_ctx->_looklike_crowds[i]);
            }
            //目前feedbs只使用开物looklike_crowds中的tag_id字段，对应feedbs中为id字段
            //其余字段暂时不用
            if (g_switches_on(looklike_merge_strategy) && kaiwu_looklike_item->has_tag_id()){
                // find same crowds
                {
                    // merge kaiwu looklike
                    feed::LooklikeInfo * feedbs_looklike_item = feed_info->add_looklike_crowds();
                    feedbs_looklike_item->set_id(kaiwu_looklike_item->tag_id());
                    feedbs_looklike_item->set_source(OtpaSourceType(USER_UPLOAD_KAIWU_ONLY));
                    CDEBUG_LOG("looklike merge strategy kaiwu only id=[%lu], source=[%u]",
                              feedbs_looklike_item->id(), feedbs_looklike_item->source());
                }
                continue;
            } else {
                for (int switch_i = 0; switch_i < otpa_config->otpa_switch_conf_size(); switch_i++){
                    if (kaiwu_looklike_item->has_source() &&
                        kaiwu_looklike_item->source()  == otpa_config->otpa_switch_conf(switch_i).replaced_type()){
                        CDEBUG_LOG("skip kaiwu looklike info idx[%d] which is replace by otpa", i);
                        continue;
                    }
                }
            }
            if (kaiwu_looklike_item->has_tag_id()) {
                feed::LooklikeInfo * feedbs_looklike_item = feed_info->add_looklike_crowds();
                feedbs_looklike_item->set_id(kaiwu_looklike_item->tag_id());
                CDEBUG_LOG("feedbs_req insert looklike info idx[%d], id = [%lu]",
                        i, feedbs_looklike_item->id());

                if (kaiwu_looklike_item->has_source()) {
                    feedbs_looklike_item->set_source(kaiwu_looklike_item->source());
                    CDEBUG_LOG("feedbs_req insert looklike info idx[%d], source = [%u]",
                            i, feedbs_looklike_item->source());
                }
            }
        }
    }

    if (g_switches_on(enable_yifang_crowdid_debug_log)) {
        CDEBUG_LOG("yifang_crowdid debug begin...");
        std::set<int64_t> looklike_crowdids;
        for (int i = 0; i < feed_info->looklike_crowds().size(); i++){
            looklike_crowdids.insert(feed_info->looklike_crowds(i).id());
        }
        bool _yifang_insert_success = true;
        for (int i = 0; i < td.yifang_crowdid_list.size(); i++){
            if (looklike_crowdids.find(td.yifang_crowdid_list[i]) == looklike_crowdids.end()){
                _yifang_insert_success = false;
                break;
            }
        }
        if (td.yifang_crowdid_list.size() == 0){
            CDEBUG_LOG("yifang crowdids res is empty");
        } else if (_yifang_insert_success){
            CDEBUG_LOG("yifang crowdids xbox insert success...");
        } else {
            CDEBUG_LOG("yifang crowdids xbox insert fail...");
        }
    }
    // add openscreen paras
    if(g_switches_on(enable_parse_openscreen_info) && td.aspreq_data.is_openscreen_src) {
        for (size_t i = 0; i < td.aspreq_data.openscreen_material_list.size(); i++) {
            const std::string& material_id = td.aspreq_data.openscreen_material_list[i];
            if (!material_id.empty()) {
                feed_info->add_material_id(material_id.c_str());
                CDEBUG_LOG("add openscreen material_id [%s] to feed_info", material_id.c_str());
            }                                              
        }
    }
    // ori_querys
    //7天和8小时搜索query，拼接在一起，传给bs
    if (g_switches_on(user_search_info)) {
        std::vector<std::string> seven_days_query_list;
        std::vector<std::string> eight_hours_query_list;

        if (g_switches_on(enable_befor_minning_original_query_to_proxy)) {
            feed_info->set_befor_minning_original_query(td.aspreq_data.befor_minning_original_query);
            CDEBUG_LOG("add befor_minning_original_query[%s] to user_info", td.aspreq_data.befor_minning_original_query);
        }

        // 用户实时applist&os组合信息, 抽取下发至adplus.
        if (g_switches_on(user_realtime_applist)) {
            uint32_t src_id = td.aspreq_data.src_id[0];
            const std::string &user_realtime_applist_srcids = PD()->global_params_conf->user_realtime_applist_srcids();
            if (is_src_in_config(user_realtime_applist_srcids, src_id)) {
                if (td.aspreq_data.os_id == MOB_OS_ID_ANDROID || td.aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                    //分bes level拆分applist
                    const feed::feedas::new_dict::z::BesLevelActApplist::V* res_ptr = NULL;
                    if (g_switches_on(enable_bes_level_applist) &&
                            (res_ptr = BesLevelActApplist::seek(td.aspreq_data.bes_stra.bes_level)) != NULL) {
                        CDEBUG_LOG("bes level[%u] add ori_querys", td.aspreq_data.bes_stra.bes_level);
                        int bes_level_applist_size = res_ptr->applist_size();
                        for (int i=0; i < bes_level_applist_size; ++i) {
                            // applist为app_bit + app_type(1为拉活 0为拉新)
                            uint32_t appbit = res_ptr->applist(i).app_bit();
                            bool app_type = res_ptr->applist(i).app_type();
                            uint32_t appbit_index = appbit >> REALTIME_APP_IAD_ID_POS_SHIFT;
                            if (appbit_index < td.aspreq_data.iad_ex_list.size()) {
                                // 检查标识位是否有效
                                if ((td.aspreq_data.iad_ex_list[appbit_index] & 1ul) == 0) {
                                    continue;
                                } else {
                                    uint32_t bit_idx = appbit & REALTIME_APP_IAD_ID_POS_MASK;
                                    std::string appbit_status = std::to_string(appbit);
                                    bool is_app_install = (td.aspreq_data.iad_ex_list[appbit_index] & 1ul << bit_idx) > 0;
                                    if (is_app_install && app_type) {
                                        appbit_status = appbit_status + "_Y";
                                    } else if (!is_app_install && !app_type) {
                                        appbit_status = appbit_status + "_N";
                                    } else {
                                        continue;
                                    }
                                    if (td.aspreq_data.os_id == MOB_OS_ID_ANDROID) {
                                        appbit_status = appbit_status + "_A";
                                        feed_info->add_ori_querys(appbit_status.c_str());
                                        CDEBUG_LOG("add appbit_status[%s] to ori_querys", appbit_status.c_str());
                                    } else if (td.aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                                        appbit_status = appbit_status + "_I";
                                        feed_info->add_ori_querys(appbit_status.c_str());
                                        CDEBUG_LOG("add appbit_status[%s] to ori_querys", appbit_status.c_str());
                                    }
                                }
                            }
                        }
                    } else {
                        const std::string &user_realtime_applist_list = PD()->global_params_conf->user_realtime_applist_list();
                        std::vector<uint32_t> appbit_conf_list;
                        parse_string_into_int_vector(user_realtime_applist_list, appbit_conf_list);
                        feed::HierarchyTriggerSignals applist_hierarchy_signals_item_android;
                        feed::HierarchyTriggerSignals applist_hierarchy_signals_item_ios;


                        for (uint32_t index = 0; index < appbit_conf_list.size(); ++index) {
                            uint32_t appbit = appbit_conf_list[index];
                            uint32_t appbit_index = appbit >> REALTIME_APP_IAD_ID_POS_SHIFT;
                            if (appbit_index < td.aspreq_data.iad_ex_list.size()) {
                                // 检查标识位是否有效
                                if (td.aspreq_data.iad_ex_list[appbit_index] & 1ul == 0) {
                                    continue;
                                } else {
                                    uint32_t bit_idx = appbit & REALTIME_APP_IAD_ID_POS_MASK;
                                    std::string appbit_status = std::to_string(appbit);
                                    if (td.aspreq_data.iad_ex_list[appbit_index] & 1ul << bit_idx) {
                                        appbit_status = appbit_status + "_Y";
                                    } else {
                                        appbit_status = appbit_status + "_N";
                                    }
                                    if (td.aspreq_data.os_id == MOB_OS_ID_ANDROID) {
                                        appbit_status = appbit_status + "_A";
                                        feed_info->add_ori_querys(appbit_status.c_str());
                                        CDEBUG_LOG("add appbit_status[%s] to ori_querys from feedas", appbit_status.c_str());
                                        if (g_switches_on(enable_hierarchy_applist)){
                                            applist_hierarchy_signals_item_android.set_signal_type("applist_android");
                                            applist_hierarchy_signals_item_android.add_signals(appbit_status);
                                        }
                                    } else if (td.aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                                        appbit_status = appbit_status + "_I";
                                        feed_info->add_ori_querys(appbit_status.c_str());
                                        CDEBUG_LOG("add appbit_status[%s] to ori_querys from feedas", appbit_status.c_str());
                                        if (g_switches_on(enable_hierarchy_applist)){
                                            applist_hierarchy_signals_item_ios.set_signal_type("applist_iphone");
                                            applist_hierarchy_signals_item_ios.add_signals(appbit_status);
                                        }
                                    }
                                }
                            }
                        }
                        if (g_switches_on(enable_hierarchy_applist)){
                            if (applist_hierarchy_signals_item_android.signals().size()>0){
                                td._hierarchy_trigger_signals.emplace_back(std::move(applist_hierarchy_signals_item_android));
                            }
                            if (applist_hierarchy_signals_item_ios.signals().size()>0){
                                td._hierarchy_trigger_signals.emplace_back(std::move(applist_hierarchy_signals_item_ios));
                            }
                        }
                    }
                }
            }
        }
        if (td.aspreq_data.is_xiaochengxu_have_original_query) {
            feed_info->add_ori_querys(td.aspreq_data.befor_minning_original_query);
            CDEBUG_LOG("xiaochengxu req add original_query[%s] to user_info", td.aspreq_data.befor_minning_original_query);
        }

        if ((td.aspreq_data.is_tieba_have_original_query) && g_switches_on(tb_user_search_info)) {
            feed_info->add_ori_querys(td.aspreq_data.befor_minning_original_query);
            CDEBUG_LOG("tieba req add original_query[%s] to user_info", td.aspreq_data.befor_minning_original_query);
        }
        if ((td.aspreq_data.is_noval_profile) && g_switches_on(enable_noval_forum_info)) {
            feed_info->add_ori_querys(td.aspreq_data.content_title);
            feed_info->add_ori_querys(td.aspreq_data.news_category);
            feed_info->add_ori_querys(td.aspreq_data.news_sub_category);
            CDEBUG_LOG("noval req add noval_title[%s], noval_dir[%s], noval_sec_dir[%s] to user_info", 
                    td.aspreq_data.content_title, td.aspreq_data.news_category, td.aspreq_data.news_sub_category);
        }
        if ((td.aspreq_data.is_noval_profile) && g_switches_on(enable_noval_id_info)) {
            feed_info->add_ori_querys(std::to_string(td.aspreq_data.article_id).c_str());
            feed_info->add_ori_querys(std::to_string(td.aspreq_data.author_id).c_str());
            CDEBUG_LOG("noval req add article_id[%s], author_id[%s] to user_info", std::to_string(td.aspreq_data.article_id).c_str(), std::to_string(td.aspreq_data.author_id).c_str());
            CDEBUG_LOG("noval req add article_id[%s], author_id[%s] to user_info", std::to_string(td.aspreq_data.article_id).c_str(), std::to_string(td.aspreq_data.author_id).c_str());
        }

	//bes query
	if ((g_switches_on(enable_parse_fc_query) || g_switches_on(enable_parse_fc_query_in_lite_intentservice)) && g_switches_on(enable_bes_wise_query_list)) {
            CDEBUG_LOG("entry bes query");

    	    int bes_query_src_id = td.aspreq_data.src_id[0];

            const std::string& query2ad_srcids = PD()->global_params_conf->bes_query2ad_adplus_srcids();
	    const SrcInfoDesc* bes_query_src_info = PD()->get_src_info_conf(bes_query_src_id);
	    if (is_src_in_config(query2ad_srcids, bes_query_src_id) && bes_query_src_info != NULL) {
	    	 uint32_t wise_query_list_limit_to_adplus = bes_query_src_info->src_params().wise_query_list_to_adplus_limit();
		 CDEBUG_LOG("wise_query_list_to_adplus_limit [%u] of srcid [%u]", wise_query_list_limit_to_adplus, bes_query_src_id);

		 auto& wise_query_list = td.bes_wise_query_list;
		 CDEBUG_LOG("bes feed_info ori_querys size1[%u]", feed_info->ori_querys().size());
		 std::map<string, int> bes_ori_query_list;
		 for (uint32_t i = 0; i < feed_info->ori_querys().size(); i++) {
		     bes_ori_query_list[feed_info->ori_querys(i)] = 1;
		     CDEBUG_LOG("bes ori_query i[%u], query[%s]",i ,feed_info->ori_querys(i).c_str());
		 }
		 for (uint32_t i = 0; i < wise_query_list.size()
		 	&& i < wise_query_list_limit_to_adplus; i++) {
		     if (bes_ori_query_list.find(wise_query_list[i].c_str())
		 	    != bes_ori_query_list.end()) {
		 	CDEBUG_LOG("bes ori_querys has query[%s] already.",
		 		wise_query_list[i].c_str());
		 	continue;
		     }
		     feed_info->add_ori_querys(wise_query_list[i].c_str());
		     bes_ori_query_list[wise_query_list[i].c_str()] = 1;
		     CDEBUG_LOG("add bes fc query i:%d query:%s", i,
		 	    wise_query_list[i].c_str());
		 }
		 CDEBUG_LOG("bes feed_info ori_querys size2[%u]", feed_info->ori_querys().size());
	    }
        }

        // for bes novel
        if ((td.aspreq_data.is_bes_novel_profile) && g_switches_on(enable_bes_novel_forum_info)) {
            if (td.aspreq_data.bes_arti_title[0] != '\0') {
                feed_info->add_ori_querys(td.aspreq_data.bes_arti_title);
                CDEBUG_LOG("bes novel req add novel_title[%s] to user_info", td.aspreq_data.bes_arti_title);
            } else {
                CDEBUG_LOG("bes novel req novel_title is empty");
            }

            std::string arti_category(td.aspreq_data.bes_arti_category);
            std::vector<std::string> arti_category_vector;
            if (parse_string_into_string_vector(arti_category, arti_category_vector) && arti_category_vector.size() <= 2) {
                for (int i = 0; i < arti_category_vector.size(); ++i) {
                    feed_info->add_ori_querys(arti_category_vector[i].c_str());
                    CDEBUG_LOG("bes novel req add novel_arti_category[%s] to user_info", arti_category_vector[i].c_str());
                }
            } else {
                CDEBUG_LOG("bes novel req add info to user_info, split arti_category[%s] to vector failed", td.aspreq_data.bes_arti_category);
            }
        }

        if ((td.aspreq_data.is_bes_novel_profile) && g_switches_on(enable_bes_novel_id_info)) {
            if (td.aspreq_data.bes_arti_id[0] != '\0') {
                feed_info->add_ori_querys(td.aspreq_data.bes_arti_id);
                CDEBUG_LOG("novel req add article_id[%s] to user_info", td.aspreq_data.bes_arti_id);
            } else {
                CDEBUG_LOG("bes novel req article_id is empty");
            }
        }
        if ((td.aspreq_data.is_pc_raw_data_item) && g_switches_on(enable_dmp_raw_data_list_parse)) {
            std::string ori_raw_datas1 = td.aspreq_data.tieba_info.forum_dir;
            std::string ori_raw_datas2 = td.aspreq_data.tieba_info.forum_second_dir;
            std::string ori_raw_datas3 = td.aspreq_data.tieba_info.forum_name;
            std::string ori_raw_datas = ori_raw_datas1 + ori_raw_datas2 + ori_raw_datas3;
            std::vector<std::string> tmp_raw_data_list;
            int err = str_to_str_array(ori_raw_datas, '%', tmp_raw_data_list);
            if (err == -1) {
                CDEBUG_LOG("str_to_str_array failed");
            } else {
                for (uint32_t idx = 0; idx < tmp_raw_data_list.size(); idx++) {
                    feed_info->add_ori_querys(tmp_raw_data_list[idx].c_str());
                    CDEBUG_LOG("dmp raw_data_list[%d] to data item[%s]", idx, tmp_raw_data_list[idx].c_str());
                }
                CDEBUG_LOG("dmp raw_data_list[%s] to feed_info", ori_raw_datas.c_str());
            }
        }

        if (g_switches_on(enable_aiqiyi_tag_parse) && td.aspreq_data.is_video_aiqiyi) {
            std::string all_tag = td.aspreq_data.tieba_info.forum_name;
            std::vector<std::string> tmp_tag_list;
            int err = str_to_str_array(all_tag, '&', tmp_tag_list);
            if (err != -1) {
                for (uint32_t idx = 0; idx < tmp_tag_list.size(); idx++) {
                    std::vector<std::string> tag_weight;
                    int err_tag = str_to_str_array(tmp_tag_list[idx], ':', tag_weight);
                    if (err_tag != -1 && tag_weight.size() == 2) {
                        feed_info->add_ori_querys(tag_weight[0].c_str());
                        CDEBUG_LOG("dmp aiqiyi tag idx[%d] to data[%s]", idx, tag_weight[0].c_str());
                    }
                }
            }
            if (g_switches_on(enable_aiqiyi_video_tag)) {
                std::string all_tag = td.aspreq_data.tieba_info.forum_dir;
                std::vector<std::string> tmp_tag_list;
                int err = str_to_str_array(all_tag, '&', tmp_tag_list);
                if (err != -1) {
                    for (uint32_t idx = 0; idx < tmp_tag_list.size(); idx++) {
                        feed_info->add_ori_querys(tmp_tag_list[idx].c_str());
                        CDEBUG_LOG("aqiyi video tag idx[%d] to data[%s]", idx, tmp_tag_list[idx].c_str());
                    }
                }
            }
        }

        if (g_switches_on(enable_add_befor_query) && (td.aspreq_data.is_recommendforu_have_original_query)) {
            feed_info->add_ori_querys(td.aspreq_data.befor_minning_original_query);
            CDEBUG_LOG("add befor_query[%s] to user_info", td.aspreq_data.befor_minning_original_query);
        }
        if (g_switches_on(enable_check_is_recommendforu_have_original_query) && (td.aspreq_data.is_recommendforu_have_original_query)) {
            CDEBUG_LOG("recommendforu req add befor_minning_original_query[%s] to user_info", td.aspreq_data.befor_minning_original_query);
        } else {
            //7天搜索query
            seven_days_query_list = upin_ctx->get_history_search_query();
            for (int i = 0; i < seven_days_query_list.size(); ++i) {
                feed_info->add_ori_querys(seven_days_query_list[i].c_str());
                CDEBUG_LOG("seven_day_query i:%d query:%s", i, seven_days_query_list[i].c_str());
            }
        }

        if ((td.aspreq_data.is_translate_tag) && g_switches_on(enable_ns_to_adplus)) {
            feed_info->add_ori_querys(td.aspreq_data.tieba_info.forum_dir);
            CDEBUG_LOG("translate tag[%s] to feed_info", td.aspreq_data.tieba_info.forum_dir);
            CDEBUG_LOG("translate tag[%s] to feed_info", td.aspreq_data.tieba_info.forum_dir);
        }

        if ((td.aspreq_data.is_zhidao_page_ori_query) && g_switches_on(enable_ns_to_adplus)) {
            feed_info->add_ori_querys(td.aspreq_data.tieba_info.forum_dir);
            feed_info->add_ori_querys(td.aspreq_data.tieba_info.forum_second_dir);
            feed_info->add_ori_querys(td.aspreq_data.tieba_info.thread_title);
            feed_info->add_ori_querys(td.aspreq_data.tieba_info.forum_id);
            feed_info->add_ori_querys(td.aspreq_data.tieba_info.forum_name);
            CDEBUG_LOG("zhidao page_trade1[%s], page_trade2[%s], pre_query[%s], tag[%s], keyword[%s] to feed_info", td.aspreq_data.tieba_info.forum_dir, td.aspreq_data.tieba_info.forum_second_dir, td.aspreq_data.tieba_info.thread_title, td.aspreq_data.tieba_info.forum_id, td.aspreq_data.tieba_info.forum_name);
            CDEBUG_LOG("zhidao page_trade1[%s], page_trade2[%s], pre_query[%s], tag[%s], keyword[%s] to feed_info", td.aspreq_data.tieba_info.forum_dir, td.aspreq_data.tieba_info.forum_second_dir, td.aspreq_data.tieba_info.thread_title, td.aspreq_data.tieba_info.forum_id, td.aspreq_data.tieba_info.forum_name);
        }

        // 解析小说标题/类目信息
        // std::string noval_category = td.aspreq_data.tieba_info.forum_name;
        // std::string noval_title = td.aspreq_data.tieba_info.thread_title;
        if(g_switches_on(enable_parse_bes_noval_title)){
            const std::string& noval_title = td.aspreq_data.bes_arti_title;
            CDEBUG_LOG("noval title c_str is [%s]", noval_title.c_str());
            if(!noval_title.empty()){
                feed::HierarchyTriggerSignals noval_hierarchy_signals_title;
                noval_hierarchy_signals_title.set_signal_type("noval_title_signal");
                noval_hierarchy_signals_title.add_signals(noval_title);
                if (noval_hierarchy_signals_title.signals().size() > 0){
                    td._hierarchy_trigger_signals.emplace_back(std::move(noval_hierarchy_signals_title));
                    CDEBUG_LOG("add noval_title[%s] from feedas", noval_title.c_str());
                }
            }
        }
        
        if(g_switches_on(enable_parse_bes_noval_category)){
            // 二级类目
            const std::string& noval_category = td.aspreq_data.bes_arti_label;
            // CDEBUG_LOG("noval cate c_str is [%s]", noval_category.c_str());
            if(!noval_category.empty()){
                feed::HierarchyTriggerSignals noval_hierarchy_signals_category;
                CDEBUG_LOG("noval cate c_str is [%s]", noval_category.c_str());
                noval_hierarchy_signals_category.set_signal_type("noval_second_cate_signal");
                std::string cur_cate = "";
                for(auto &ch:noval_category){
                    if(ch==','){
                        noval_hierarchy_signals_category.add_signals(cur_cate);
                        cur_cate = "";
                    }
                    else cur_cate += ch;
                }
                noval_hierarchy_signals_category.add_signals(cur_cate);
                CDEBUG_LOG("add noval_second_cate[%s] from feedas", cur_cate.c_str());
                if (noval_hierarchy_signals_category.signals().size() > 0){
                    td._hierarchy_trigger_signals.emplace_back(std::move(noval_hierarchy_signals_category));
                }
            }

            // 一级类目
            const std::string& noval_first_category = td.aspreq_data.bes_arti_category;
            CDEBUG_LOG("noval first cate c_str is [%s]", noval_first_category.c_str());
            if(!noval_first_category.empty()){
                feed::HierarchyTriggerSignals noval_hierarchy_signals_first_category;
                CDEBUG_LOG("noval first cate c_str is [%s]", noval_first_category.c_str());
                noval_hierarchy_signals_first_category.set_signal_type("noval_first_cate_signal");
                std::string cur_cate = "";
                for(auto &ch:noval_first_category){
                    if(ch==','){
                        noval_hierarchy_signals_first_category.add_signals(cur_cate);
                        cur_cate = "";
                    }
                    else cur_cate += ch;
                }
                noval_hierarchy_signals_first_category.add_signals(cur_cate);
                CDEBUG_LOG("add noval_first_cate[%s] from feedas", cur_cate.c_str());
                if (noval_hierarchy_signals_first_category.signals().size() > 0){
                    td._hierarchy_trigger_signals.emplace_back(std::move(noval_hierarchy_signals_first_category));
                }
            }
        }

        if (g_switches_on(send_ei_query_to_bs) && td.aspreq_data.is_bes_ei_query) {
            std::string ei_query = td.aspreq_data.tieba_info.forum_dir;
            ei_query.append(td.aspreq_data.tieba_info.forum_second_dir);
            ei_query.append(td.aspreq_data.tieba_info.forum_name);
            std::vector<std::string> ei_query_list;
            int err = str_to_str_array(ei_query, '_', ei_query_list);
            if (err == -1) {
                CDEBUG_LOG("str_to_str_array failed");
            } else {
                for (uint32_t idx = 0; idx < ei_query_list.size(); idx++) {
                    feed_info->add_ori_querys(ei_query_list[idx].c_str());
                    CDEBUG_LOG("ei_query_list[%d] ei_query:[%s]", idx, ei_query_list[idx].c_str());
                }
                CDEBUG_LOG("add_ori_querys. [%s]", ei_query.c_str());
            }
        }

        if ((td.aspreq_data.is_noval_profile) && g_switches_on(enable_nov_chapter_title)) {
            feed_info->add_ori_querys(td.aspreq_data.chapter_info.chapter_title);
            CDEBUG_LOG("nov chapter title[%s] to feed_info", td.aspreq_data.chapter_info.chapter_title);
        }

        if (g_switches_on(eureka_search_keyword_add_30_day)) {
            CDEBUG_LOG("entry eureka_search_keyword_add_30_day");
            if (intent_ctx != NULL) {
                uint32_t enreka_search_keyword_max =
                    PD()->global_params_conf->enreka_search_keyword_max();
                CDEBUG_LOG("eureka feed_info ori_querys size1[%u]", feed_info->ori_querys().size());
                std::map<string, int> ori_query_list;
                for (uint32_t i = 0; i < feed_info->ori_querys().size(); i++) {
                    ori_query_list[feed_info->ori_querys(i)] = 1;
                    CDEBUG_LOG("ori_query i[%u], query[%s]",i ,feed_info->ori_querys(i).c_str());
                }
                for (uint32_t i = 0; i < intent_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list.size()
                        && feed_info->ori_querys().size() < enreka_search_keyword_max; i++) {
                    if (ori_query_list.find(
                                intent_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list[i].query)
                            != ori_query_list.end()) {
                        CDEBUG_LOG("ori_querys has query[%s] already.",
                                intent_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list[i].query);
                        continue;
                    }
                    feed_info->add_ori_querys(
                            intent_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list[i].query);
                    ori_query_list[intent_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list[i].query] = 1;
                    CDEBUG_LOG("30_day_query i:%d query:%s", i,
                            intent_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list[i].query);
                }
                CDEBUG_LOG("eureka feed_info ori_querys size2[%u]", feed_info->ori_querys().size());
            }
            CDEBUG_LOG("exit eureka_search_keyword_add_30_day");
        }
        
        if (td._is_dssm_query_valid) {
            CDEBUG_LOG("dssm_query_res enable");
            feed::predictor::api::ResQuality dssm_query_res = td.get_dssm_query_res();

            bsl::string& notice_log = td.notice_log_buffer;
            const std::string& ori_query = td.aspreq_data.befor_minning_original_query;
            notice_log.appendf("ori_query=%s ", ori_query.c_str());
            std::string vec_str("");
            td.dssm_query_res_size = dssm_query_res.weight_items_size();
            CDEBUG_LOG("dssm_query_res vector size[%d]", dssm_query_res.weight_items_size());
            for (int i = 0; i < dssm_query_res.weight_items_size(); i++) {
                vec_str = vec_str + "," + to_string(dssm_query_res.weight_items(i));
                feed_info->add_dssm_query_vec(dssm_query_res.weight_items(i)); 
            }
            
        }

        if (g_switches_on(enable_last_clk_push) && td.aspreq_data.content_title[0] != '\0') {
            feed_info->add_ori_titles(td.aspreq_data.content_title);
            CDEBUG_LOG("last_clk_new_title[%s] in ori_title", td.aspreq_data.content_title);
            if (g_switches_on(enable_news_titles)) {
                feed_info->add_news_titles(td.aspreq_data.content_title);
                CDEBUG_LOG("last_clk_new_title[%s] in news_titles", td.aspreq_data.content_title);
            }
        }
        if (g_switches_on(enable_last_clk_push) && td.aspreq_data.video_title[0] != '\0') {
            feed_info->add_ori_titles(td.aspreq_data.video_title);
            CDEBUG_LOG("last_clk_video_titles[%s] in ori_title", td.aspreq_data.video_title);
        }

        if (g_switches_on(enable_realtime_ad) && g_switches_on(enable_uc_clk_unitid) && td.clk_unitid_set.size() > 0) { 
            for (std::set<std::string>::iterator it = td.clk_unitid_set.begin(); it != td.clk_unitid_set.end(); it++) {
                feed_info->add_ori_titles((*it).c_str());
                CDEBUG_LOG("realtime clk_unitid[%s] from usercenter in ori_titles", (*it).c_str());
                if (g_switches_on(enable_ad_titles)) {
                    feed_info->add_ad_titles((*it).c_str());
                    CDEBUG_LOG("realtime clk_unitid[%s] from usercenter in ad_titles", (*it).c_str());
                }
            }    
        }

        if (g_switches_on(user_history_click) && td.user_history_click_unitid_set.size() > 0) {
            for (std::set<std::string>::iterator it = td.user_history_click_unitid_set.begin(); it != td.user_history_click_unitid_set.end(); ++it) {
                feed_info->add_ori_titles((*it).c_str());
                CDEBUG_LOG("add user_history_click_unitid[%s] to ori_titles from feedas", (*it).c_str());
            }
        }

        // tieba context info use ori_titles 
        if (!(g_switches_on(after_read_pv_to_revelent_call) && td.aspreq_data.high_quality_async_pv_level == 2) && g_switches_on(enable_parse_tiebainfo)) {
            if (g_switches_on(send_forum_name_to_bs)) {
                if (td.aspreq_data.tieba_info.forum_name[0] != '\0') {
                    feed_info->add_ori_titles(td.aspreq_data.tieba_info.forum_name);
                    CDEBUG_LOG("adplus add tieba forum name [%s]", td.aspreq_data.tieba_info.forum_name);
                }
            }
            if (td.aspreq_data.tieba_info.thread_title[0] != '\0') {
                feed_info->add_ori_titles(td.aspreq_data.tieba_info.thread_title);
                CDEBUG_LOG("adplus add tieba thread title [%s]", td.aspreq_data.tieba_info.thread_title);
            }
            for (size_t i = 0; i < td.aspreq_data.tieba_context_title.size(); i++) {
                const std::string& context_title = td.aspreq_data.tieba_context_title[i];
                if (!context_title.empty()) {
                    feed_info->add_ori_titles(context_title.c_str());
                    CDEBUG_LOG("adplus add tieba context title [%s]", context_title.c_str());
                }                                              
            }
            for (size_t i = 0; i < td.aspreq_data.tieba_context_tid.size(); i++) {
                const std::string& context_tid = td.aspreq_data.tieba_context_tid[i];
                if (!context_tid.empty()) {
                    feed_info->add_ori_titles(context_tid.c_str());
                    CDEBUG_LOG("adplus add tieba context tid [%s]", context_tid.c_str());
                }
            }
        }

        if (g_switches_on(enable_media_ori_query)) {
            feed_info->add_ori_querys(td.aspreq_data.original_query);
            feed_info->add_ori_querys(td.aspreq_data.befor_minning_original_query);
            CDEBUG_LOG("adplus query: original_query[%s], befor_minning_original_query[%s]",
                            td.aspreq_data.original_query, td.aspreq_data.befor_minning_original_query);
        }
    }

    td.ori_querys_size = feed_info->ori_querys().size();
    td.ori_titles_size = feed_info->ori_titles().size();
    td.ad_titles_size = feed_info->ad_titles().size();
    td.news_titles_size = feed_info->news_titles().size();

    const SrcInfoDesc* src_info = PD()->get_src_info_conf(TD(q_ctx).aspreq_data.src_id[0]);
    CHECK_WARNING_RETURN_REMIX(src_info != NULL);

    // feed用户长期信号
    if (g_switches_on(enable_long_wise_query)) {
        // add realtime wise query
        uint32_t long_wise_query_limit = PD()->global_params_conf->long_wise_query_limit();
        uint32_t realtime_query_num_limit = PD()->global_params_conf->realtime_query_num_limit();
        uint64_t realtime_wise_query_interval = PD()->global_params_conf->realtime_wise_query_interval();
        uint64_t cur_time = time(NULL);
        if (FLAGS_bda_test) { cur_time = 1618113600; }
        for (uint32_t i = 0; i < intent_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list.size(); ++i) {
            if ((feed_info->long_wise_query_list().size() >= long_wise_query_limit) || 
                    (feed_info->long_wise_query_list().size() >= realtime_query_num_limit)) {
                CDEBUG_LOG("long_wise_query_list size[%u] has reach limit:%u or %u.", feed_info->long_wise_query_list().size(),
                    realtime_query_num_limit, long_wise_query_limit);
                break;
            }
            const auto& curr_wise_query = intent_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list[i].query;
            uint64_t wise_query_timestamp = intent_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list[i].timestamp;
            int64_t time_delta = cur_time - wise_query_timestamp;
            if (time_delta > realtime_wise_query_interval) {
                CDEBUG_LOG("add wise_query[%s] timestamp[%u] fail for : realtime_wise_query_interval[%u]", curr_wise_query, 
                    wise_query_timestamp, realtime_wise_query_interval);
                continue;
            }
            if (std::find(feed_info->long_wise_query_list().begin(), feed_info->long_wise_query_list().end(), 
                    curr_wise_query) != feed_info->long_wise_query_list().end()) {
                CDEBUG_LOG("long_wise_query_list has query[%s] already.", curr_wise_query);
                continue;
            }
            feed_info->add_long_wise_query_list(intent_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list[i].query);
            CDEBUG_LOG("feed_info add realtime_query[%s]", intent_ctx->_kaiwu_attr.kaiwu_30day_wise_query_list[i].query);
        }
        // add long wise query
        std::vector<std::pair<std::string, uint32_t>> long_wise_query_list = td._long_wise_query_list;
        for (std::vector<std::pair<std::string, uint32_t>>::iterator it = long_wise_query_list.begin();
                it != long_wise_query_list.end(); ++it) {
            std::string long_wise_query = it->first;
            uint32_t score = it->second;
            if (feed_info->long_wise_query_list().size() >= long_wise_query_limit) {
                CDEBUG_LOG("long_wise_query_list size[%u] has reach limit:%u.", feed_info->long_wise_query_list().size(),
                    long_wise_query_limit);
                break;
            }
            if (std::find(feed_info->long_wise_query_list().begin(), feed_info->long_wise_query_list().end(), 
                    long_wise_query) != feed_info->long_wise_query_list().end()) {
                CDEBUG_LOG("long_wise_query_list has query[%s] already.", long_wise_query);
                continue;
            }
            feed_info->add_long_wise_query_list(long_wise_query);
            CDEBUG_LOG("feed_info add long_wise_query[%s]", long_wise_query.c_str());
        }
    }

    if (g_switches_on(enable_long_feed_ad_eplay)) {
        uint32_t long_feed_ad_eplay_limit = PD()->global_params_conf->long_feed_ad_eplay_limit();
        uint32_t long_feed_ad_eplay_min_playtime = PD()->global_params_conf->long_feed_ad_eplay_min_playtime();
        uint32_t long_reed_ad_epaly_min_paly_ratio = PD()->global_params_conf->long_reed_ad_epaly_min_paly_ratio();
        if (src_info->src_params().has_long_realtime_eplay_ad_cmatch_list()
                && src_info->src_params().long_realtime_eplay_ad_cmatch_list() != "") {
            const std::string& long_realtime_eplay_ad_cmatch_whitelist = src_info->src_params().long_realtime_eplay_ad_cmatch_list();
            std::set<uint32_t> eplay_ad_cmatch_whitelist_set;
            if (!parse_string_into_uint_set(long_realtime_eplay_ad_cmatch_whitelist, eplay_ad_cmatch_whitelist_set)) {
                CWARNING_LOG("parse_string_into_uint_set failed, long_realtime_eplay_ad_cmatch_whitelist[%s]", 
                    long_realtime_eplay_ad_cmatch_whitelist.c_str());
                return REMIX_ERROR;
            }
            for (uint32_t i = 0; i < td._realtime_ad_list.size(); ++i) {
                if (feed_info->long_feed_ad_eplay_list().size() >= long_feed_ad_eplay_limit) {
                    CDEBUG_LOG("long_feed_ad_eplay_list size[%u] has reach limit:%u.", feed_info->long_feed_ad_eplay_list().size(),
                        long_feed_ad_eplay_limit);
                    break;
                }
                const auto& realtime_ad = td._realtime_ad_list[i];
                if (eplay_ad_cmatch_whitelist_set.count(realtime_ad.cmatch) == 0) {
                    CDEBUG_LOG("cmatch[%u] not in long_realtime_eplay_ad_cmatch_whitelist.", realtime_ad.cmatch);
                    continue;
                }
                if (!realtime_ad.is_eplay) {
                    continue;
                }
                if (realtime_ad.video_time == 0) {
                    CWARNING_LOG("eplay ad[%lu] video_time is 0!", realtime_ad.unitid);
                    continue;
                }
                uint32_t eplay_ad_play_ratio = realtime_ad.play_time * 100 / realtime_ad.video_time ;
                if (realtime_ad.play_time < long_feed_ad_eplay_min_playtime || eplay_ad_play_ratio < long_reed_ad_epaly_min_paly_ratio) {
                    CDEBUG_LOG("realtime_eplay_ad[%lu] been filtered playtime[%u] min_playtime[%u] play_ratio[%u] min_play_ratio[%u].", 
                        realtime_ad.unitid, realtime_ad.play_time, long_feed_ad_eplay_min_playtime, eplay_ad_play_ratio, long_reed_ad_epaly_min_paly_ratio);
                    continue;
                }
                if (std::find(feed_info->long_feed_ad_eplay_list().begin(), feed_info->long_feed_ad_eplay_list().end(), 
                        realtime_ad.unitid) != feed_info->long_feed_ad_eplay_list().end()) {
                    CDEBUG_LOG("long_feed_ad_eplay_list has unitid[%lu] already.", realtime_ad.unitid);
                    continue;
                }
                feed_info->add_long_feed_ad_eplay_list(realtime_ad.unitid);
                CDEBUG_LOG("feed_info add realtime_eplay_ad[%lu]", realtime_ad.unitid);
            }
        }
        std::vector<std::pair<uint64_t, uint32_t>> long_feed_ad_eplay_list = td._long_feed_ad_eplay_list;
        for (std::vector<std::pair<uint64_t, uint32_t>>::iterator it = long_feed_ad_eplay_list.begin();
                it != long_feed_ad_eplay_list.end(); ++it) {
            uint64_t unitid = it->first;
            uint32_t score = it->second;
            if (feed_info->long_feed_ad_eplay_list().size() >= long_feed_ad_eplay_limit) {
                CDEBUG_LOG("long_feed_ad_eplay_list size[%u] has reach limit:%u.", feed_info->long_feed_ad_eplay_list().size(),
                    long_feed_ad_eplay_limit);
                break;
            }
            if (std::find(feed_info->long_feed_ad_eplay_list().begin(), feed_info->long_feed_ad_eplay_list().end(), 
                    unitid) != feed_info->long_feed_ad_eplay_list().end()) {
                CDEBUG_LOG("long_feed_ad_eplay_list has unitid[%lu] already.", unitid);
                continue;
            }
            feed_info->add_long_feed_ad_eplay_list(unitid);
            CDEBUG_LOG("feed_info add long_feed_ad_eplay[%lu]", unitid);
        }
    }

    // feedannq_res
    if (td.is_feedannq_valid) {
        CDEBUG_LOG("feedannq enabled and parse feedannq res suc");
        feeduserq_if::FeedUserqRes* feedannq_res = feed_info->mutable_feedannq_res();
        if (FLAGS_use_user_embedding) {
            feedannq_res->CopyFrom(td.get_feedannq_res());
        }
        td.feedannq_res_size = feedannq_res->vec_len();
        CDEBUG_LOG("feedannq user vector size is [%d]", feedannq_res->vec_len());
    }

    // roi_userq_res
    if (td._is_roiuserq_valid) {
        CDEBUG_LOG("roiuserq enabled and parse roiuserq res suc");
        feeduserq_if::FeedUserqRes* roiuserq_res = feed_info->mutable_roi_userq_res();
        roiuserq_res->CopyFrom(td.get_roiuserq_res());
        td.roiuserq_res_size = roiuserq_res->vec_len();
        CDEBUG_LOG("roiuserq user vector size is [%d]", roiuserq_res->vec_len());
    }
    if (g_switches_on(enable_ctcvruserq) && td._is_ctcvruserq_valid) {
        CDEBUG_LOG("ctcvruserq enabled and parse ctcvruserq res suc");
        feeduserq_if::FeedUserqRes* ctcvruserq_res = feed_info->mutable_roi_userq_res();
        ctcvruserq_res->CopyFrom(td.get_ctcvruserq_res());
        td.ctcvruserq_res_size = ctcvruserq_res->vec_len();
        CDEBUG_LOG("ctcvruserq user vector size is [%d][%d]", ctcvruserq_res->vec_len(), ctcvruserq_res->cvr_vec_len());
    }
    // besctcvruserq
    if (g_switches_on(enable_besctcvruserq) && td._is_besctcvruserq_valid) {
        CDEBUG_LOG("besctcvruserq enabled and parse besctcvruserq res suc");
        feeduserq_if::FeedUserqRes* besctcvruserq_res = feed_info->mutable_roi_userq_res();
        if (besctcvruserq_res == NULL) {
            CFATAL_LOG("besctcvruserq_res is null");
        } else {
            uint32_t vec_len = td._besctcvruserq_res.vec_len();
            besctcvruserq_res->set_vec_len(vec_len);

            for (uint32_t i = 0; i < vec_len; ++i) {
                feeduserq_if::UserVector* p_user_vector = besctcvruserq_res->add_user_vector();
                if (p_user_vector != NULL) {
                    p_user_vector->set_idx(i);
                    p_user_vector->set_weight(td._besctcvruserq_res.user_vector(i).weight());
                }
            }
            CDEBUG_LOG("besctcvruserq user vector size is [%d]", besctcvruserq_res->vec_len());
        }
    }
    
    auto* trans_info = common_info->mutable_as_general_trans_info();
    if (g_switches_on(enable_bes_cvrq_only_cvrq)) {
        trans_info->set_enable_bes_cvrq_only_cvrq(
                g_switches_on(enable_bes_cvrq_only_cvrq));
        trans_info->set_bes_cvrq_dynamic_ad_xbox_name(
                PD()->global_params_conf->bes_cvrq_dynamic_ad_xbox_name());
        trans_info->set_bes_cvrq_static_ad_xbox_name(
                PD()->global_params_conf->bes_cvrq_static_ad_xbox_name());
    } else {
        trans_info->set_enable_bes_cvrq_only_cvrq(0);
    }

    if (g_switches_on(enable_bes_ctcvrq_use_dynamic_ad_feature)) {
        trans_info->set_enable_bes_ctcvrq_use_dynamic_ad_feature(
                g_switches_on(enable_bes_ctcvrq_use_dynamic_ad_feature));
        trans_info->set_bes_ctcvrq_dynamic_ad_xbox_name(
                PD()->global_params_conf->bes_ctcvrq_dynamic_ad_xbox_name());
    } else {
        trans_info->set_enable_bes_ctcvrq_use_dynamic_ad_feature(0);
    }

    // bescvruserq
    if (g_switches_on(enable_bes_cvrq_only_cvrq) && td._is_bescvruserq_valid) {
        CDEBUG_LOG("bescvruser enabled and parse bescvruserq res suc");
        feeduserq_if::FeedUserqRes* besctcvruserq_res = feed_info->mutable_roi_userq_res();
        if (besctcvruserq_res == NULL) {
            CFATAL_LOG("besctcvruserq_res is null");
        } else {
            uint32_t vec_len = td._bescvruserq_res.vec_len();
            besctcvruserq_res->set_cvr_vec_len(vec_len);
            if (g_switches_on(enable_bes_cvrq_only_cvrq_fix)) {
                besctcvruserq_res->set_vec_len(vec_len);
            }

            for (uint32_t i = 0; i < vec_len; ++i) {
                auto p_cvr_vector = besctcvruserq_res->add_cvr_user_vector();
                if (p_cvr_vector != NULL) {
                    p_cvr_vector->set_idx(i);
                    p_cvr_vector->set_weight(td._bescvruserq_res.user_vector(i).weight());
                }
            }
            CDEBUG_LOG("bescvruserq user vector size is [%d] %s", 
                    besctcvruserq_res->cvr_vec_len(), feed_info->roi_userq_res().ShortDebugString().c_str());
        }
    }

    // besdeepcvruserq
    if (g_switches_on(enable_bes_bs_deep_cvrq_independent)) {
        trans_info->set_enable_bes_bs_deep_cvrq_independent(
                g_switches_on(enable_bes_bs_deep_cvrq_independent));
        trans_info->set_bes_deepcvrq_dynamic_ad_xbox_name(
                PD()->global_params_conf->bes_deepcvrq_dynamic_ad_xbox_name());
        trans_info->set_bes_deepcvrq_static_ad_xbox_name(
                PD()->global_params_conf->bes_deepcvrq_static_ad_xbox_name());
    } else {
        trans_info->set_enable_bes_bs_deep_cvrq_independent(0);
    }
    if (g_switches_on(enable_bes_bs_deep_cvrq_independent) && td._is_besdeepcvruserq_valid) {
        CDEBUG_LOG("besdeepcvruser enabled and parse besdeepcvruserq res suc");
        feeduserq_if::FeedUserqRes* besdeepcvruserq_res = trans_info->mutable_bes_deepcvrq_user_res();
        if (besdeepcvruserq_res == NULL) {
            CFATAL_LOG("besdeepcvruserq_res is null");
            return im::remix::REMIX_ERROR;
        } else {
            uint32_t vec_len = td._besdeepcvruserq_res.vec_len();
            besdeepcvruserq_res->set_vec_len(vec_len);

            for (uint32_t i = 0; i < vec_len; ++i) {
                auto p_cvr_vector = besdeepcvruserq_res->add_user_vector();
                if (p_cvr_vector != NULL) {
                    p_cvr_vector->set_idx(i);
                    p_cvr_vector->set_weight(td._besdeepcvruserq_res.user_vector(i).weight());
                }
            }
            CDEBUG_LOG("besdeepcvruserq user vector size is [%d] %s", 
                    besdeepcvruserq_res->vec_len(), trans_info->bes_deepcvrq_user_res().ShortDebugString().c_str());
        }
    }

    if (g_switches_on(enable_besctcvruserq) &&
            g_switches_on(enable_besctcvruserq_switch_by_xbox_name)) {
        as_general_trans_info->set_besctcvrq_xbox_name(PD()->global_params_conf->besctcvrq_xbox_name());
        CDEBUG_LOG("switch besctcvrq xbox name[%s]",
                as_general_trans_info->besctcvrq_xbox_name().c_str());
    }
    if (g_switches_on(enable_besctcvruserq) &&
            g_switches_on(enable_besctcvruserq_trans_info_adjust_q_value)) {
        uint32_t q = PD()->global_params_conf->is_bes_ctcvrq_adjust_q_value();
        bool flag = (q == 0) ? false : true; 
        as_general_trans_info->set_is_bes_ctcvrq_adjust_q_value(flag);
        CDEBUG_LOG("trans is_bes_ctcvrq_adjust_q_value [%u] to feedproxy", as_general_trans_info->is_bes_ctcvrq_adjust_q_value());
    }
    if (g_switches_on(enable_besctcvruserq) &&
            g_switches_on(enable_besctcvruserq_trans_info_cvrq_cali)) {
        as_general_trans_info->set_enable_besctcvrq_cvrq_cali(PD()->global_params_conf->is_bes_ctcvrq_cvrq_cali());
        CDEBUG_LOG("trans enable_besctcvrq_cvrq_cali [%u] to feedproxy", as_general_trans_info->enable_besctcvrq_cvrq_cali());
    }
    if (g_switches_on(enable_besctcvruserq) &&
            g_switches_on(enable_bes_bs_ctrq)) {
        as_general_trans_info->set_enable_bes_bs_ctrq(PD()->global_params_conf->enable_bes_bs_ctrq());
        as_general_trans_info->set_bes_ctrq_static_ad_xbox_name(PD()->global_params_conf->bes_ctrq_static_ad_xbox_name());
        as_general_trans_info->set_bes_ctrq_dynamic_ad_xbox_name(PD()->global_params_conf->bes_ctrq_dynamic_ad_xbox_name());
        CDEBUG_LOG("trans enable_bes_bs_ctrq [%u] to feedproxy", as_general_trans_info->enable_bes_bs_ctrq());
        if (g_switches_on(enable_bes_ctrq_use_mining_type)) {
            as_general_trans_info->set_enable_bes_ctrq_use_mining_type(PD()->global_params_conf->enable_bes_ctrq_use_mining_type());
            CDEBUG_LOG("trans enable_bes_ctrq_use_mining_type [%u] to feedproxy", as_general_trans_info->enable_bes_ctrq_use_mining_type());
        }
    }
    if(g_switches_on(enable_style_optimzation_to_proxy) && 
        g_switches_on(enable_req_style_optimization_xbox)){
        as_general_trans_info->set_enable_style_optimzation_to_proxy(PD()->global_params_conf->enable_style_optimzation_to_proxy());
        CDEBUG_LOG("trans enable_style_optimzation_to_proxy [%u] to feedproxy", as_general_trans_info->enable_style_optimzation_to_proxy());
        if(g_switches_on(enable_style_optimizaiton_support_rewardvideo)){
            as_general_trans_info->set_enable_style_optimizaiton_support_rewardvideo(PD()->global_params_conf->enable_style_optimizaiton_support_rewardvideo());
            CDEBUG_LOG("trans enable_style_optimizaiton_support_rewardvideo [%u] to feedproxy", as_general_trans_info->enable_style_optimizaiton_support_rewardvideo());
        }
        if(g_switches_on(enable_style_optimizaiton_support_rewardvideo_feasign)){
            as_general_trans_info->set_enable_style_optimizaiton_support_rewardvideo_feasign(PD()->global_params_conf->enable_style_optimizaiton_support_rewardvideo_feasign());
            CDEBUG_LOG("trans enable_style_optimizaiton_support_rewardvideo_feasign [%u] to feedproxy", as_general_trans_info->enable_style_optimizaiton_support_rewardvideo_feasign());
        }
    }

    if(g_switches_on(enable_style_optimzation_to_proxy) &&
        g_switches_on(enable_req_style_optimization_xbox) &&
        td.aspreq_data.style_candidates.template_candidates_size() > 0){
        ThreadData& td = TD(q_ctx);
        aspreq_data_t& aspreq_data = td.aspreq_data;
        for(int template_index = 0; template_index < aspreq_data.style_candidates.template_candidates_size(); ++template_index){
            const feed::feedas::style_optimization_request::TemplateCandidates & template_candidate = aspreq_data.style_candidates.template_candidates(template_index);
            const std::string & template_id = template_candidate.template_id();
            int template_type = template_candidate.template_type();
            std::vector<std::vector<std::string>> template_vec;
            if(g_switches_on(enable_style_optimizaiton_support_rewardvideo)){
                for(int child_template_group_index = 0; child_template_group_index < template_candidate.child_template_groups_size(); child_template_group_index++){
                    const feed::feedas::style_optimization_request::ChildTemplateGroup & child_template_group = template_candidate.child_template_groups(child_template_group_index);
                    const std::string & child_template_group_id = child_template_group.child_template_group_id();
                    std::vector<std::string> style_optimizaiton_child_template_video_vec;
                    for(int child_template_index = 0; child_template_index < child_template_group.child_template_candidates_size(); child_template_index++){
                        std::vector<std::vector<std::string>> child_template_vec;
                        const feed::feedas::style_optimization_request::ChildTemplateCandidates & child_templage_candidate = child_template_group.child_template_candidates(child_template_index);
                        const std::string & child_template_id = child_templage_candidate.child_template_id();
                        for(int child_slot_index = 0; child_slot_index < child_templage_candidate.slot_candidates_size(); child_slot_index++){
                            const feed::feedas::style_optimization_request::SlotCandidates & child_slot_candidate = child_templage_candidate.slot_candidates(child_slot_index);
                            const std::string & child_slot_id = child_slot_candidate.slot_id();
                            std::vector<std::string> child_plugin_vec;
                            for(int child_plugin_index = 0; child_plugin_index < child_slot_candidate.plugin_candidates_size(); child_plugin_index++){
                                const feed::feedas::style_optimization_request::Plugin & child_plugin_canditate = child_slot_candidate.plugin_candidates(child_plugin_index);
                                const std::string & child_plugin_id = child_plugin_canditate.plugin_id();
                                child_plugin_vec.emplace_back(child_plugin_id);
                            }
                            child_template_vec.emplace_back(child_plugin_vec);
                        } 
                        if(child_template_vec.size() > 0){
                            CalStyleCombination(child_template_vec, &style_optimizaiton_child_template_video_vec, child_template_id, STYLE_OPTIMIZATION_SEP3, STYLE_OPTIMIZATION_SEP4);
                        }else if(child_template_id != ""){
                            style_optimizaiton_child_template_video_vec.emplace_back(child_template_id);
                        }
                        CDEBUG_LOG("child_template_vec size is [%d]", child_template_vec.size());
                    }
                    template_vec.emplace_back(style_optimizaiton_child_template_video_vec);
                }
            }
            for(int slot_index = 0; slot_index < template_candidate.slot_candidates_size(); slot_index++){
                const feed::feedas::style_optimization_request::SlotCandidates & slot_candidate = template_candidate.slot_candidates(slot_index);
                const std::string & slot_id = slot_candidate.slot_id();
                if(slot_candidate.plugin_candidates_size() <= 0){
                    continue;
                } 
                std::vector<std::string> plugin_vec;
                for(int plugin_index = 0; plugin_index < slot_candidate.plugin_candidates_size(); plugin_index++){
                    const feed::feedas::style_optimization_request::Plugin & plugin_canditate = slot_candidate.plugin_candidates(plugin_index);
                    const std::string & plugin_id = plugin_canditate.plugin_id();
                    plugin_vec.emplace_back(plugin_id);
                }
                template_vec.emplace_back(plugin_vec);
            }
            if(template_vec.size() > 0){
                if(g_switches_on(enable_style_optimizaiton_support_rewardvideo)){
                    int old_size = aspreq_data.style_optimizaiton_template_pic_vec.size();
                    CalStyleCombination(template_vec, &aspreq_data.style_optimizaiton_template_pic_vec, template_id, STYLE_OPTIMIZATION_SEP1, STYLE_OPTIMIZATION_SEP2);
                    int new_size = aspreq_data.style_optimizaiton_template_pic_vec.size();
                    for(size_t index = old_size; index < new_size; index++){
                        aspreq_data.style_optimizaiton_template_type_total_vec.emplace_back(template_type);
                    }
                    CDEBUG_LOG("style_optimizaiton_template_pic_vec add [%d] candidates, template_type is [%u]", new_size - old_size, template_type);
                }else {
                    // xbox key格式 : template_id1^Aplugin_id1^Bplugin_id2...
                    if(template_type == TEMPLATE_TYPE_IMG){
                        // 图片候选集
                        CalStyleCombination(template_vec, &aspreq_data.style_optimizaiton_template_pic_vec, template_id, STYLE_OPTIMIZATION_SEP1, STYLE_OPTIMIZATION_SEP2);
                    }else if(template_type == TEMPLATE_TYPE_VIDEO){
                        // 视频候选集
                        CalStyleCombination(template_vec, &aspreq_data.style_optimizaiton_template_video_vec, template_id, STYLE_OPTIMIZATION_SEP1, STYLE_OPTIMIZATION_SEP2);
                    }
                }
            }
        }
        for (size_t i = 0; i < aspreq_data.style_optimizaiton_template_pic_vec.size(); ++i){
            if(g_switches_on(enable_style_optimizaiton_support_rewardvideo_feasign)){
                uint64_t feasign;
                std::string & style_optimization = aspreq_data.style_optimizaiton_template_pic_vec[i];
                CDEBUG_LOG("slot_style_candidate_id [%s]", std::to_string(PD()->global_params_conf->slot_style_candidate_id()).c_str());
                feasign = bes_ctr_get_sign(PD()->global_params_conf->slot_style_candidate_id(), style_optimization);
                const std::string & str_feasign = std::to_string(feasign);
                as_general_trans_info->add_style_optimizaiton_template_pic_candidates(str_feasign);
                CDEBUG_LOG("as_general_trans_info add style_optimizaiton_template_pic_candidates [%s], as_general_trans_info add style_optimizaiton_template_pic_candidates_feasign [%s]",
                aspreq_data.style_optimizaiton_template_pic_vec[i].c_str(), str_feasign.c_str());
            }
            else{
                as_general_trans_info->add_style_optimizaiton_template_pic_candidates(aspreq_data.style_optimizaiton_template_pic_vec[i].c_str());
                CDEBUG_LOG("as_general_trans_info add style_optimizaiton_template_pic_candidates [%s]", aspreq_data.style_optimizaiton_template_pic_vec[i].c_str());
            }
        }
        for (size_t i = 0; i < aspreq_data.style_optimizaiton_template_video_vec.size(); ++i){
            as_general_trans_info->add_style_optimizaiton_template_video_candidates(aspreq_data.style_optimizaiton_template_video_vec[i].c_str());
            CDEBUG_LOG("as_general_trans_info add style_optimizaiton_template_video_candidates [%s]", aspreq_data.style_optimizaiton_template_video_vec[i].c_str());
        }
        if(g_switches_on(enable_style_optimizaiton_support_rewardvideo)){
            for(size_t i = 0; i < aspreq_data.style_optimizaiton_template_type_total_vec.size(); ++i){
                as_general_trans_info->add_style_optimizaiton_template_type_total_vec(aspreq_data.style_optimizaiton_template_type_total_vec[i]);
                CDEBUG_LOG("as_general_trans_info add style_optimization_template_typpe_total_vec [%u]", aspreq_data.style_optimizaiton_template_type_total_vec[i]);
            }
        }
    }

    if (g_switches_on(enable_besctcvruserq) &&
            g_switches_on(enable_bes_bs_deep_cvrq)) {
        as_general_trans_info->set_enable_bes_bs_deep_cvrq(PD()->global_params_conf->enable_bes_bs_deep_cvrq());
        CDEBUG_LOG("trans enable_bes_bs_deep_cvrq [%u] to feedproxy", as_general_trans_info->enable_bes_bs_deep_cvrq());
        if (g_switches_on(enable_bes_cvrq_use_mining_type)) {
            as_general_trans_info->set_enable_bes_cvrq_use_mining_type(PD()->global_params_conf->enable_bes_cvrq_use_mining_type());
            CDEBUG_LOG("trans enable_bes_cvrq_use_mining_type [%u] to feedproxy", as_general_trans_info->enable_bes_cvrq_use_mining_type());
        }
    }
    if (g_switches_on(enable_dislikeuserq) && td._is_dislikeuserq_valid) {
        CDEBUG_LOG("dislikeuserq enabled and parse dislikeuserq res suc");
        feeduserq_if::FeedUserqRes* dislikeuserq_res = feed_info->mutable_dislikeuserq_res();
        if (dislikeuserq_res == NULL ) {
            CFATAL_LOG("dislikeuserq_res is null");
        } else {
            dislikeuserq_res->CopyFrom(td.get_dislikeuserq_res());
            td.dislikeuserq_res_size = dislikeuserq_res->vec_len();
            CDEBUG_LOG("dislikeuserq user vector size is [%d]", dislikeuserq_res->vec_len());
        }
        
    }
    if (td._is_relq_valid) {
        CDEBUG_LOG("entry relq_user_vector");
        ThreadData& td = TD(q_ctx);
        size_t relq_list_size = td._relq_res_list.size();
        for (size_t i = 0; i < relq_list_size; i++) {
            feeduserq_if::FeedUserqRes* feedbs_relq_item = feed_info->add_relq_res(); 
            feedbs_relq_item->set_vec_len(td._relq_res_list[i].user_vector_size());
            size_t vec_len = td._relq_res_list[i].user_vector_size();
            for (size_t j = 0; j < vec_len; j++) {
                feeduserq_if::UserVector* user_vec = feedbs_relq_item->add_user_vector();
                user_vec->set_idx(td._relq_res_list[i].user_vector(j).idx());
                user_vec->set_weight(td._relq_res_list[i].user_vector(j).weight());
                CDEBUG_LOG("%uth relq_vector, %uth item: idx:%u weight:%f", 
                        i, j, user_vec->idx(), user_vec->weight());
            }
        }
        CDEBUG_LOG("relq user vector size is [%d]",  td._relq_res_list.size());
    }

    // set attention info to req for feedbs
    std::map<std::string, std::string> xbox_keywords_content;
    int ums_flag = 0;
    std::vector<std::string> ums_src_ids;
    std::string feed_ums_attention_src_ids = PD()->global_params_conf->feed_ums_attention_src_ids();
    if (0 != strcmp("", feed_ums_attention_src_ids.c_str())) {
        const char* str_to_split = feed_ums_attention_src_ids.c_str();
        for (base::StringSplitter s(str_to_split, ','); s; ++s) {
            std::string src_id(s.field(), s.length());
            ums_src_ids.push_back(src_id);
        }
    }
    for (int i = 0; i < td.aspreq_data.src_num; i++) {
        uint32_t curr_src_id = td.aspreq_data.src_id[i];
        try {
            std::string curr_src_id_str = boost::lexical_cast<std::string>(curr_src_id);
            if (std::find(ums_src_ids.begin(), ums_src_ids.end(), curr_src_id_str) != ums_src_ids.end()) {
                ums_flag = 1;
                break;
            }
        } catch (const boost::bad_lexical_cast &e) {
            CFATAL_LOG("exception:%s", e.what());
            continue;
        }

    }
    CDEBUG_LOG("ocpc_plus_ums_attention current src_id[%u], ums_flag[%u]", src_id, ums_flag);
    if (ums_flag == 1 ) {
        if (g_switches_on(attention_short_ums_keywords)) {
            uint32_t max_ums_attention_short_list_nums = PD()->global_params_conf->max_ums_attention_short_list_nums();
            CDEBUG_LOG("length of ums_attention_short_attentions_list is[%u], max_ums_attention_short_list_nums is [%u]", 
                       ums_attr.ums_attention_short_attentions_list.size(), 
                       max_ums_attention_short_list_nums);
            fill_xbox_keywords_content(ums_attr.ums_attention_short_attentions_list, max_ums_attention_short_list_nums, xbox_keywords_content);
            CDEBUG_LOG("fill attention short ums keywords into ums_words, xbox_keywords_content size[%u]", xbox_keywords_content.size());
        }
            
        uint32_t max_ums_secondary_category_list_nums = PD()->global_params_conf->max_ums_secondary_category_list_nums();
        CDEBUG_LOG("length of ums_secondary_category_list is[%zu], max_ums_secondary_category_list_nums is [%u]", 
                   ums_attr.ums_secondary_category_list.size(), 
                   max_ums_secondary_category_list_nums);
        fill_xbox_keywords_content(ums_attr.ums_secondary_category_list, max_ums_secondary_category_list_nums, xbox_keywords_content);
        CDEBUG_LOG("fill secondary category ums keywords into ums_words, xbox_keywords_content size[%zu]", xbox_keywords_content.size());
        
        if (g_switches_on(attention_video_ums_keywords)) {
            uint32_t max_ums_attention_video_list_nums = PD()->global_params_conf->max_ums_attention_video_list_nums();
            CDEBUG_LOG("length of ums_attention_video_list is[%u], max_ums_attention_video_list_nums is [%u]", 
                       ums_attr.ums_attention_video_list.size(), 
                       max_ums_attention_video_list_nums);
            fill_xbox_keywords_content(ums_attr.ums_attention_video_list, max_ums_attention_video_list_nums, xbox_keywords_content);
            CDEBUG_LOG("fill attention video ums keywords into ums_words, xbox_keywords_content size[%u]", xbox_keywords_content.size());
        }
            
        uint32_t max_ums_video_sub_category_list_nums = PD()->global_params_conf->max_ums_video_sub_category_list_nums();
        CDEBUG_LOG("length of ums_video_sub_category_list is[%zu], max_ums_video_sub_category_list_nums is [%u]", 
                   ums_attr.ums_video_sub_category_list.size(), 
                   max_ums_video_sub_category_list_nums);
        fill_xbox_keywords_content(ums_attr.ums_video_sub_category_list, max_ums_video_sub_category_list_nums, xbox_keywords_content);
        CDEBUG_LOG("fill video sub category ums keywords into ums_words, xbox_keywords_content size[%zu]", xbox_keywords_content.size());

    }
    std::vector<std::string> news_attention_src_ids;
    std::string feed_news_attention_src_ids = PD()->global_params_conf->feed_news_attention_src_ids();
    if (0 != strcmp("", feed_news_attention_src_ids.c_str())) {
        const char* str_to_split = feed_news_attention_src_ids.c_str();
        for (base::StringSplitter s(str_to_split, ','); s; ++s) {
            std::string src_id(s.field(), s.length());
            news_attention_src_ids.push_back(src_id);
        }
    }
    for (int i = 0; i < td.aspreq_data.src_num; i++) {
        uint32_t curr_src_id = td.aspreq_data.src_id[i];
        std::string curr_src_id_str = "";
        try {
            curr_src_id_str = boost::lexical_cast<std::string>(curr_src_id);
        } catch (const boost::bad_lexical_cast &e) {
            CFATAL_LOG("exception:%s", e.what());
            continue;
        }
        if (std::find(news_attention_src_ids.begin(), news_attention_src_ids.end(), curr_src_id_str) != news_attention_src_ids.end()) {
            CDEBUG_LOG("news_attention_list data current src_id[%u] hit feed_news_attention_src_ids", curr_src_id);
            uint32_t page_attention_keywords_nums = PD()->global_params_conf->page_attention_keywords_nums();
            std::vector<news_attention_item> news_attention_list = td.aspreq_data.news_attention_list;
            size_t size = news_attention_list.size();
            int cnt = 0;
            for (size_t i = 0; i < size; i++) {
                if (news_attention_list[i].item[0] != '\0')  {
                    std::string curr_term = news_attention_list[i].item;
                    if (cnt >= page_attention_keywords_nums) {
                        break;
                    }
                    if (xbox_keywords_content.find(curr_term) == xbox_keywords_content.end()) {
                        const feed::feedas::new_dict::z::FeedAttentionClassWeightDict::V* result_ptr = NULL;
                        if ((result_ptr = FeedAttentionClassWeightDict::seek(curr_term.c_str())) != NULL) {
                            // valid value content in xbox
                            if (!result_ptr->content().empty()) {
                                std::string curr_content = result_ptr->content().c_str();
                                xbox_keywords_content[curr_term] = curr_content;
                                cnt++;
                            } else {
                                CDEBUG_LOG("AttentionClassWeight word[%s] match but dictionary is null", curr_term.c_str());
                            }
                        } else {
                            CDEBUG_LOG("curr_ums_word[%s] is not exist in dict", curr_term.c_str());
                        }
                    } else {
                        CDEBUG_LOG("curr_term[%s] is exist in xbox_keywords_content", curr_term.c_str());
                    }
                }
            }
            break;
        }
    }
    std::map<int, float> req_attention;
    if (xbox_keywords_content.size() > 0) {
        uint32_t static_word_cnt = 0;
        for (std::map<std::string, std::string>::iterator iter = xbox_keywords_content.begin();
             iter != xbox_keywords_content.end(); iter++) {
            if (g_switches_on(static_attention_words)) {
                uint32_t words_nums = PD()->global_params_conf->static_attention_words_nums();
                if (static_word_cnt < words_nums) {
                    std::string static_att_word = iter->first;
                    feed_info->add_static_attention_words(static_att_word.c_str());
                    static_word_cnt++;
                    CDEBUG_LOG("add static attention word to feedproxy[%s], curr nums[%u]", static_att_word.c_str(), static_word_cnt);
                } else {
                    CDEBUG_LOG("static_word_cnt[%u] is more than words_nums[%u]", static_word_cnt, words_nums);
                }
            }
            std::string curr_content = iter->second;
            CDEBUG_LOG("curr_content[%s]", curr_content.c_str());
            // parse curr_content (e.g.  1 0.7,2 0.3)
            std::vector<std::string> vector_class_weight;
            const char* str_to_split = curr_content.c_str();
            for (base::StringSplitter s(str_to_split, ','); s; ++s) {
                std::string item(s.field(), s.length());
                vector_class_weight.push_back(item);
            }
            std::vector<std::string>::iterator vec_iter;
            for (vec_iter = vector_class_weight.begin(); vec_iter != vector_class_weight.end(); vec_iter++) {
                std::vector<std::string> single_cw;
                const char* str_tmp = (*vec_iter).c_str();
                for (base::StringSplitter s(str_tmp, ' '); s; ++s) {
                    std::string curr_cw(s.field(), s.length());
                    single_cw.push_back(curr_cw);
                }
                if (single_cw.size() == 2) {
                    uint32_t clazz = atoi(single_cw[0].c_str());
                    float weight = atof(single_cw[1].c_str());
                    // 没有 或 有大于其weight ，则添加到 req_attention 中
                    if (req_attention.find(clazz) == req_attention.end() || req_attention.find(clazz)->second < weight) {
                        req_attention[clazz] = weight;
                        CDEBUG_LOG("req_attention update class[%u] and weight[%f]", clazz, weight);
                    } else {
                        CDEBUG_LOG("req_attention not update class[%u] and weight[%f]", clazz, weight);
                    }
                } else {
                    CDEBUG_LOG("curr content[%s] single_cw_str[%s] length is not 2", curr_content.c_str(), (*vec_iter).c_str());
                }
            }
        }
        // package request interface for feedproxy
        if (req_attention.size() > 0) {
            td.attention_info_size = req_attention.size();
            for (std::map<int, float>::iterator it = req_attention.begin(); it != req_attention.end(); it++) {
                AttentionInfo *attention_info = feed_info->add_attention_info();
                attention_info->set_id(it->first);
                attention_info->set_weight(it->second);
                CDEBUG_LOG("feedproxy attention_info set item id[%u], weight[%f]", attention_info->id(), attention_info->weight());
            }
        } else {
            CDEBUG_LOG("size of req_attention < 0");
        }
    } else {
        CDEBUG_LOG("size of xbox_keywords_content < 0");
    }

    if (g_switches_on(fix_static_attention_words)) {
        uint32_t static_word_cnt = 0;
        uint32_t words_nums = PD()->global_params_conf->static_attention_words_nums();
        vector<ums_common_item> ums_common_item_list = ums_attr.ums_attention_statics_click_show_list;
        size_t size = ums_common_item_list.size();
        for (size_t i = 0; i < size; i++) {
            if (ums_common_item_list[i].term[0] != '\0') {
                std::string curr_term = ums_common_item_list[i].term;
                if (static_word_cnt < words_nums) {
                    feed_info->add_static_attention_words(curr_term.c_str());
                    static_word_cnt++;
                    CDEBUG_LOG("add fix static attention word to feedproxy[%s], curr nums[%u]",
                                    curr_term.c_str(), static_word_cnt);
                } else {
                    break;
                }
            }
        }
    }

    // tu & app_sid
    if (g_switches_on(bs_req_add_tu_appsid)) {
        std::string pc_bes_srcids = PD()->global_params_conf->pc_bes_appsid_srcids();
        for (int i = 0; i < td.aspreq_data.src_num; ++i) {
            feed_info->add_tu(td.aspreq_data.chargelog[i].tu);
            if (g_switches_on(enable_add_default_app_sid) && is_src_in_config(pc_bes_srcids, (int)td.aspreq_data.src_id[i]) && 0 == strlen(td.aspreq_data.chargelog[i].app_sid)) {
                    std::string app_sid_tmp = "0";
                    feed_info->add_app_sid(app_sid_tmp.c_str());
                    CDEBUG_LOG("ori app_sid[%d]:%s, new app_sid :%s", i, td.aspreq_data.chargelog[i].app_sid, app_sid_tmp.c_str());
                    CDEBUG_LOG("ori app_sid[%d]:%s, new app_sid :%s", i, td.aspreq_data.chargelog[i].app_sid, app_sid_tmp.c_str());
            }
            else {
                feed_info->add_app_sid(td.aspreq_data.chargelog[i].app_sid);
            }
            CDEBUG_LOG("set SearchFeedReqInfo tu[%d]:%s, app_sid[%d]:%s",
                    i, td.aspreq_data.chargelog[i].tu, i, td.aspreq_data.chargelog[i].app_sid);
        }
    }

    // width & height
    if (1 == td._need_adapt_pic_size) {
        uint32_t pic_width = 0;
        uint32_t pic_height = 0;
        if ((0 == convert_to_uint32(td.aspreq_data.adapt_pic_width, &pic_width))
                && (0 == convert_to_uint32(td.aspreq_data.adapt_pic_height, &pic_height))) {
            CDEBUG_LOG("convert pic size success");
        }
        feed_info->set_width(pic_width);
        feed_info->set_height(pic_height);
        CDEBUG_LOG("need adapt pic size, width[%u], height[%u]",
                pic_width, pic_height);
    } else {
        CDEBUG_LOG("no need adapt pic size");
    }

    if ((td.aspreq_data.bes_stra.is_bes_level_req) ||
        (g_switches_on(deliver_flow_level_to_feedbs) && td.aspreq_data.bes_stra.is_flow_level_req)) {
        //如果有缓存，bes_levle=bes_level + CACHE_LEVEL * cache_type
        if (g_switches_on(add_litesearch_redis_module) && td._ls_cache_info.cache_type != 0) {
            feed_info->set_bes_level(td.aspreq_data.bes_stra.bes_level + 
                    CACHE_LEVEL * td._ls_cache_info.cache_type);
            CDEBUG_LOG("new deliver bes_level[%u] to feedbs", td.aspreq_data.bes_stra.bes_level);
            if (FLAGS_enable_cache_multi_product && g_switches_on(enable_cache_multi_product)) {
                feed_info->set_default_bes_level(td.aspreq_data.bes_stra.bes_level);
            }
        } else {
            feed_info->set_bes_level(td.aspreq_data.bes_stra.bes_level);
            CDEBUG_LOG("deliver bes_level[%u] to feedbs", td.aspreq_data.bes_stra.bes_level);
        }
    } else {
        if (g_switches_on(open_bes_level) && td._ls_cache_info.cache_type != 0) {
            feed_info->set_bes_level(td.aspreq_data.bes_stra.bes_level + 
                    CACHE_LEVEL * td._ls_cache_info.cache_type);
            if (FLAGS_enable_cache_multi_product && g_switches_on(enable_cache_multi_product)) {
                feed_info->set_default_bes_level(td.aspreq_data.bes_stra.bes_level);
            }
        }
    }

    uint32_t trochi_index = td.aspreq_data.bes_stra.trochi_index;
    if (g_switches_on(parse_trochi_index) && trochi_index != 0) {
        feed_info->set_trochi_index(trochi_index);
        CDEBUG_LOG("deliver trochi_index[%u] to proxy", trochi_index);
    }

    if (g_switches_on(bes_media_info)) {
        CDEBUG_LOG("begin bes media");
        uint32_t ttp = 0;
        if ((0 == convert_to_uint32(td.aspreq_data.chargelog[0].nttp, &ttp))) {
            CDEBUG_LOG("begin bes media ttp[%u]", ttp);
            if (ttp != 0) {
                uint32_t app_trade1 = 0;
                uint32_t app_trade2 = 0;
                uint32_t site_trade = 0;
                convert_to_uint32(td.aspreq_data.app_trade1, &app_trade1);
                convert_to_uint32(td.aspreq_data.app_trade2, &app_trade2);
                convert_to_uint32(td.aspreq_data.site_trade, &site_trade);
                // 新老媒体id映射，透传给bs
                if (g_switches_on(enable_bes_media_group_mapping) && td.aspreq_data.bes_media_group_list.size() > 0) {
                    CDEBUG_LOG("app_trade1 before bes_media_group_mapping: [%u]", app_trade1);
                    app_trade1 = td.aspreq_data.bes_media_group_list[0];
                    if (app_trade1 == 0) {
                        app_trade1 = 13; 
                    }
                    CDEBUG_LOG("app_trade1 after bes_media_group_mapping: [%u]", app_trade1);
                }
                MediaInfo* media_info = feed_info->mutable_media_info();
                media_info->set_ttp(TTP(ttp));
                media_info->set_app_trade1(app_trade1);
                media_info->set_app_trade2(app_trade2);
                media_info->set_site_trade(site_trade);
                media_info->set_media_url(td.aspreq_data.ui_url);
                CDEBUG_LOG("media_info ttp[%u] app_trade1[%u] app_trade2[%u] site_trade[%u] media_url[%s]",
                                media_info->ttp(),
                                media_info->app_trade1(),
                                media_info->app_trade2(),
                                media_info->site_trade(),
                                (media_info->media_url()).c_str());
                td.has_media_info = 1;
            }
        }

        if (g_switches_on(media_cate_v2)) {
            MediaInfo* media_info = feed_info->mutable_media_info();
            media_info->set_cate1(td.aspreq_data.media_cate1);
            media_info->set_cate2(td.aspreq_data.media_cate2);
            CDEBUG_LOG("media_cate1[%u] media_cate2[%u]", media_info->cate1(), media_info->cate2());
        }
    }

    // deepcfq_res
    if (g_switches_on(add_adplus_trans_info)) {
        CDEBUG_LOG("add adplus trans info enabled");
        feed::AdplusTransInfo* adplus_trans_info = feedproxy_request->mutable_adplus_trans_info();

        if (adplus_trans_info != NULL) {
            if (td._is_infortitleq_valid) {
                CDEBUG_LOG("infor_titleq enabled and parse infor_titleq res suc");
                feeduserq_if::FeedUserqRes* infor_title_embeding = adplus_trans_info->mutable_infor_title_embeding();
                if (infor_title_embeding == NULL ) {
                    CFATAL_LOG("infor_title_embeding is null");
                } else {
                    feed::predictor::api::ResQuality infor_titleq_res = td.get_infor_titleq_res();
                    
                    infor_title_embeding->set_vec_len(infor_titleq_res.weight_items_size());
                    for (int i = 0; i < infor_titleq_res.weight_items_size(); i++) {
                        feeduserq_if::UserVector* cur_user_vec = infor_title_embeding->add_user_vector();
                        cur_user_vec->set_idx(i);
                        cur_user_vec->set_weight(infor_titleq_res.weight_items(i));
                    }

                    CDEBUG_LOG("infortitleq_res_size vector size is [%d]", infor_title_embeding->vec_len());
                }
            }

            if (FLAGS_enable_deepcfq && g_switches_on(deepcfq) && td.is_deepcfq_valid) {
                feeduserq_if::FeedUserqRes* deepcfq_res = adplus_trans_info->mutable_deepcfq_res();
                if (deepcfq_res != NULL) {
                    deepcfq_res->CopyFrom(td.get_deepcfq_res());
                    CDEBUG_LOG("feeddeepcfq user vector size is [%d]", deepcfq_res->vec_len());
                }
            }

            if (FLAGS_enable_videoannq && g_switches_on(enable_videoannq) && td._is_videoannq_valid) {
                feeduserq_if::FeedUserqRes* videoannq_res = adplus_trans_info->mutable_reward_videoq_res();
                if (videoannq_res != NULL) {
                    videoannq_res->CopyFrom(td.get_videoannq_res());
                    CDEBUG_LOG("videoannq user vector size is [%d]", videoannq_res->vec_len());
                }
            }
            
            if (g_switches_on(enable_novelannq) && td._is_novelannq_valid) {
                feeduserq_if::FeedUserqRes* novelannq_res = adplus_trans_info->mutable_reward_videoq_res();
                if (novelannq_res != NULL) {
                    novelannq_res->CopyFrom(td.get_novelannq_res());
                    CDEBUG_LOG("novelannq user vector size is [%d]", novelannq_res->vec_len());
                }
            }

            if (g_switches_on(enable_besannq) && td._is_besannq_valid) {
                feeduserq_if::FeedUserqRes* besannq_res = adplus_trans_info->mutable_reward_videoq_res();
                if (besannq_res != NULL) {
                    besannq_res->CopyFrom(td.get_besannq_res());
                    CDEBUG_LOG("besannq user vector size is [%d]", besannq_res->vec_len());
                }
            }
            if (g_switches_on(enable_pack_annq)) {
                BesAnnInfo* bes_ann_info = adplus_trans_info->mutable_bes_ann_info();
                for (auto it = td.bes_ann_info_map.begin(); it != td.bes_ann_info_map.end(); it++) {
                    BesAnnResult* res = bes_ann_info->add_bes_ann_res();
                    if (res == NULL) {
                        CWARNING_LOG("pass annq[%s] to adplus_trans_info fail", it->first.c_str());
                        continue;
                    }
                    res->set_bes_ann_q_name(it->first);
                    res->mutable_user_vec()->CopyFrom(it->second);
                }
            }

            if (g_switches_on(enable_videofeedannq) && td._is_videofeedannq_valid) {
                feeduserq_if::FeedUserqRes* videofeedannq_res = adplus_trans_info->mutable_videofeedannq_res();
                if (videofeedannq_res != NULL) {
                    videofeedannq_res->CopyFrom(td.get_videofeedannq_res());
                    CDEBUG_LOG("videofeedannq user vector size is [%d]", videofeedannq_res->vec_len());
                }
            }

            if (g_switches_on(enable_besscvrannq) && td._is_besscvrannq_valid) {
                feeduserq_if::FeedUserqRes* besscvrannq_res = adplus_trans_info->mutable_bes_scvr_annq_res();
                if (besscvrannq_res != NULL) {
                    besscvrannq_res->CopyFrom(td.get_besscvrannq_res());
                    CDEBUG_LOG("besscvrannq user vector size is [%d]", besscvrannq_res->vec_len());
                }
            }

            if (FLAGS_enable_item2item && g_switches_on(item2item) && td._is_user_related_adv_res_valid) {
                size_t user_related_adv_res_list_size = td._user_related_adv_res_list.size();
                for (size_t i = 0; i < user_related_adv_res_list_size; i++) {
                    feeduserq_if::FeedUserqRes* user_related_adv_res = adplus_trans_info->add_user_related_adv_res();
                    if (user_related_adv_res != NULL) {
                        user_related_adv_res->set_vec_len(td._user_related_adv_res_list[i].user_vector_size());
                        size_t vec_len = td._user_related_adv_res_list[i].user_vector_size();
                        for (size_t j = 0; j < vec_len; j++) {
                            feeduserq_if::UserVector* user_vec = user_related_adv_res->add_user_vector();
                            if (user_vec != NULL) {
                                user_vec->set_idx(td._user_related_adv_res_list[i].user_vector(j).idx());
                                user_vec->set_weight(td._user_related_adv_res_list[i].user_vector(j).weight());
                                CDEBUG_LOG("%zuth user_related_adv_res_list, %zuth item: idx:%u weight:%f", 
                                        i, j, user_vec->idx(), user_vec->weight());
                            }
                        }
                    }
                }
            }
       //     if ((g_switches_on(bes_user_emb_of_graph) || g_switches_on(bes_user_emb_of_graph_in_user_xbox_center)) && td._is_bes_graph_user_res_valid) {
            if (g_switches_on(bes_user_emb_of_graph_in_user_xbox_center) && td._is_bes_graph_user_res_valid) {
                size_t user_res_list_size = td._bes_graph_user_vectors.size();
                for (size_t i = 0; i < user_res_list_size; i++) {
                    feeduserq_if::FeedUserqRes* user_res = adplus_trans_info->mutable_bes_graphq_res();
                    if (user_res != NULL) {
                        user_res->CopyFrom(td._bes_graph_user_vectors[i]);
                        CDEBUG_LOG("bes_graph user vector size is [%d]", user_res->vec_len());
                        break;
                    }
                }
            }
            
            // clique_graph_uservec写入给adplus的透传字段
            if (g_switches_on(enable_clique_graph_user_vec_from_xbox) && td._is_clique_graph_user_res_valid
                    && (!g_switches_on(enable_clique_graph_user_vec_to_bes_ann_info))) {
                for (size_t i = 0; i < td._clique_graph_user_vectors.size(); i++) {
                    feeduserq_if::FeedUserqRes* user_res = adplus_trans_info->mutable_clique_graph_userq_res();
                    if (user_res == NULL) {
                        CDEBUG_LOG("pass clique_graph_uservec to adplus_trans_info fail");
                        continue;
                    }
                    user_res->CopyFrom(td._clique_graph_user_vectors[i]);
                    CDEBUG_LOG("size of clique graph user vector for adplus is [%d]", user_res->vec_len());
                    if (UL_LOG_DEBUG <= _el_log_level) {
                        bsl::string str_temp;
                        for (int vecidx = 0; vecidx < user_res->user_vector_size(); ++vecidx){
                            str_temp.appendf("(%d, %f), ", user_res->user_vector(vecidx).idx(), 
                                user_res->user_vector(vecidx).weight());
                        }
                        CDEBUG_LOG("clique graph user vector for adplus is [%s]", str_temp.c_str());
                    }
                    break;
                }
            }
            // 写入ann userq通用透传字段 bes_ann_info
            feeduserq_if::FeedUserqRes* clique_graph_uservec_ptr = nullptr;
            if (g_switches_on(enable_clique_graph_user_vec_from_xbox) && td._is_clique_graph_user_res_valid 
                    && g_switches_on(enable_clique_graph_user_vec_to_bes_ann_info)) {
                for (size_t i = 0; i < td._clique_graph_user_vectors.size(); i++) {
                    BesAnnInfo* bes_ann_info = adplus_trans_info->mutable_bes_ann_info();
                    BesAnnResult* user_res = bes_ann_info->add_bes_ann_res();
                    if (user_res == NULL) {
                        CDEBUG_LOG("pass annq[%s] to adplus_trans_info fail", BES_ANN_INFO_CLIQUE_GRAPH_USERVEC_NAME);
                        continue;
                    }
                    user_res->set_bes_ann_q_name(BES_ANN_INFO_CLIQUE_GRAPH_USERVEC_NAME);
                    user_res->mutable_user_vec()->CopyFrom(td._clique_graph_user_vectors[i]);
                    clique_graph_uservec_ptr = user_res->mutable_user_vec();
                    CDEBUG_LOG("size of clique graph user vector for adplus in bes_ann_res is [%d]", 
                        user_res->user_vec().vec_len());
                    if (UL_LOG_DEBUG <= _el_log_level) {
                        bsl::string str_temp;
                        for (int vecidx = 0; vecidx < user_res->user_vec().user_vector_size(); ++vecidx){
                            str_temp.appendf("(%d, %f), ", user_res->user_vec().user_vector(vecidx).idx(), 
                                user_res->user_vec().user_vector(vecidx).weight());
                        }
                        CDEBUG_LOG("clique graph user vector for adplus in bes_ann_res is [%s]", str_temp.c_str());
                    }
                    break;
                }
            }
            
            // 写入clique graph queryq到通用透传字段 bes_ann_info
            if (g_switches_on(enable_clique_graph_queryq) && td._clique_graph_queryq.user_vector_size() > 0 && 
                    td._clique_graph_queryq.user_vector_size() == td._clique_graph_queryq.vec_len()) {
                BesAnnInfo* bes_ann_info = adplus_trans_info->mutable_bes_ann_info();
                BesAnnResult* user_res = bes_ann_info->add_bes_ann_res();
                if (user_res != nullptr) {
                    user_res->set_bes_ann_q_name(BES_ANN_INFO_CLIQUE_GRAPH_QUERYQ_NAME);
                    user_res->mutable_user_vec()->CopyFrom(td._clique_graph_queryq);
                    CDEBUG_LOG("clique graph queryq for adplus in bes_ann_res is [%s]", user_res->ShortDebugString().c_str());
                } else {
                    CDEBUG_LOG("pass queryq[%s] to adplus_trans_info fail", BES_ANN_INFO_CLIQUE_GRAPH_QUERYQ_NAME);
                }
            }

            // 拿到userq后，写入user+scene到透传字段 bes_ann_info
            if (g_switches_on(enable_clique_graph_scene_vec_from_xbox) && clique_graph_uservec_ptr != nullptr) {
                // 定义lambda: 人+场景
                auto push_back_scene = [&](const char* qname, const feeduserq_if::FeedUserqRes* uservec, 
                        const feeduserq_if::FeedUserqRes* scenevec0, const feeduserq_if::FeedUserqRes* scenevec1,
                        const feeduserq_if::FeedUserqRes* sceneveck) 
                        -> bool {
                    // 前置检查
                    if (uservec == nullptr || qname == nullptr) {
                        return false;
                    }
                    // 复制uservec
                    BesAnnInfo* bes_ann_info = adplus_trans_info->mutable_bes_ann_info();
                    BesAnnResult* user_res = bes_ann_info->add_bes_ann_res();
                    if (user_res == nullptr) {
                        CDEBUG_LOG("pass user_and_scene qname[%s] to adplus_trans_info fail.", qname);
                        return false;
                    }
                    user_res->set_bes_ann_q_name(qname);
                    user_res->mutable_user_vec()->CopyFrom(*uservec);
                    feeduserq_if::FeedUserqRes* user_and_scene_vec = user_res->mutable_user_vec();
                    CDEBUG_LOG("size of clique graph user vector for adplus in bes_ann_res is [%d]", 
                        user_and_scene_vec->vec_len());
                    // 乘上场景k 
                    if (sceneveck != nullptr && user_and_scene_vec->vec_len() == sceneveck->vec_len() 
                            && user_and_scene_vec->user_vector_size() == sceneveck->user_vector_size()) {
                        for (int vecidx = 0; vecidx < user_and_scene_vec->user_vector_size(); ++vecidx){
                            user_and_scene_vec->mutable_user_vector(vecidx)->set_weight(
                                user_and_scene_vec->user_vector(vecidx).weight() 
                                * sceneveck->user_vector(vecidx).weight());
                            CDEBUG_LOG("user_and_scene qname[%s] user_and_scene_vec[%d]=%f, sceneveck[%d]=%f", 
                                qname, user_and_scene_vec->user_vector(vecidx).idx(), user_and_scene_vec->user_vector(vecidx).weight(),
                                sceneveck->user_vector(vecidx).idx(), sceneveck->user_vector(vecidx).weight());
                        }
                    } else {
                        CDEBUG_LOG("user_and_scene qname[%s] skip scenevec0", qname);
                    }
                    // 添加场景0 
                    if (scenevec0 != nullptr && user_and_scene_vec->vec_len() == scenevec0->vec_len() 
                            && user_and_scene_vec->user_vector_size() == scenevec0->user_vector_size()) {
                        for (int vecidx = 0; vecidx < user_and_scene_vec->user_vector_size(); ++vecidx){
                            user_and_scene_vec->mutable_user_vector(vecidx)->set_weight(
                                user_and_scene_vec->user_vector(vecidx).weight() 
                                + scenevec0->user_vector(vecidx).weight());
                            CDEBUG_LOG("user_and_scene qname[%s] user_and_scene_vec[%d]=%f, scenevec0[%d]=%f", 
                                qname, user_and_scene_vec->user_vector(vecidx).idx(), user_and_scene_vec->user_vector(vecidx).weight(),
                                scenevec0->user_vector(vecidx).idx(), scenevec0->user_vector(vecidx).weight());
                        }
                    } else {
                        CDEBUG_LOG("user_and_scene qname[%s] skip scenevec0", qname);
                    }
                    // 添加场景1(clk conv deepconv ... )
                    if (scenevec1 != nullptr && user_and_scene_vec->vec_len() == scenevec1->vec_len()
                            && user_and_scene_vec->user_vector_size() == scenevec1->user_vector_size()) {
                        for (int vecidx = 0; vecidx < user_and_scene_vec->user_vector_size(); ++vecidx){
                            user_and_scene_vec->mutable_user_vector(vecidx)->set_weight(
                                user_and_scene_vec->user_vector(vecidx).weight() 
                                + scenevec1->user_vector(vecidx).weight());
                            CDEBUG_LOG("user_and_scene qname[%s] user_and_scene_vec[%d]=%f, scenevec1[%d]=%f", 
                                qname, user_and_scene_vec->user_vector(vecidx).idx(), user_and_scene_vec->user_vector(vecidx).weight(),
                                scenevec1->user_vector(vecidx).idx(), scenevec1->user_vector(vecidx).weight());
                        }
                    } else {
                        CDEBUG_LOG("user_and_scene qname[%s] skip scenevec1", qname);
                    }
                    return true;
                };
                push_back_scene(BES_ANN_INFO_CLIQUE_GRAPH_SCENEVEC_NAME, clique_graph_uservec_ptr, 
                    &(td._clique_graph_scene_vector), nullptr, nullptr);
                push_back_scene(BES_ANN_INFO_CLIQUE_GRAPH_SCENEVEC_CLK_NAME, clique_graph_uservec_ptr, 
                    &(td._clique_graph_scene_vector), &(td._clique_graph_scene_vector_clk), nullptr);
                push_back_scene(BES_ANN_INFO_CLIQUE_GRAPH_SCENEVEC_CONV_NAME, clique_graph_uservec_ptr, 
                    &(td._clique_graph_scene_vector), &(td._clique_graph_scene_vector_conv), nullptr);
                push_back_scene(BES_ANN_INFO_CLIQUE_GRAPH_SCENEVEC_DEEPCONV_NAME, clique_graph_uservec_ptr, 
                    &(td._clique_graph_scene_vector), &(td._clique_graph_scene_vector_deepconv), nullptr);
                if (g_switches_on(enable_clique_graph_attn_xbox_key)) {
                    push_back_scene(BES_ANN_INFO_CLIQUE_GRAPH_SCENEVEC_CPT_NAME, clique_graph_uservec_ptr, 
                        &(td._clique_graph_scene_vector_cpt), nullptr, &(td._clique_graph_scenek_vector_cpt));
                }
            }

            if (g_switches_on(enable_clique_graph_use_similar_users)) {
                feed::CliqueGraphUserInfo* clique_graph_user_info = adplus_trans_info->mutable_clique_graph_info();
                if (clique_graph_user_info != nullptr) {
                    clique_graph_user_info->CopyFrom(td._clique_graph_user_info);
                    CDEBUG_LOG("clique_graph_user_info[%s]", clique_graph_user_info->DebugString().c_str());
                }
            }

            //add bes u2i trade model to ann info
            if (g_switches_on(enable_bes_recall_trade_model_vec_from_xbox)) {
                CDEBUG_LOG("BEGIN to parse bes_recall_trade_model_vec_from_xbox");
                BesAnnInfo* bes_ann_info = adplus_trans_info->mutable_bes_ann_info();

                for(const auto& item : td._bes_recall_trade_model_uservecs){
                    BesAnnResult* user_res = bes_ann_info->add_bes_ann_res();
                    if(user_res == NULL){
                        continue;
                    }
                    user_res->set_bes_ann_q_name(item.first);
                    for(int i = 0; i < item.second.size(); i++){
                        feeduserq_if::FeedUserqRes userq = item.second[i];
                        user_res->mutable_user_vec()->CopyFrom(userq);
                        break;
                    }

                    if(g_switches_on(enable_bes_recall_trade_model_scene_vec_from_xbox) && td._bes_recall_trade_model_scenes.find(item.first) != td._bes_recall_trade_model_scenes.end() && td._bes_recall_trade_model_scenes[item.first].size() > 0){
                        BesAnnResult* user_scene_res = bes_ann_info->add_bes_ann_res();
                        feeduserq_if::FeedUserqRes* cur_user_vec = user_res->mutable_user_vec(); 
                        feeduserq_if::FeedUserqRes cur_scene_vec = td._bes_recall_trade_model_scenes[item.first][0];
                        if(user_scene_res == NULL){
                            continue;
                        }
                        std::string temp_str = item.first + "_scene";
                        user_scene_res->set_bes_ann_q_name(temp_str);
                        user_scene_res->mutable_user_vec()->CopyFrom(cur_scene_vec);
                        feeduserq_if::FeedUserqRes* user_scene_vec = user_scene_res->mutable_user_vec();
                        //scene
                        if (user_scene_vec->vec_len() == cur_user_vec->vec_len() && user_scene_vec->user_vector_size() == cur_user_vec->user_vector_size()) {
                            for (int vecidx = 0; vecidx < cur_user_vec->user_vector_size(); vecidx++){

                                user_scene_vec->mutable_user_vector(vecidx)->set_weight(user_scene_vec->user_vector(vecidx).weight() + cur_user_vec->user_vector(vecidx).weight());

                                CDEBUG_LOG("u2i user_and_scene qname[%s] user_and_scene_vec[%d]=%f, uservec[%d]=%f, scenevec[%d]=[%f]", 
                                user_scene_res->bes_ann_q_name().c_str(), user_scene_res->mutable_user_vec()->user_vector(vecidx).idx(), user_scene_res->mutable_user_vec()->user_vector(vecidx).weight(),
                                cur_user_vec->user_vector(vecidx).idx(), cur_user_vec->user_vector(vecidx).weight(),cur_scene_vec.user_vector(vecidx).idx(), cur_scene_vec.user_vector(vecidx).weight());
                            }
                        }
                    }
                }
            }

            if(g_switches_on(enable_bes_realtime_query_hierarchy_trigger)){
                redis::BesRealTimeQueryList& bes_realtime_query_list = td._bes_realtime_query_list;
                uint64_t cur_time = td.feedas_cur_time;
                if (FLAGS_bda_test) { cur_time = 1694600490; }
                std::string bes_realtime_hierarchy_time_string = PD()->global_params_conf->bes_realtime_hierarchy_time_list();
                map<std::string, unordered_set<std::string>> sd_query_dedup_map;
                map<std::string, feed::HierarchyTriggerSignals> sd_realtimequery_hierarchy_signals_map;

                CDEBUG_LOG("bes_realtime_hierarchy_time_string:[%s]", bes_realtime_hierarchy_time_string.c_str());

                std::vector<std::string> bes_realtime_hierarchy_time_list;
                split_string_to_vec(bes_realtime_hierarchy_time_string.c_str(), ',', &bes_realtime_hierarchy_time_list);

                for (const auto& query_item : bes_realtime_query_list.bes_realtime_query_item()) {
                    for(int i = 1; i < bes_realtime_hierarchy_time_list.size();i++){
                        int time_interval_pre = stoi(bes_realtime_hierarchy_time_list[i-1]);
                        int time_interval_cur = stoi(bes_realtime_hierarchy_time_list[i]);
                        int interval = cur_time - query_item.search_time();
                        CDEBUG_LOG("cur realtime query interval, time_interval_pre=[%d], time_interval_cur=[%d], interval=[%d]",
                                          time_interval_pre, time_interval_cur,interval);
                        if(interval >= time_interval_pre && interval < time_interval_cur){
                            unordered_set<std::string>& dedup_set = sd_query_dedup_map[bes_realtime_hierarchy_time_list[i]];
                           feed::HierarchyTriggerSignals& hierarchy_signals =sd_realtimequery_hierarchy_signals_map[bes_realtime_hierarchy_time_list[i]];
                            if(dedup_set.find(query_item.query()) == dedup_set.end()){
                                hierarchy_signals.set_signal_type("sd_rt_query_" + bes_realtime_hierarchy_time_list[i] + 's');
                                hierarchy_signals.add_signals(query_item.query());
                                CDEBUG_LOG("realtime query[%s] add to interval [%d]s-[%d]s",query_item.query().c_str(),time_interval_pre,time_interval_cur);
                            }
                            dedup_set.insert(query_item.query());
                        }
                    }
                }
                for(auto& map_pair : sd_realtimequery_hierarchy_signals_map){
                    CDEBUG_LOG("realtimequery_hierarchy_signals_map key:[%s],realtimequery_hierarchy_signals_map val[%s]",
                                     map_pair.first.c_str(),map_pair.second.ShortDebugString().c_str());
                    if(map_pair.second.signals_size() > 0){
                        CDEBUG_LOG("hierarchy_trigger_signals [%s] add [%d] sd query of [%s]s",map_pair.second.signal_type().c_str(), map_pair.second.signals_size(),map_pair.first.c_str());
                        td._hierarchy_trigger_signals.emplace_back(std::move(map_pair.second));
                    }
                }
            }
            // remark    
            if(g_switches_on(enable_retain_remarket_hierarchy_trigger)){
                std::string md5_deviceid = td.aspreq_data.device_id;
                // std::vector<feed::HierarchyTriggerSignals> remarket_hierarchy_signals;
                const feed::feedas::new_dict::z::RemarketHierarchyTriggerDict::V* signal_ptr = NULL;

                if ((signal_ptr = RemarketHierarchyTriggerDict::seek(md5_deviceid.c_str())) != NULL) {
                    for (size_t i = 0; i < signal_ptr->remarked_sinals_size(); ++i) {
                        feed::HierarchyTriggerSignals tmp_trigger_sigal;
                        tmp_trigger_sigal.set_signal_type(signal_ptr->remarked_sinals(i).signal_type().c_str());
                        for (size_t j = 0; j < signal_ptr->remarked_sinals(i).signals_size(); ++j) {
                            std::string tmp_signal = signal_ptr->remarked_sinals(i).signals(j).c_str();
                            tmp_trigger_sigal.add_signals(tmp_signal);
                            CDEBUG_LOG("remarket signal_type[%s] add signal[%s].", tmp_trigger_sigal.signal_type().c_str(), tmp_trigger_sigal.signals(j).c_str());
                        }
                    
                        if (tmp_trigger_sigal.signals().size()>0){
                            CDEBUG_LOG("retain_remarket_hierarchy_trigger[%s] add [%d] remarket_trigger_sinals.", tmp_trigger_sigal.signal_type().c_str(), tmp_trigger_sigal.signals_size());
                            td._hierarchy_trigger_signals.emplace_back(std::move(tmp_trigger_sigal));
                        }
                    }
                }
            }

            //add bes u2i mega model to ann info
            feeduserq_if::FeedUserqRes* u2i_mega_model_uservec_ptr = nullptr;
            std::string u2i_mega_model_user_q_name;
            if(g_switches_on(enable_bes_recall_u2i_mega_model_vec_from_xbox)){
                for(size_t i  = 0; i < td._bes_recall_u2i_mega_model_uservecs.size(); i++){
                    BesAnnInfo* bes_ann_info = adplus_trans_info->mutable_bes_ann_info();
                    BesAnnResult* user_res = bes_ann_info->add_bes_ann_res();

                    if (user_res == NULL) {
                        CDEBUG_LOG("pass mega user annq to adplus_trans_info fail");
                        continue;
                    }

                    user_res->set_bes_ann_q_name(BES_U2I_MEGA_USERVEC_NAME);
                    user_res->mutable_user_vec()->CopyFrom(td._bes_recall_u2i_mega_model_uservecs[i]);

                    CDEBUG_LOG("mega uservec annq name=[%s]", BES_U2I_MEGA_USERVEC_NAME);
                    CDEBUG_LOG("mega uservec [%s]", td._bes_recall_u2i_mega_model_uservecs[i].DebugString().c_str());

                    u2i_mega_model_uservec_ptr = user_res->mutable_user_vec();
                    CDEBUG_LOG("size of u2i mega model user vector for adplus in bes_ann_res is [%d]", 
                        user_res->user_vec().vec_len());
                    if (UL_LOG_DEBUG <= _el_log_level) {
                        bsl::string str_temp;
                        for (int vecidx = 0; vecidx < user_res->user_vec().user_vector_size(); ++vecidx){
                            str_temp.appendf("(%d, %f), ", user_res->user_vec().user_vector(vecidx).idx(), 
                                user_res->user_vec().user_vector(vecidx).weight());
                        }
                        CDEBUG_LOG("u2i mega model user vector for adplus in bes_ann_res is [%s]", str_temp.c_str());
                    }
                    break;
                }

            }

            // 拿到u2i模型用户向量后，获取场景向量，并将用户向量 + 场景向量写入到bes_ann_info中
            if(g_switches_on(enable_bes_recall_u2i_mega_model_scene_vec_from_xbox)){
                feeduserq_if::FeedUserqRes* u2i_mega_model_scenevec_ptr = &(td._bes_recall_u2i_mega_model_scenevecs);
                //添加场景向量, 若查不到用户向量则以场景向量，若查不到场景向量则以用户向量补余
                BesAnnInfo* bes_ann_info = adplus_trans_info->mutable_bes_ann_info();
                BesAnnResult* user_res = bes_ann_info->add_bes_ann_res();
                if(u2i_mega_model_uservec_ptr != nullptr && u2i_mega_model_scenevec_ptr->vec_len() > 0){
                    if (user_res != nullptr) {
                        td._mega_proxy_userscene_cnt0++;
                        user_res->set_bes_ann_q_name(BES_U2I_MEGA_USERVEC_SCENE_NAME);
                        user_res->mutable_user_vec()->CopyFrom(*u2i_mega_model_uservec_ptr);
                        feeduserq_if::FeedUserqRes* user_and_scene_vec = user_res->mutable_user_vec();
                        CDEBUG_LOG("size of u2i mega model user vector for adplus in bes_ann_res is [%d]", 
                        user_and_scene_vec->vec_len());
                        
                        if(user_and_scene_vec->vec_len() == u2i_mega_model_scenevec_ptr->vec_len() && user_and_scene_vec->user_vector_size() == u2i_mega_model_scenevec_ptr->user_vector_size()){
                            for (int vecidx = 0; vecidx < user_and_scene_vec->user_vector_size(); ++vecidx){
                                user_and_scene_vec->mutable_user_vector(vecidx)->set_weight(
                                    user_and_scene_vec->user_vector(vecidx).weight() 
                                    + u2i_mega_model_scenevec_ptr->user_vector(vecidx).weight());
                                CDEBUG_LOG("user_and_scene qname[%s] user_and_scene_vec[%d]=%f, u2i_mega_model_uservec_ptr[%d]=%f, u2i_mega_model_scenevec_ptr[%d]=%f", 
                                    BES_U2I_MEGA_USERVEC_SCENE_NAME, user_and_scene_vec->user_vector(vecidx).idx(), user_and_scene_vec->user_vector(vecidx).weight(),
                                    u2i_mega_model_uservec_ptr->user_vector(vecidx).idx(), u2i_mega_model_uservec_ptr->user_vector(vecidx).weight(),
                                    u2i_mega_model_scenevec_ptr->user_vector(vecidx).idx(), u2i_mega_model_scenevec_ptr->user_vector(vecidx).weight());
                            }
                        }
                    }
                } else if(u2i_mega_model_uservec_ptr != nullptr){
                    if(user_res != nullptr){
                        td._mega_proxy_userscene_cnt1++;
                        user_res->set_bes_ann_q_name(BES_U2I_MEGA_USERVEC_SCENE_NAME);
                        user_res->mutable_user_vec()->CopyFrom(*u2i_mega_model_uservec_ptr);
                        for (int vecidx = 0; vecidx < u2i_mega_model_uservec_ptr->user_vector_size(); ++vecidx){
                            CDEBUG_LOG("user_and_scene qname[%s] user_and_scene_vec[%d]=%f", 
                                        BES_U2I_MEGA_USERVEC_SCENE_NAME, u2i_mega_model_uservec_ptr->user_vector(vecidx).idx(), u2i_mega_model_uservec_ptr->user_vector(vecidx).weight());
                        }
                    }
                } else if( u2i_mega_model_scenevec_ptr->vec_len() > 0){
                    if(user_res != nullptr){
                        td._mega_proxy_userscene_cnt2++;
                        user_res->set_bes_ann_q_name(BES_U2I_MEGA_USERVEC_SCENE_NAME);
                        feeduserq_if::FeedUserqRes* user_and_scene_vec = user_res->mutable_user_vec();
                        user_and_scene_vec->set_vec_len(u2i_mega_model_scenevec_ptr->user_vector_size());
                        for (int vecidx = 0; vecidx < u2i_mega_model_scenevec_ptr->user_vector_size(); ++vecidx){
                            feeduserq_if::UserVector* user_vector = user_and_scene_vec->add_user_vector();
                            CDEBUG_LOG("user_and_scene qname[%s] user_and_scene_vec[%d]=%f", 
                                       BES_U2I_MEGA_USERVEC_SCENE_NAME, u2i_mega_model_scenevec_ptr->user_vector(vecidx).idx(), u2i_mega_model_scenevec_ptr->user_vector(vecidx).weight());
                            user_vector->set_weight(u2i_mega_model_scenevec_ptr->user_vector(vecidx).weight());
                            user_vector->set_idx(vecidx);
                            
                        }
                    }
                }
            }

            // 透传到adplus
            if (g_switches_on(enable_user_understand_signal_xbox)) {
                // 分层触发信号
                for (size_t idx = 0; idx < td._hierarchy_trigger_signals.size(); ++idx) {
                    feed::HierarchyTriggerSignals* trigger_ignal_item = adplus_trans_info->add_hierarchy_trigger_signals();
                    if (trigger_ignal_item == nullptr) {
                        CWARNING_LOG("pass trigger_ignal_item signal_tpe[%s] to adplus_trans_info fail.", 
                            td._hierarchy_trigger_signals[idx].signal_type());
                        break;
                    }
                    trigger_ignal_item->CopyFrom(td._hierarchy_trigger_signals[idx]);
                    CDEBUG_LOG("HierarchyTriggerSignals [%s], size[%lu] add into adplus", trigger_ignal_item->signal_type().c_str(), trigger_ignal_item->signals().size());
                }
                // 新设备信号
                if (g_switches_on(enable_new_device_to_adplus) && td._device_first_pv_interval_days >= 0
                        && td._device_first_pv_interval_days <= PD()->global_params_conf->new_device_signal_max_interval_days()) {
                    // 新设备兜底逻辑，没命中旧设备xobx但能拿到gt_applist的设备id也认为是旧设备。
                    if (g_switches_on(enable_new_device_revise_with_gtapplist) && td._device_first_pv_interval_days == 0) {
                        auto* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*> 
                                (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule)); 
                        if (intent_ctx && intent_ctx->_getui_applist_info.size() > 0) {
                            CWARNING_LOG("change device_first_pv_interval_days from [%d] to -1. getui_applist_info_size[%u]", 
                                td._device_first_pv_interval_days, intent_ctx->_getui_applist_info.size());
                            td._device_first_pv_interval_days = -1;
                        }
                    }
                    // 新设备兜底逻辑，没命中旧设备xobx但能拿到gt_applist的设备id也认为时旧设备。
                    if (g_switches_on(enable_new_device_revise_with_query) && td._device_first_pv_interval_days == 0 
                            && td.bes_wise_query_list.size() > 0) {
                        td._device_first_pv_interval_days = -1;
                        CWARNING_LOG("change device_first_pv_interval_days from [%d] to -1. bes_wise_query_list_size[%u]", 
                            td._device_first_pv_interval_days, td.bes_wise_query_list.size());
                    }
                    if (td._device_first_pv_interval_days >= 0) {
                        feed::HierarchyTriggerSignals* trigger_ignal_item = adplus_trans_info->add_hierarchy_trigger_signals();
                        if (trigger_ignal_item == nullptr) {
                            CWARNING_LOG("pass trigger_ignal_item signal_tpe[%s] to adplus_trans_info fail.", 
                                TRIGGER_SIGANAL_NEW_DEVICE_TYPE_NAME);
                        } else {
                            trigger_ignal_item->set_signal_type(TRIGGER_SIGANAL_NEW_DEVICE_TYPE_NAME);
                            char signal_value[NORMAL_BUFFER_LEN] = {0};
                            snprintf(signal_value, NORMAL_BUFFER_LEN, "%d", td._device_first_pv_interval_days);
                            trigger_ignal_item->add_signals(signal_value);
                            CDEBUG_LOG("new_device signal for adplus is [%s]", trigger_ignal_item->ShortDebugString().c_str());
                        }
                    }
                }
                // CDEBUG_LOG("hierarchy_trigger_signals[%s]", adplus_trans_info->hierarchy_trigger_signals().DebugString().c_str());
                if (UL_LOG_DEBUG <= _el_log_level) {
                    bsl::string str_temp;
                    for (int idx = 0; idx < adplus_trans_info->hierarchy_trigger_signals_size(); ++idx){
                        str_temp.appendf("%s; ", adplus_trans_info->hierarchy_trigger_signals(idx).ShortDebugString().c_str()); 
                    }
                    CDEBUG_LOG("hierarchy_trigger_signals for adplus is [%s]", str_temp.c_str());
                }
            }

            if (g_switches_on(use_feed_graph_user_vec) && td._is_feed_graph_user_vec_valid) {
                int src_id = TD(q_ctx).aspreq_data.src_id[0];
                const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
                if (src_info != NULL){
                    uint32_t feed_graph_user_vec_alive = src_info->src_params().feed_graph_user_vec_alive();
                    if (feed_graph_user_vec_alive == 1) {
                        feed::UserVec* user_res = adplus_trans_info->mutable_feedgraphq_res();
                        if (user_res != NULL) {
                            user_res->CopyFrom(td._feed_graph_user_vec);
                            CDEBUG_LOG("feed_graph user vector size is [%d]", user_res->dim());
                        }
                    }
                }

            }

            if (g_switches_on(use_feed_graph_material_user_vec) && td._is_feed_graph_material_user_vec_valid) {
                feed::UserVec* user_res = adplus_trans_info->mutable_feedgraphq_material_res();
                if (user_res != NULL) {
                    user_res->CopyFrom(td._feed_graph_material_user_vec);
                    CDEBUG_LOG("feedgraphq_material user vector size is [%d]", user_res->dim());
                }
            }

            if (g_switches_on(enable_uid_embed_to_adplus)) {
                int src_id = TD(q_ctx).aspreq_data.src_id[0];
                const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
                if (src_info != NULL){
                    uint32_t uid_embed_alive = src_info->src_params().uid_embed_alive();
                    if (uid_embed_alive == 1) {
                        for (float uid_embed : td.uid_embed_vec) {
                            adplus_trans_info->add_uid_embed_vector(uid_embed);
                        }
                        CDEBUG_LOG("uid embed vector size is [%d]", adplus_trans_info->uid_embed_vector_size());
                    }
                }
            }

            // 电商用户向量
            if (g_switches_on(e_commerce_deepcfq) && td._is_e_commerce_deepcfq_valid) {
                if (src_info != NULL){
                    uint32_t feed_e_commerce_deepcfq_alive = src_info->src_params().feed_e_commerce_deepcfq_alive();
                    if (feed_e_commerce_deepcfq_alive == 1) {
                        feed::UserVec* e_commerce_deepcfq_res = adplus_trans_info->mutable_e_commerce_deepcfq_res();
                        if (e_commerce_deepcfq_res != NULL) {
                            e_commerce_deepcfq_res->CopyFrom(td._e_commerce_deepcfq_res);
                            CDEBUG_LOG("e_commerce_deepcfq user vector size is [%d]", e_commerce_deepcfq_res->dim());
                        }
                    }
                }
            }
        }
    }

    if (g_switches_on(rank_user_model_attention)) {
        for (int i = 0; i < td.attention_result_term_vec.size(); i++) {
            feed_info->add_user_model_attention_term(td.attention_result_term_vec[i].c_str());
            CDEBUG_LOG("feedproxy user_model_attention add att_term[%s]", 
                td.attention_result_term_vec[i].c_str());
        }
    }

    if (g_switches_on(enable_assist_attention) && td._enable_assist_attention) {
        if (td._assist_attention_term_limit > 0) {
            for (size_t i = 0; i < td.assist_attention_rank_info_vec.size(); i++) {
                feed_info->add_user_model_attention_term(td.assist_attention_rank_info_vec[i].term.c_str());
                CDEBUG_LOG("feedproxy user_model_attention add assist term[%s]", 
                    td.assist_attention_rank_info_vec[i].term.c_str());
            }
        }
    }

    if (g_switches_on(add_pa_interest)) {
        CDEBUG_LOG("as_general_trans_info new_interests[%u]", as_general_trans_info->new_interests_size());
    } 

    if (g_switches_on(add_adx_trans) && g_switches_on(adx_blacklist_info)) {
        if (g_switches_on(enable_adx_trade_blacklist) &&
            td.aspreq_data.adx_trade_blacklist.size() > 0) {
            for (std::set<int32_t>::iterator it = td.aspreq_data.adx_trade_blacklist.begin();
            it != td.aspreq_data.adx_trade_blacklist.end(); it++) {
                feed_info->add_adx_trade_blacklist(*it);
                CDEBUG_LOG("feed_info adx trade blacklist add trade_id:[%u]", *it);
                CDEBUG_LOG("feed_info adx trade blacklist add trade_id:[%u]", *it);
            }
        }

        if (g_switches_on(enable_adx_apk_blacklist) &&
            td.aspreq_data.adx_apk_blacklist.size() > 0) {
            for (std::set<std::string>::iterator it = td.aspreq_data.adx_apk_blacklist.begin();
            it != td.aspreq_data.adx_apk_blacklist.end(); it++) {
                feed_info->add_adx_apk_blacklist(*it);
                CDEBUG_LOG("feed_info adx apk blacklist add apk:[%s]", (*it).c_str());
                CDEBUG_LOG("feed_info adx apk blacklist add apk:[%s]", (*it).c_str());
            }
        }
    }

    if (g_switches_on(enable_boost_pv)) {
        as_general_trans_info->set_boost_pv_type(td.boost_pv_type);
    };

    if (g_switches_on(intent_user_locations) && nullptr != intent_ctx->_intentservice_response) {
        as_general_trans_info->mutable_user_locations()->CopyFrom(
                intent_ctx->_intentservice_response->location_response());
        CDEBUG_LOG("trans intent user_locations[%s]",
                as_general_trans_info->user_locations().ShortDebugString().c_str());
    }

    if (g_switches_on(set_intent_info_to_besproxy) && nullptr != intent_ctx->_intentservice_response) {
        if (intent_ctx->_intentservice_response->has_intent_info()) {
            intent_ctx->_intentservice_response->intent_info().SerializeToString(feedproxy_request->mutable_intent_info_binary());
            CDEBUG_LOG("intent_info_binary: %s", feedproxy_request->intent_info_binary());
        }
    }

    // ue threshold trade thr
    src_id = TD(q_ctx).aspreq_data.src_id[0];
    const std::string& ue_threshold_srcids = PD()->global_params_conf->ue_threshold_srcids();
    if (g_switches_on(enable_ue_threshold) && g_switches_on(enable_ue_trade_threshold)
            && is_src_in_config(ue_threshold_srcids, src_id)) {
        for (auto it = td.ue_trade_threshold_map.begin(); it != td.ue_trade_threshold_map.end(); it++) {
            UeTradeThreshold* trade_thr = as_general_trans_info->add_ue_thrade_threshold_list();
            trade_thr->set_trade2(it->first);
            trade_thr->set_thr(it->second);
            CDEBUG_LOG("add ue_thrade_threshold_list to as_general_trans_info, trade[%d], thr[%f].", it->first, it->second);
        }
    }

    if (g_switches_on(enable_bes_device_id_info)) {
        common_info->mutable_bes_device_id_info()->CopyFrom(td.aspreq_data.bes_device_id_info);
        CDEBUG_LOG("add bes_device_id_info[%s]",
                common_info->bes_device_id_info().ShortDebugString().c_str());
        if (td.aspreq_data.dev_tp[0] != '\0') {
            common_info->set_dev_tp(td.aspreq_data.dev_tp);
            CDEBUG_LOG("add dev_tp[%s]", common_info->dev_tp().c_str());
        }
    }

    return REMIX_GO_ON;
}
void bes_sdk_applist_add_iad(QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CFATAL_LOG("q_ctx is null");
        return;
    }
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (intent_ctx == NULL) {
        CFATAL_LOG("intent ctx is null");
        return;
    } 
    ThreadData &td = TD(q_ctx);
    aspreq_data_t& aspreq = td.aspreq_data; 
    std::string bes_use_sdkapplist_add_iad_srcids = "";
    std::string bes_use_sdkapplist_add_iad_appsids = "";
    std::string bes_use_getui_add_iad_srcids = "";
    if (PD()->global_params_conf->has_bes_use_sdkapplist_add_iad_srcids()) {
        bes_use_sdkapplist_add_iad_srcids = PD()->global_params_conf->bes_use_sdkapplist_add_iad_srcids();
    } 
    if (PD()->global_params_conf->has_bes_use_sdkapplist_add_iad_appsids()) {
        bes_use_sdkapplist_add_iad_appsids = PD()->global_params_conf->bes_use_sdkapplist_add_iad_appsids();
    }
    if (PD()->global_params_conf->has_bes_use_getui_add_iad_srcids()) {
        bes_use_getui_add_iad_srcids = PD()->global_params_conf->bes_use_getui_add_iad_srcids();
    } 
    const char* app_sid = aspreq.chargelog[0].app_sid;
    uint32_t src_id = aspreq.src_id[0];
    CDEBUG_LOG("getui_add_iad"); 
    bool is_sdk_access_type_api = (aspreq.os_id == MOB_OS_ID_ANDROID 
        && strncmp(aspreq.chargelog[0].sdk_v, SDK_ACCESS_TYPE_API, strlen(aspreq.chargelog[0].sdk_v)) == 0);
    std::string api_getui_applist_strategy_srcids = PD()->global_params_conf->api_getui_applist_strategy_srcids();
    bool is_api_strategy = is_sdk_access_type_api && is_src_in_config(api_getui_applist_strategy_srcids, src_id);
    if ((g_switches_on(api_not_add_getui_applist) || g_switches_on(api_intersect_getui_applist)) && is_api_strategy) {
        // api流量在前面函数进行过融合，但是api流量iad_id是0，则说明
        // 1. 媒体回传是0，且命中只使用媒体回传的策略
        // 2. 媒体回传非0，命中与合作数据applist取交集的策略
        // 3. 合作数据为0，且命中只使用合作数据的策略
        // 前两种不需要再次融合合作数据，第三种即使融合也仍为0，不需要考虑
        CDEBUG_LOG("api not add getui applist or api intersect getui applist, do nothing");
    } else if (is_src_in_config(bes_use_getui_add_iad_srcids, src_id)
            && g_switches_on(enable_add_getui_applist)) {
        CDEBUG_LOG("add getui iad before: iad_id[%lu]", aspreq.iad_id); 
        yacl::YaclConfPtr<IadApplistConf>& iad_applist_conf = PD()->iad_applist_conf;
        std::map<uint64_t, uint32_t> appid_bid_map;
        for (int i = 0; i < iad_applist_conf->iad_app_conf_size(); ++i) {
            const IadAppConf& iad_app_conf = iad_applist_conf->iad_app_conf(i);
            uint32_t appbit = iad_app_conf.appbit(); 
            if (aspreq.os_id == MOB_OS_ID_ANDROID 
                    && appbit < 64 
                    && iad_app_conf.has_android_app_id()) {
                appid_bid_map.emplace(std::pair<uint64_t, uint32_t>(iad_app_conf.android_app_id(), appbit));
                CDEBUG_LOG("add getui bid_map android_app_id[%lu] bidid[%u]", iad_app_conf.android_app_id(), appbit); 
            } else if (aspreq.os_id == MOB_OS_ID_IPHONE 
                    && appbit < 64 
                    && iad_app_conf.has_ios_app_id()) {
                appid_bid_map.emplace(std::pair<uint64_t, uint32_t>(iad_app_conf.ios_app_id(), appbit));
                CDEBUG_LOG("add getui bid_map ios_app_id[%lu] bidid[%u]", iad_app_conf.ios_app_id(), appbit); 
            }
        }
        for (size_t i = 0; i < intent_ctx->_getui_applist.size(); ++i) {
            uint64_t appid = intent_ctx->_getui_applist[i];
            const auto& iter = appid_bid_map.find(appid);
            if (iter == appid_bid_map.end()) {
                continue;
            }
            uint32_t appbit = iter->second;
            td.aspreq_data.iad_id = td.aspreq_data.iad_id | ((uint64_t) 1) << appbit;
            CDEBUG_LOG("chage iad_id by getui applist: bid[%u] appid[%lu]", appbit, appid);
            td._getui_applist_num += 1;
        }
        // 第0位为是否有效标志位
        if (td.aspreq_data.iad_id != 0) {
            td.aspreq_data.iad_id = td.aspreq_data.iad_id | ((uint64_t) 1);
            td._getui_applist_flag = 1;
        }
        CDEBUG_LOG("add getui iad after: iad_id[%lu]", aspreq.iad_id); 
        CDEBUG_LOG("getui applist flag is [%u]", td._getui_applist_flag);
        CDEBUG_LOG("getui applist num is [%u]", td._getui_applist_num); 
    }
    CDEBUG_LOG("sdkapplist_add_iad is on and iad_id=0"); 
    if (is_src_in_config(bes_use_sdkapplist_add_iad_srcids, src_id)
            || is_string_in_config(bes_use_sdkapplist_add_iad_appsids, app_sid)
            || g_switches_on(enable_add_mtj_xbox_suffix)) {
        CDEBUG_LOG("add iad before: iad_id[%lu]", aspreq.iad_id); 
        yacl::YaclConfPtr<IadApplistConf>& iad_applist_conf = PD()->iad_applist_conf;
        std::map<uint64_t, uint32_t> appid_bid_map;
        for (int i = 0; i < iad_applist_conf->iad_app_conf_size(); ++i) {
            const IadAppConf& iad_app_conf = iad_applist_conf->iad_app_conf(i);
            uint32_t appbit = iad_app_conf.appbit(); 
            if (aspreq.os_id == MOB_OS_ID_ANDROID 
                    && appbit < 64 
                    && iad_app_conf.has_android_app_id()) {
                appid_bid_map.insert(std::pair<uint64_t, uint32_t>(iad_app_conf.android_app_id(), appbit));
                CDEBUG_LOG("add bid_map android_app_id[%lu] bidid[%u]", iad_app_conf.android_app_id(), appbit); 
            } else if (aspreq.os_id == MOB_OS_ID_IPHONE 
                    && appbit < 64 
                    && iad_app_conf.has_ios_app_id()) {
                appid_bid_map.insert(std::pair<uint64_t, uint32_t>(iad_app_conf.ios_app_id(), appbit));
                CDEBUG_LOG("add bid_map ios_app_id[%lu] bidid[%u]", iad_app_conf.ios_app_id(), appbit); 
            }
        }
        for (size_t i = 0; i < td.applist_from_sdklog_vec.size(); ++i) {
            uint64_t appid = td.applist_from_sdklog_vec[i];
            const auto& iter = appid_bid_map.find(appid);
            if (iter == appid_bid_map.end()) {
                continue;
            }
            uint32_t appbit = appid_bid_map[appid];
            td.aspreq_data.iad_id = td.aspreq_data.iad_id | ((uint64_t) 1) << appbit;
            CDEBUG_LOG("chage iad_id: bid[%u] appid[%lu]", appbit, appid);
            td._mtj_applist_num += 1;
        }
        // 第0位为是否有效标志位
        if (td.aspreq_data.iad_id != 0) {
            td.aspreq_data.iad_id = td.aspreq_data.iad_id | ((uint64_t) 1);
            td._mtj_applist_flag = 1;
        }
        CDEBUG_LOG("add iad after: iad_id[%lu]", aspreq.iad_id); 
        CDEBUG_LOG("mtj applist flag is [%u]", td._mtj_applist_flag);
        CDEBUG_LOG("mtj applist num is [%u]", td._mtj_applist_num); 
    }
}
void bes_sdk_access_type_add_iad(QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CFATAL_LOG("q_ctx is null");
        return;
    }
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (intent_ctx == NULL) {
        CFATAL_LOG("intent ctx is null");
        return;
    } 
    ThreadData &td = TD(q_ctx);
    aspreq_data_t& aspreq = td.aspreq_data; 
    std::string bes_use_getui_add_iad_srcids = "";
    if (PD()->global_params_conf->has_bes_use_getui_add_iad_srcids()) {
        bes_use_getui_add_iad_srcids = PD()->global_params_conf->bes_use_getui_add_iad_srcids();
    } 
    const char* app_sid = aspreq.chargelog[0].app_sid;
    uint32_t src_id = aspreq.src_id[0];
    CDEBUG_LOG("bes_api_getui_add_iad"); 
    CDEBUG_LOG("bes api os_id[%lu] sdk_v[%s]",  td.aspreq_data.os_id, td.aspreq_data.chargelog[0].sdk_v); 
    if (is_src_in_config(bes_use_getui_add_iad_srcids, src_id)
            &&  td.aspreq_data.os_id == MOB_OS_ID_ANDROID && strcmp(td.aspreq_data.chargelog[0].sdk_v,SDK_ACCESS_TYPE_API) == 0) {
        CDEBUG_LOG("bes api add getui iad before: iad_id[%lu]", aspreq.iad_id);

        std::string api_getui_applist_strategy_srcids = PD()->global_params_conf->api_getui_applist_strategy_srcids();
        bool is_api_strategy = is_src_in_config(api_getui_applist_strategy_srcids, src_id);
        // 进行实验，测试仅使用媒体回传applist的效果
        if (g_switches_on(api_not_add_getui_applist) && is_api_strategy) {
            CDEBUG_LOG("api not add getui applist");
            return;
        }

        // 仅使用合作数据，原iad_id置为0
        if (g_switches_on(api_just_use_getui_applist) && is_api_strategy) {
            aspreq.iad_id = 0;
            CDEBUG_LOG("api just use getui applist, set iad_id[%lu]", aspreq.iad_id);
        }

        yacl::YaclConfPtr<IadApplistConf>& iad_applist_conf = PD()->iad_applist_conf;
        std::map<uint64_t, uint32_t> appid_bid_map;
        for (int i = 0; i < iad_applist_conf->iad_app_conf_size(); ++i) {
            const IadAppConf& iad_app_conf = iad_applist_conf->iad_app_conf(i);
            uint32_t appbit = iad_app_conf.appbit(); 
            if (aspreq.os_id == MOB_OS_ID_ANDROID 
                    && appbit < 64 
                    && iad_app_conf.has_android_app_id()) {
                appid_bid_map.emplace(std::pair<uint64_t, uint32_t>(iad_app_conf.android_app_id(), appbit));
                CDEBUG_LOG("bes api add getui bid_map android_app_id[%lu] bidid[%u]", iad_app_conf.android_app_id(), appbit); 
            } else if (aspreq.os_id == MOB_OS_ID_IPHONE 
                    && appbit < 64 
                    && iad_app_conf.has_ios_app_id()) {
                appid_bid_map.emplace(std::pair<uint64_t, uint32_t>(iad_app_conf.ios_app_id(), appbit));
                CDEBUG_LOG("bes api add getui bid_map ios_app_id[%lu] bidid[%u]", iad_app_conf.ios_app_id(), appbit); 
            }
        }

        uint64_t new_iad_id = 0;
        for (size_t i = 0; i < intent_ctx->_getui_applist.size(); ++i) {
            uint64_t appid = intent_ctx->_getui_applist[i];
            const auto& iter = appid_bid_map.find(appid);
            if (iter == appid_bid_map.end()) {
                continue;
            }

            uint32_t appbit = iter->second;

            // api流量只有媒体回传与合作数据均显示已安装，才认为已安装
            if (g_switches_on(api_intersect_getui_applist) && is_api_strategy) {
                uint32_t bit_idx = appbit & REALTIME_APP_IAD_ID_POS_MASK;
                new_iad_id |= aspreq.iad_id & (1ul << bit_idx);
                continue;
            }

            td.aspreq_data.iad_id = td.aspreq_data.iad_id | ((uint64_t) 1) << appbit;
            CDEBUG_LOG("bes api chage iad_id by getui applist: bid[%u] appid[%lu]", appbit, appid);
        }

        if (g_switches_on(api_intersect_getui_applist) && is_api_strategy) {
            aspreq.iad_id = new_iad_id;
            CDEBUG_LOG("api intersect getui applist, iad_id[%lu]", aspreq.iad_id);
        }

        // 第0位为是否有效标志位
        if (td.aspreq_data.iad_id != 0) {
            td.aspreq_data.iad_id = td.aspreq_data.iad_id | ((uint64_t) 1);
        }
        CDEBUG_LOG("bes api add getui iad after: iad_id[%lu]", aspreq.iad_id); 
    }
}

remix_ret_t FeedProxyProcessModule::make_pamixer_request(QueryContext* q_ctx,
        feed::feedproxy::FeedProxyRequest* feedproxy_request,
        UpinProcessQueryCtx* upin_ctx,
        KaiwuProcessQueryCtx* kaiwu_ctx)
{
    if (!q_ctx || !feedproxy_request || !upin_ctx || !kaiwu_ctx) {
       return REMIX_ERROR;
    }
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (intent_ctx == NULL) {
        CFATAL_LOG("intent ctx is null");
        return REMIX_ERROR;
    }

    ThreadData& td = TD(q_ctx);
    const aspreq_data_t& aspreq = td.aspreq_data;

    // PamixerInfo
    feed::feedproxy::PamixerInfo* pamixer_info = feedproxy_request->mutable_pamixer_info();
    CHECK_WARNING_RETURN_REMIX(pamixer_info);

    // search_id
    std::string* mutable_search_id = pamixer_info->mutable_search_id();
    unsigned long long search_id = aspreq.qid_64;
    base::string_printf(mutable_search_id, "%016llx", search_id);
    // flow_type
    pamixer_info->set_flow_type((pa::dsp::interface::FlowType)aspreq.pa_flow_type);
    // os
    if (aspreq.os_id == MOB_OS_ID_IPHONE) {
        pamixer_info->set_os(pa::dsp::interface::IOS);
    } else if (aspreq.os_id == MOB_OS_ID_ANDROID) {
        pamixer_info->set_os(pa::dsp::interface::ANDROID);
    } else if (aspreq.os_id == MOB_OS_ID_WINDOWS){
        pamixer_info->set_os(pa::dsp::interface::WINDOWS);
    } else {
        pamixer_info->set_os(pa::dsp::interface::UNKNOWN_OS);
    }

    // device_type
    pamixer_info->set_device_type(pa::dsp::interface::PHONE);
    // network
    if (aspreq.nettype == MOB_NET_TYPE_WIFI) {
        pamixer_info->set_network(pa::dsp::interface::WIFI);
    } else if (aspreq.nettype == MOB_NET_TYPE_2G) {
        pamixer_info->set_network(pa::dsp::interface::CELL_2G);
    } else if (aspreq.nettype == MOB_NET_TYPE_3G) {
        pamixer_info->set_network(pa::dsp::interface::CELL_3G);
    } else if (aspreq.nettype == MOB_NET_TYPE_4G) {
        pamixer_info->set_network(pa::dsp::interface::CELL_4G);
    } else {
        pamixer_info->set_network(pa::dsp::interface::UNKNOWN_NETWORK);
    }

    // ad_type
    pamixer_info->set_ad_type(pa::dsp::interface::FEED);
    // ip
    pamixer_info->set_ip(aspreq.user_ip);
    //keyword_list
    add_kt_feature(q_ctx, pamixer_info);
    // edu
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        // education
        if (intent_ctx->_kaiwu_education != 0) {
            if (intent_ctx->_kaiwu_education == KAIWU_EDU_PROF_GAOZHONG) {
                pamixer_info->set_edu(pa::dsp::interface::SENIOR);
            } else if (intent_ctx->_kaiwu_education == KAIWU_EDU_PROF_DAZHUAN) {
                pamixer_info->set_edu(pa::dsp::interface::BACHELOR);
            } else if (intent_ctx->_kaiwu_education == KAIWU_EDU_PROF_DAXUE) {
                pamixer_info->set_edu(pa::dsp::interface::MASTER);
            } else {
                pamixer_info->set_edu(pa::dsp::interface::UNKNOWN_EDU);
            }
            CDEBUG_LOG("pamixer set education %d", pamixer_info->edu());
        }
    } else {
        // education
        if (kaiwu_ctx->_kaiwu_education != 0) {
            if (kaiwu_ctx->_kaiwu_education == KAIWU_EDU_PROF_GAOZHONG) {
                pamixer_info->set_edu(pa::dsp::interface::SENIOR);
            } else if (kaiwu_ctx->_kaiwu_education == KAIWU_EDU_PROF_DAZHUAN) {
                pamixer_info->set_edu(pa::dsp::interface::BACHELOR);
            } else if (kaiwu_ctx->_kaiwu_education == KAIWU_EDU_PROF_DAXUE) {
                pamixer_info->set_edu(pa::dsp::interface::MASTER);
            } else {
                pamixer_info->set_edu(pa::dsp::interface::UNKNOWN_EDU);
            }
            CDEBUG_LOG("pamixer set education %d", pamixer_info->edu());
        }
    }

    // ad_req_num
    pamixer_info->set_ad_req_num(PD()->pamixer_conf->ad_req_num());
    CDEBUG_LOG("ad_req_num[%u]", PD()->pamixer_conf->ad_req_num());
    // app_pkg_name
    CDEBUG_LOG("pamixer set deeplink info: app_pkg_name[%s], os_version[%s], app_version[%s]",
        aspreq.app_pkg_name, aspreq.android_version, aspreq.app_version);
    pamixer_info->set_app_pkg_name(aspreq.app_pkg_name);
    // os_version
    pamixer_info->set_os_version(aspreq.android_version);
    CDEBUG_LOG("pamixer set deeplink device_id[%s]", aspreq.device_id);
    // device_id
    pamixer_info->set_device_id(aspreq.device_id);

    // ad_filter
    add_ad_filter(q_ctx, pamixer_info);

    add_shown_adinfo(q_ctx, pamixer_info);

    // kaiwu_rt_tags, kaiwu_it_tags, kaiwu_lookalike_crowds, kaiwu_kt_list, pa_user_profile
    if (g_switches_on(pa_feature_from_kaiwu4nad) && aspreq.pa_feature_from_kaiwu4nad) {
        add_kaiwu_features(q_ctx, pamixer_info);
    }

    // add search keyword list
    if (FLAGS_enable_pa_search_keyword && g_switches_on(pa_search_keyword)) {
        add_search_keyword(q_ctx, pamixer_info);
    }

    // intent_keywords_info_list
    if (FLAGS_enable_pa_intent) {
        if (!g_switches_on(use_kg_service)) {
            add_as_intent_keywords(q_ctx, pamixer_info);
        }
    }

    // add ori interest list
    if (g_switches_on(pa_ori_interest) && g_switches_on(pa_otpa_fea_to_proxy)) {
        CDEBUG_LOG("add ori interest to request");
        add_upin_interest(q_ctx, pamixer_info);
    }

    // content_page_feature
    if (g_switches_on(pa_content_page)) {
        pa::dsp::interface::ContentPageData* cpd = pamixer_info->mutable_content_page_feature();
        CHECK_WARNING_RETURN_REMIX(cpd);
        cpd->set_nid(aspreq.article_id);
        CDEBUG_LOG("pamixer set article id: [%lu]", aspreq.article_id);
        for (size_t i = 0; i < aspreq.pa_product_list.size(); i++) {
            cpd->add_matched_product_list(aspreq.pa_product_list[i]);
            CDEBUG_LOG("pamixer add product id: [%lu]", aspreq.pa_product_list[i]);
        }
    }

    // mobile_model
    pamixer_info->set_mobile_model(aspreq.mobile_model);
    pamixer_info->set_operator_type(aspreq.operator_type);
    CDEBUG_LOG("pamixer set mobile_model is [%s], operator_type is [%s]",
            aspreq.mobile_model, aspreq.operator_type);

    // trade_id & income_id
    if (g_switches_on(enable_pa_mixer_trade_income_fea)) {
        if (upin_ctx != NULL) {
            const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
            // 用户行业信息
            pamixer_info->set_trade_id(wise_dt_attr_info.trade_id);
            CDEBUG_LOG("set trade_id [%lu]", pamixer_info->trade_id());
            // 用户收入信息
            pamixer_info->set_income_id(wise_dt_attr_info.income_id);
            CDEBUG_LOG("set income_id [%lu]", pamixer_info->income_id());
        }
    }

    if (g_switches_on(pa_pdsq_userfea)) {
        // wadptid & wbwsid & wbwsver & wpt &wspeed & charge_name
        CDEBUG_LOG("DYNC_pa_pdsq_userfea is on");
        pamixer_info->set_wadptid(aspreq.phone_id);
        pamixer_info->set_wbwsid(aspreq.browser_id);
        pamixer_info->set_wbwsver(aspreq.browser_version);
        pamixer_info->set_wpt(aspreq.pt_id);
        pamixer_info->set_wspeed(aspreq.mob_speed);
        pamixer_info->set_charge_name(aspreq.charge_name);
        CDEBUG_LOG("pamixer_req set: wadptid[%d],wbwsid[%d],wbwsver[%s],wpt[%d],wspeed[%d],cn[%s]",
            pamixer_info->wadptid(), pamixer_info->wbwsid(), pamixer_info->wbwsver().c_str(), pamixer_info->wpt(),
            pamixer_info->wspeed(), pamixer_info->charge_name().c_str());

        // refer & ua & ui_url & coordinate
        if (g_switches_on(pa_pdsq_userfea_2)) {
            CDEBUG_LOG("DYNC_pa_pdsq_userfea_2 is on");
            pamixer_info->set_refer(aspreq.refer);
            pamixer_info->set_ua(aspreq.mob_ua);
            pamixer_info->set_ui_url(aspreq.ui_url);
            pamixer_info->set_coordinate(aspreq.mob_coordinate);
            CDEBUG_LOG("pamixer_req set: refer[%s],ua[%s],ui_url[%s],coordinate[%s]",
                pamixer_info->refer().c_str(), pamixer_info->ua().c_str(), pamixer_info->ui_url().c_str(),
                pamixer_info->coordinate().c_str());
        }

        if (upin_ctx != NULL) {
            // query_profile
            const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
            pamixer_info->set_query_profile(wise_dt_attr_info.query_profile);
            CDEBUG_LOG("pamixer_req set: query_profile[%s]", pamixer_info->query_profile().c_str());
        }

        // gs_wise_session_seq
        char session_buf[SESS_SEQBUF_SIZE] = { 0 };
        int ret = get_gs_wise_session_seq(q_ctx, session_buf, SESS_SEQBUF_SIZE);
        if (0 == ret) {
            pamixer_info->set_gs_wise_session_seq(session_buf);
            CDEBUG_LOG("pamixer_req set: gs_wise_session_seq[%s]", pamixer_info->gs_wise_session_seq().c_str());
        }

        // gs_wise_term_list
        char session_buf_2[SESS_SEQBUF_SIZE] = { 0 };
        ret = get_gs_wise_term_list(q_ctx, session_buf_2, SESS_SEQBUF_SIZE, TERM_LIST_NEED_NUM);
        if (0 == ret) {
            pamixer_info->set_gs_wise_term_list(session_buf_2);
            CDEBUG_LOG("pamixer_req set: gs_wise_term_list[%s]", pamixer_info->gs_wise_term_list().c_str());
        }
    }
    // 为pamixer下发PDSQ所需的user特征 --end
    // 对部分appsid使用sdk数据进行补充，主要用于爱奇艺离线安装数据
    if (aspreq.iad_id != 0) {
        td._sdk_applist_flag = 1;
        for (int pos = 1; pos < sdk_app_max_num; pos++) {
            uint64_t tmp = aspreq.iad_id & ((uint64_t) 1) << pos;
            if (tmp != 0) {
                td._sdk_applist_num += 1;
            }
        }
        CDEBUG_LOG("sdk applist flag is [%u], num is [%u]", td._sdk_applist_flag, td._sdk_applist_num);
    }
    if (g_switches_on(enable_sdk_access_type_api) && aspreq.iad_id != 0) {
        bes_sdk_access_type_add_iad(q_ctx);   
    }
    if (aspreq.iad_id == 0) {
        bes_sdk_applist_add_iad(q_ctx);   
    }
    // iad_id App 探测
    pamixer_info->set_iad_id(aspreq.iad_id);
    CDEBUG_LOG("pamixer set iad_id [%lu]", pamixer_info->iad_id());

    pamixer_info->set_app_interaction_type(aspreq.action_type);
    CDEBUG_LOG("pamixer set app_interaction_type:%d", pamixer_info->app_interaction_type());

   return REMIX_GO_ON;
}

im::remix::remix_ret_t FeedProxyProcessModule::make_filter_q_cache_info(im::remix::QueryContext* q_ctx,
        feed::feedproxy::FeedProxyRequest* feedproxy_request) {
    CHECK_STAT((q_ctx != NULL && feedproxy_request != NULL),
            im::remix::REMIX_ERROR, "empty q_ctx or feedproxy_request");
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("td.filter_cache_read size[%d]", td.filter_cache_read.size());
    if (td.filter_cache_read.size() > 0) {
        feed::feedproxy::QCacheInfo* filter_cache_info = feedproxy_request->mutable_filter_cache_info();
        if (!filter_cache_info) {
             CFATAL_LOG("mutable_filter_cache_info failed");
             return im::remix::REMIX_ERROR;
        }
        
        for (auto& item : td.filter_cache_read) {
            if (!g_switches_on(enable_add_q_cache_monitor)) {
                feed::feedproxy::CacheAdInfo* adinfo = filter_cache_info->add_ad_list();
                if (!adinfo) {
                    CFATAL_LOG("add_ad_list failed");
                    continue;
                }
                adinfo->set_unit_id(item.unit_id);
                adinfo->set_idea_id(item.idea_id);
                CDEBUG_LOG("loop filter_cache_read, idea_id[%d], unit_id[%d]", item.idea_id, item.unit_id);
                if (g_switches_on(enable_add_q_cache_time)){
                    uint64_t now_time = get_us_time();
                    uint64_t time_interval = (now_time - item.timestamp) / US_TRANS_SECONDS;
                    adinfo->set_time_interval(time_interval);
                    CDEBUG_LOG("now time[%lu], cache time[%lu]", now_time, item.timestamp);                    
                }
            } else {
                if (td.filter_cache_unit_monitor_set.find(item.unit_id) == td.filter_cache_unit_monitor_set.end()) {
                    CDEBUG_LOG("filter_cache_unit_monitor_set not find unit_id[%lu]", item.unit_id);
                    td.filter_cache_unit_monitor_set.insert(item.unit_id);
                }
                if (td.filter_cache_idea_monitor_set.find(item.idea_id) == td.filter_cache_idea_monitor_set.end()) {
                    CDEBUG_LOG("filter_cache_idea_monitor_set not find idea_id[%lu]", item.idea_id);
                    td.filter_cache_idea_monitor_set.insert(item.idea_id);
                }
            }
        }
    }

    CDEBUG_LOG("td.qcache_read size[%d]", td.qcache_read.size());
    if (td.qcache_read.size() > 0) {
        feed::feedproxy::QCacheInfo* qcache_info = feedproxy_request->mutable_qcache_info();
        if (!qcache_info) {
             CFATAL_LOG("mutable_qcache_info failed");
             return im::remix::REMIX_ERROR;
        }
        for (auto& item : td.qcache_read) {
            feed::feedproxy::CacheAdInfo* adinfo = qcache_info->add_ad_list();
            if (!adinfo) {
                 CFATAL_LOG("add_ad_list failed");
                 continue;
            }
            adinfo->set_idea_id(item.idea_id);
            adinfo->set_unit_id(item.unit_id);
            CDEBUG_LOG("loop qcache_read, idea_id[%d], unit_id[%d]", item.idea_id, item.unit_id);
        }
    }
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t FeedProxyProcessModule::make_cache_info(im::remix::QueryContext* q_ctx,
        feed::feedproxy::FeedProxyRequest* feedproxy_request) {
    CHECK_STAT((q_ctx != NULL && feedproxy_request != NULL),
            im::remix::REMIX_ERROR, "empty q_ctx or feedproxy_request");
    ThreadData& td = TD(q_ctx);

    if (!g_switches_on(cache_info_split)) {
        if (g_switches_on(cache_info)) {
            CDEBUG_LOG("td.filter_cache_read size[%d]", td.filter_cache_read.size());
            if (td.filter_cache_read.size() > 0) {
                feed::feedproxy::QCacheInfo* filter_cache_info = feedproxy_request->mutable_filter_cache_info();
                if (!filter_cache_info) {
                     CFATAL_LOG("mutable_filter_cache_info failed");
                     return im::remix::REMIX_ERROR;
                }
                
                for (auto& item : td.filter_cache_read) {
                    feed::feedproxy::CacheAdInfo* adinfo = filter_cache_info->add_ad_list();
                    if (!adinfo) {
                        CFATAL_LOG("add_ad_list failed");
                        continue;
                    }
                    adinfo->set_unit_id(item.unit_id);
                    adinfo->set_idea_id(item.idea_id);
                    CDEBUG_LOG("loop filter_cache_read, idea_id[%d], unit_id[%d]", item.idea_id, item.unit_id);
                }
            }

            CDEBUG_LOG("td.qcache_read size[%d]", td.qcache_read.size());
            if (td.qcache_read.size() > 0) {
                feed::feedproxy::QCacheInfo* qcache_info = feedproxy_request->mutable_qcache_info();
                if (!qcache_info) {
                     CFATAL_LOG("mutable_qcache_info failed");
                     return im::remix::REMIX_ERROR;
                }
                for (auto& item : td.qcache_read) {
                    feed::feedproxy::CacheAdInfo* adinfo = qcache_info->add_ad_list();
                    if (!adinfo) {
                         CFATAL_LOG("add_ad_list failed");
                         continue;
                    }
                    adinfo->set_idea_id(item.idea_id);
                    adinfo->set_unit_id(item.unit_id);
                    CDEBUG_LOG("loop qcache_read, idea_id[%d], unit_id[%d]", item.idea_id, item.unit_id);
                }
            }
        } 
    }
    
    if (!g_switches_on(close_refresh_cache)) {
        CacheInfo* cache_info = feedproxy_request->mutable_cache_info();
        if (!cache_info) {
            CFATAL_LOG("mutable_cache_info failed");
            return im::remix::REMIX_ERROR;
        }

        for (size_t i = 0; i < td.cache_info.size(); ++i) {
            CacheItem& cache_item = td.cache_info[i];
            for (std::list<uint64_t>::iterator it = cache_item.ideaid_list.begin();
                    it != cache_item.ideaid_list.end(); ++it) {
                cache_info->add_ideaid_list(*it);
                CDEBUG_LOG("add cache ideaid[%lu]", *it);
            }
            for (std::list<uint64_t>::iterator it = cache_item.unitid_list.begin();
                    it != cache_item.unitid_list.end(); ++it) {
                cache_info->add_unitid_list(*it);
                CDEBUG_LOG("add cache unitid[%lu]", *it);
            }
        }
    }
    return im::remix::REMIX_GO_ON;
}

remix_ret_t FeedProxyProcessModule::make_geed_request(QueryContext* q_ctx,
    feed::feedproxy::FeedProxyRequest* feedproxy_request,
        UpinProcessQueryCtx* upin_ctx,
        KaiwuProcessQueryCtx* kaiwu_ctx) {
    if (!q_ctx || !feedproxy_request || !upin_ctx || !kaiwu_ctx) {
       return REMIX_ERROR;
    }
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (intent_ctx == NULL) {
        CFATAL_LOG("intent ctx is null");
        return REMIX_ERROR;
    }
    ThreadData& td = TD(q_ctx);
    const aspreq_data_t& aspreq = td.aspreq_data;
    // GeedInfo
    feed::feedproxy::GeedInfo* geed_info = feedproxy_request->mutable_geed_info();
    if (g_switches_on(afd_log_id)) {
        geed_info->set_log_id(aspreq.afd_log_id);
    }

    if (g_switches_on(new_go_gd)) {
	//强制go_gd=0不请求GD，由上游AFD来控制
        if (aspreq.go_gd == 0) {
            CDEBUG_LOG("geed not to gd");
            geed_info->set_flow_type(geed::assist::FLOWTYPE_UNKNOW);
            return REMIX_GO_ON;
        } else if (g_switches_on(geed_bes)) {
            CDEBUG_LOG("geed to bes flow type");
        } else {
            geed_info->set_flow_type(geed::assist::FLOWTYPE_UNKNOW);
            return REMIX_GO_ON;
        }
    } else {
        if (g_switches_on(geed_bes)) {
            //bes流量也接入GD
            CDEBUG_LOG("geed to bes flow type");
        } else {
            geed_info->set_flow_type(geed::assist::FLOWTYPE_UNKNOW);
            return REMIX_GO_ON;
        }
    }
    
    // flow_type
    geed_info->set_flow_type((geed::assist::FlowType)aspreq.gd_flow_type);
    //ad_count
    for (int i = 0; i < aspreq.src_num && i < MAX_SRC_NUM; i++) {
        geed_info->add_ad_count(aspreq.req_num[i]);
    }
    // client_type
    if (aspreq.is_app_req) {
        geed_info->set_client_type(geed::assist::CLIENTTYPE_APP);
    } else if (aspreq.is_wap_req) {
        geed_info->set_client_type(geed::assist::CLIENTTYPE_WAP);
    } else {
        geed_info->set_client_type(geed::assist::CLIENTTYPE_UNKNOW);
    }
    // place_id
    geed_info->set_place_id(aspreq.place_id);
    // tuid
    geed_info->set_tuid(aspreq.chargelog_field.tu);
    // ctk
    geed_info->set_ctk(aspreq.chargelog_field.ctk);

    //news_attention&tags
    geed_info->set_news_attention(aspreq.news_attention);
    geed_info->set_tags(aspreq.video_tag);

    //geed add user lbs info
    geed_info->set_gps(aspreq.encoded_gps);
    
    //geed add bdapp_query
    if (g_switches_on(geed_add_bdapp_query)) {
        geed_info->set_bdapp_query(aspreq.bdapp_query);
        CDEBUG_LOG("geed request add bdapp_query[%s]", aspreq.bdapp_query);
    }

    //多广告位分润
    for (int src_idx = 0; src_idx < aspreq.src_num && src_idx < MAX_SRC_NUM; ++src_idx) {
        if (aspreq.chargelog[src_idx].valid == 1) {
            geed_info->add_tuids(aspreq.chargelog[src_idx].tu);
            geed_info->add_ctks(aspreq.chargelog[src_idx].ctk);
        } else {
            //无效时设置空值，保证数据和 src_id 一一对应
            geed_info->add_tuids("");
            geed_info->add_ctks("");
        }
    }

    //广协IP地址
    if (g_switches_on(intent_cca_ip)) {
        std::string str_cca_hit_givt;
        anytype_to_string(td.cca_hit_givt, str_cca_hit_givt);
        geed::assist::PairInfo* pair_info = geed_info->add_user_schemas();
        if (pair_info != NULL) {
            pair_info->set_key("cca_hit_givt");
            pair_info->set_value(str_cca_hit_givt.c_str());
        }
        if (td.cca_pid != 0) {
            std::string str_cca_pid;
            anytype_to_string(td.cca_pid, str_cca_pid);
            geed::assist::PairInfo* pair_info = geed_info->add_user_schemas();
            if (pair_info != NULL) {
                pair_info->set_key("cca_pid");
                pair_info->set_value(str_cca_pid.c_str());
            }
        }
        if (td.cca_cid != 0) {
            std::string str_cca_cid;
            anytype_to_string(td.cca_cid, str_cca_cid);
            geed::assist::PairInfo* pair_info = geed_info->add_user_schemas();
            if (pair_info != NULL) {
                pair_info->set_key("cca_cid");
                pair_info->set_value(str_cca_cid.c_str());
            }
        }
    }

    //广协IP对应地域码
    if (g_switches_on(enable_ipdx_support_other_pidcid)) {
        if (td.cca_other_pid != 0) {
            std::string str_cca_other_pid;
            anytype_to_string(td.cca_other_pid, str_cca_other_pid);
            geed::assist::PairInfo* pair_info = geed_info->add_user_schemas();
            if (pair_info != NULL) {
                pair_info->set_key("cca_other_pid");
                pair_info->set_value(str_cca_other_pid.c_str());
                CDEBUG_LOG("ipdx otherpid set pair_info for pid[%s]", str_cca_other_pid);
            }

            std::string str_cca_other_cid;
            anytype_to_string(td.cca_other_cid, str_cca_other_cid);
            geed::assist::PairInfo* pair_info_cid = geed_info->add_user_schemas();
            if (pair_info_cid != NULL) {
                pair_info_cid->set_key("cca_other_cid");
                pair_info_cid->set_value(str_cca_other_cid.c_str());
                CDEBUG_LOG("ipdx otherpid set pair_info_cid for cid[%s]", str_cca_other_cid);
            }
        }
    }

    if (g_switches_on(enable_pass_feed_prev_fc)) {
        int feed_prev_fc = TD(q_ctx).aspreq_data.feed_prev_fc;
        if (feed_prev_fc > 0) {
            geed::assist::PairInfo* pair_info = geed_info->add_user_schemas();
            if (pair_info != NULL) {
                std::string str_feed_prev_fc;
                anytype_to_string(feed_prev_fc, str_feed_prev_fc);
                pair_info->set_key("feed_prev_fc");
                pair_info->set_value(str_feed_prev_fc.c_str());
                CDEBUG_LOG("set feed_prev_fc %s to Geed", str_feed_prev_fc.c_str());
            }
        }
    }

    // gd_user_freq_info
    geed_info->set_user_freq(aspreq.gd_order_freq);
    // gd_trage_freq_info
    geed_info->set_trade_freq(aspreq.gd_trade_freq);
    // gd_ext_info
    if (g_switches_on(add_geed_ext_info)) {
        geed_info->set_ext_info(aspreq.gd_ext_info);
    }
    // dislike_ad
    geed_info->set_dislike_ad(aspreq.user_dislike_ad.c_str());
    // experiment_id_list
    geed_info->set_experiment_id_list(aspreq.new_eid);

    uint32_t src_id = td.aspreq_data.src_id[0];
    const SrcGeedDesc* src_geed_desc = PD()->get_src_geed_desc(src_id);

    // user_interest
    wise_dt_attr_info_t dt_attr_info_t = upin_ctx->get_wise_dt_attr_info();
    kaiwu_attr_t kaiwu_attr_info_t;
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        kaiwu_attr_info_t = intent_ctx->_kaiwu_attr;
    } else {
        kaiwu_attr_info_t = kaiwu_ctx->get_kaiwu_attr_t();
    }

    if (!g_switches_on(new_gd_interest)) {
        if (g_switches_on(geed_interest_weight) && src_geed_desc != NULL) {
            for (int i = 0; i < dt_attr_info_t.dt_interest_vector.size(); ++i ) {
                //挑选GD需要的兴趣和权重
                CDEBUG_LOG("geed choose interest by src_geed_control[%d]", src_id);
                int interest_conf_size = src_geed_desc->interest_conf_size();
                for (int j = 0; j < interest_conf_size; j++) {
                    if (src_geed_desc->interest_conf(j).type() == 0) {
                        //强制等于
                        if (dt_attr_info_t.dt_interest_vector[i].id == src_geed_desc->interest_conf(j).interest_id()
                        && dt_attr_info_t.dt_interest_vector[i].weight >= src_geed_desc->interest_conf(j).min_weight()) {
                            geed::assist::UserProfile *interest = geed_info->add_user_interests();
                            if (interest) {
                                interest->set_tag_id(dt_attr_info_t.dt_interest_vector[i].id);
                                interest->set_weight(dt_attr_info_t.dt_interest_vector[i].weight);
                                interest->set_source(geed::assist::UserProfile::UPIN);
                                CDEBUG_LOG("geed add force equal upin interest_id[%d] weight[%d]", dt_attr_info_t.dt_interest_vector[i].id, dt_attr_info_t.dt_interest_vector[i].weight);
                            }
                        }
                    } else if (src_geed_desc->interest_conf(j).type() == 1) {
                        //取模等于
                        if (dt_attr_info_t.dt_interest_vector[i].id % src_geed_desc->interest_conf(j).interest_id() == 0
                        && dt_attr_info_t.dt_interest_vector[i].weight >= src_geed_desc->interest_conf(j).min_weight()) {
                            geed::assist::UserProfile *interest = geed_info->add_user_interests();
                            if (interest) {
                                interest->set_tag_id(dt_attr_info_t.dt_interest_vector[i].id);
                                interest->set_weight(dt_attr_info_t.dt_interest_vector[i].weight);
                                interest->set_source(geed::assist::UserProfile::UPIN);
                                CDEBUG_LOG("geed add mod equal upin interest_id[%d] weight[%d]", dt_attr_info_t.dt_interest_vector[i].id, dt_attr_info_t.dt_interest_vector[i].weight);
                            }
                        }
                    } else {
                        CWARNING_LOG("wrong gd interest type[%d]", src_geed_desc->interest_conf(j).type());
                    }
                }
            }

            //开物兴趣和权重
            if (g_switches_on(geed_kaiwu_interest)) {
                for (int i = 0; i < kaiwu_attr_info_t.kaiwu_interest_list.size(); ++i ) {
                    //挑选GD需要的兴趣和权重
                    CDEBUG_LOG("geed choose kaiwu interest by src_geed_control[%d]", src_id);
                    int interest_conf_size = src_geed_desc->interest_conf_size();
                    for (int j = 0; j < interest_conf_size; j++) {
                        if (src_geed_desc->interest_conf(j).type() == 0) {
                            //强制等于
                            if (kaiwu_attr_info_t.kaiwu_interest_list[i].id == src_geed_desc->interest_conf(j).interest_id()
                            && kaiwu_attr_info_t.kaiwu_interest_list[i].weight >= src_geed_desc->interest_conf(j).min_weight()) {
                                geed::assist::UserProfile *interest = geed_info->add_user_interests();
                                if (interest) {
                                    interest->set_tag_id(kaiwu_attr_info_t.kaiwu_interest_list[i].id);
                                    interest->set_weight(kaiwu_attr_info_t.kaiwu_interest_list[i].weight);
                                    interest->set_source(geed::assist::UserProfile::KAIWU);
                                    CDEBUG_LOG("geed add force equal kaiwu interest_id[%d] weight[%d]", kaiwu_attr_info_t.kaiwu_interest_list[i].id, kaiwu_attr_info_t.kaiwu_interest_list[i].weight);
                                }
                            }
                        } else if (src_geed_desc->interest_conf(j).type() == 1) {
                            //取模等于
                            if (kaiwu_attr_info_t.kaiwu_interest_list[i].id % src_geed_desc->interest_conf(j).interest_id() == 0
                            && kaiwu_attr_info_t.kaiwu_interest_list[i].weight >= src_geed_desc->interest_conf(j).min_weight()) {
                                geed::assist::UserProfile *interest = geed_info->add_user_interests();
                                if (interest) {
                                    interest->set_tag_id(kaiwu_attr_info_t.kaiwu_interest_list[i].id);
                                    interest->set_weight(kaiwu_attr_info_t.kaiwu_interest_list[i].weight);
                                    interest->set_source(geed::assist::UserProfile::KAIWU);
                                    CDEBUG_LOG("geed add mod equal kaiwu interest_id[%d] weight[%d]", kaiwu_attr_info_t.kaiwu_interest_list[i].id, kaiwu_attr_info_t.kaiwu_interest_list[i].weight);
                                }
                            }
                        } else {
                            CWARNING_LOG("wrong gd interest type[%d]", src_geed_desc->interest_conf(j).type());
                        }
                    }
                }
            }

        } else {
            for (int i = 0; i < dt_attr_info_t.dt_interest_vector.size(); ++i ) {
                //默认全部兴趣，防止因为兴趣不一致导致订单完成率受影响
                CDEBUG_LOG("geed choose interest by default");
                geed::assist::UserProfile *interest = geed_info->add_user_interests();
                if (interest) {
                    interest->set_tag_id(dt_attr_info_t.dt_interest_vector[i].id);
                    interest->set_weight(dt_attr_info_t.dt_interest_vector[i].weight);
                    interest->set_source(geed::assist::UserProfile::UPIN);
                    CDEBUG_LOG("geed add default upin interest_id[%d] weight[%d]", dt_attr_info_t.dt_interest_vector[i].id, dt_attr_info_t.dt_interest_vector[i].weight);
                }
            }
            if (g_switches_on(geed_kaiwu_interest)) {
                CDEBUG_LOG("geed choose kaiwu interest by default");
                for (int i = 0; i < kaiwu_attr_info_t.kaiwu_interest_list.size(); ++i ) {
                    //默认全部兴趣，防止因为兴趣不一致导致订单完成率受影响
                    geed::assist::UserProfile *interest = geed_info->add_user_interests();
                    if (interest) {
                        interest->set_tag_id(kaiwu_attr_info_t.kaiwu_interest_list[i].id);
                        interest->set_weight(kaiwu_attr_info_t.kaiwu_interest_list[i].weight);
                        interest->set_source(geed::assist::UserProfile::KAIWU);
                        CDEBUG_LOG("geed add mod equal kaiwu interest_id[%d] weight[%d]", kaiwu_attr_info_t.kaiwu_interest_list[i].id, kaiwu_attr_info_t.kaiwu_interest_list[i].weight);
                    }
                }
            }
        }
    }

    
    
    // gd_direct_crowds
    if (g_switches_on(geed_looklike) && src_geed_desc != NULL) {
        //只取配置来源的 looklike 数据
        std::set<int32> looklike_source_set;
        for (int i = 0; i < src_geed_desc->kaiwu_looklike_source_size(); i++) {
            looklike_source_set.insert(src_geed_desc->kaiwu_looklike_source(i));
        }
        for (int i = 0; i < kaiwu_ctx->_looklike_crowds.size(); ++i) {
            if (looklike_source_set.find(kaiwu_ctx->_looklike_crowds[i].source()) != looklike_source_set.end()) {
                geed::assist::UserProfile *crowds = geed_info->add_gd_direct_crowds();
                if (crowds) {
                    crowds->set_tag_id(kaiwu_ctx->_looklike_crowds[i].tag_id());
                    crowds->set_weight(kaiwu_ctx->_looklike_crowds[i].weight());
                    crowds->set_source(geed::assist::UserProfile::KAIWU);
                    CDEBUG_LOG("geed add direct crowds id[%d] weight[%d] source[%d]", kaiwu_ctx->_looklike_crowds[i].tag_id(), kaiwu_ctx->_looklike_crowds[i].weight(), kaiwu_ctx->_looklike_crowds[i].source());
                }
            } else {
                CDEBUG_LOG("kaiwu id[%d] weight[%d] source[%d] is not fit", kaiwu_ctx->_looklike_crowds[i].tag_id(), kaiwu_ctx->_looklike_crowds[i].weight(), kaiwu_ctx->_looklike_crowds[i].source());
            }
        }
    } else {
        //默认取全部的 looklike 数据
        if (g_switches_on(add_new_intent) && td._is_req_intent) {
            for (int i = 0; i < intent_ctx->_looklike_crowds.size(); ++i) {
                geed::assist::UserProfile *crowds = geed_info->add_gd_direct_crowds();
                if (crowds) {
                    crowds->set_tag_id(intent_ctx->_looklike_crowds[i].tag_id());
                    crowds->set_weight(intent_ctx->_looklike_crowds[i].weight());
                    crowds->set_source(geed::assist::UserProfile::KAIWU);
                    CDEBUG_LOG("geed add all direct crowds id[%d] weight[%d] source[%d]", intent_ctx->_looklike_crowds[i].tag_id(), intent_ctx->_looklike_crowds[i].weight(), intent_ctx->_looklike_crowds[i].source());
                }
            }
        } else {
            for (int i = 0; i < kaiwu_ctx->_looklike_crowds.size(); ++i) {
                geed::assist::UserProfile *crowds = geed_info->add_gd_direct_crowds();
                if (crowds) {
                    crowds->set_tag_id(kaiwu_ctx->_looklike_crowds[i].tag_id());
                    crowds->set_weight(kaiwu_ctx->_looklike_crowds[i].weight());
                    crowds->set_source(geed::assist::UserProfile::KAIWU);
                    CDEBUG_LOG("geed add all direct crowds id[%d] weight[%d] source[%d]", kaiwu_ctx->_looklike_crowds[i].tag_id(), kaiwu_ctx->_looklike_crowds[i].weight(), kaiwu_ctx->_looklike_crowds[i].source());
                }
            }
        }
    }

    // kaiwu_ei_query_list
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        for (int i = 0; i < intent_ctx->_kaiwu_attr.kaiwu_ei_query_list_info_list.size(); ++i) {
            geed::assist::KtFeature *item = geed_info->add_kaiwu_ei_query_list();
            if (item) {
                item->set_type(geed::assist::KtFeature::KAIWU_KEYWORD);
                geed::assist::Feature* fea = item->mutable_feature();
                if (!fea) {
                    CFATAL_LOG("fea is null");
                    return REMIX_ERROR;
                }
                fea->set_content(intent_ctx->_kaiwu_attr.kaiwu_ei_query_list_info_list[i].query);
                fea->set_weight(intent_ctx->_kaiwu_attr.kaiwu_ei_query_list_info_list[i].weight);
                fea->set_timestamp(intent_ctx->_kaiwu_attr.kaiwu_ei_query_list_info_list[i].timestamp);
            }
        }
    } else {
        for (int i = 0; i < kaiwu_ctx->_kaiwu_attr.kaiwu_ei_query_list_info_list.size(); ++i) {
            geed::assist::KtFeature *item = geed_info->add_kaiwu_ei_query_list();
            if (item) {
                item->set_type(geed::assist::KtFeature::KAIWU_KEYWORD);
                geed::assist::Feature* fea = item->mutable_feature();
                if (!fea) {
                    CFATAL_LOG("fea is null");
                    return REMIX_ERROR;
                }
                fea->set_content(kaiwu_ctx->_kaiwu_attr.kaiwu_ei_query_list_info_list[i].query);
                fea->set_weight(kaiwu_ctx->_kaiwu_attr.kaiwu_ei_query_list_info_list[i].weight);
                fea->set_timestamp(kaiwu_ctx->_kaiwu_attr.kaiwu_ei_query_list_info_list[i].timestamp);
            }
        }
    }

    if (src_geed_desc != NULL) {
        //截断kaiwu_rest_ei_query_list_info_list
        int rest_size = src_geed_desc->kaiwu_ei_query_list_limit() - geed_info->kaiwu_ei_query_list_size();
        CDEBUG_LOG("geed add kaiwu_rest_ei_query_list size out of limit rest_size[%d]", rest_size);
        if (rest_size > 0) {
            for (int i = 0; i < kaiwu_attr_info_t.kaiwu_rest_ei_query_list_info_list.size(); ++i) {
                if (i >= rest_size) {
                    break;
                }
                geed::assist::KtFeature *item = geed_info->add_kaiwu_ei_query_list();
                if (item) {
                    item->set_type(geed::assist::KtFeature::KAIWU_KEYWORD);
                    geed::assist::Feature* fea = item->mutable_feature();
                    if (!fea) {
                        CFATAL_LOG("fea is null");
                        return REMIX_ERROR;
                    }
                    fea->set_content(kaiwu_attr_info_t.kaiwu_rest_ei_query_list_info_list[i].query);
                    fea->set_weight(kaiwu_attr_info_t.kaiwu_rest_ei_query_list_info_list[i].weight);
                    fea->set_timestamp(kaiwu_attr_info_t.kaiwu_rest_ei_query_list_info_list[i].timestamp);
                    CDEBUG_LOG("geed add kaiwu_rest_ei_query_list query[%s] weight[%u] timestamp[%llu]", 
                        kaiwu_attr_info_t.kaiwu_rest_ei_query_list_info_list[i].query,
                        kaiwu_attr_info_t.kaiwu_rest_ei_query_list_info_list[i].weight,
                        kaiwu_attr_info_t.kaiwu_rest_ei_query_list_info_list[i].timestamp);
                }
            }
        }
    } else {
        //全部的kaiwu_rest_ei_query_list_info_list
        for (int i = 0; i < kaiwu_attr_info_t.kaiwu_rest_ei_query_list_info_list.size(); ++i) {
            geed::assist::KtFeature *item = geed_info->add_kaiwu_ei_query_list();
            if (item) {
                item->set_type(geed::assist::KtFeature::KAIWU_KEYWORD);
                geed::assist::Feature* fea = item->mutable_feature();
                if (!fea) {
                    CFATAL_LOG("fea is null");
                    return REMIX_ERROR;
                }
                fea->set_content(kaiwu_attr_info_t.kaiwu_rest_ei_query_list_info_list[i].query);
                fea->set_weight(kaiwu_attr_info_t.kaiwu_rest_ei_query_list_info_list[i].weight);
                fea->set_timestamp(kaiwu_attr_info_t.kaiwu_rest_ei_query_list_info_list[i].timestamp);
                CDEBUG_LOG("geed add default kaiwu_rest_ei_query_list query[%s] weight[%u] timestamp[%llu]", 
                    kaiwu_attr_info_t.kaiwu_rest_ei_query_list_info_list[i].query,
                    kaiwu_attr_info_t.kaiwu_rest_ei_query_list_info_list[i].weight,
                    kaiwu_attr_info_t.kaiwu_rest_ei_query_list_info_list[i].timestamp);
            }
        }
    }

    //增加特征传递
    SchemaExtractorManager* schema_manager = SchemaExtractorManager::instance();
    if (src_geed_desc != NULL && schema_manager != NULL) {
        int user_schema_size = src_geed_desc->user_schemas_size();
        for (int i = 0; i < user_schema_size; i++) {
            // 1. get sign
            uint64_t sign = 0;
            if (schema_manager->generate_key_sign(src_geed_desc->user_schemas(i).c_str(), &sign) != 0) {
                CWARNING_LOG("geed failed to generate_key_sign for key[%s]", src_geed_desc->user_schemas(i).c_str());
                continue;
            }
            // 2. get schema-key
            const char* schema_key = schema_manager->find_schema_key(sign);
            if (schema_key == NULL) {
                CWARNING_LOG("geed failed to find schema-key for key[%s]", src_geed_desc->user_schemas(i).c_str());
                continue;
            }
            // 3. get schema-value
            query_schema_extractor extractor = nullptr;
            schema_manager->find_extractor(sign, extractor);
            if (extractor == NULL) {
                CWARNING_LOG("geed extractor[%s] not found", src_geed_desc->user_schemas(i).c_str());
                continue;
            }
            const char* schema_value = extractor(q_ctx);
            CDEBUG_LOG("geed extract value query-schema[%s], value[%s]", src_geed_desc->user_schemas(i).c_str(), schema_value);
            if (schema_value == NULL) {
                CWARNING_LOG("geed extract query-schema[%s] failed", src_geed_desc->user_schemas(i).c_str());
                continue;
            }

            geed::assist::PairInfo* pair_info = geed_info->add_user_schemas();
            if (pair_info != NULL) {
                pair_info->set_key(src_geed_desc->user_schemas(i).c_str());
                pair_info->set_value(schema_value);
            }
        }
    }
    
    return REMIX_GO_ON;
}

void FeedProxyProcessModule::add_vertical_info(im::remix::QueryContext* q_ctx,
        IntentInfoFunc intent_info_bs_func) {
    CDEBUG_LOG("add_vertical_info begin");
    ReqProcessQueryCtx* req_process_q_ctx =
        dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
    if (req_process_q_ctx) {
        vector<vertical_info_t>::const_iterator it = req_process_q_ctx->get_vertical_info_vec().begin();

        for (; it != req_process_q_ctx->get_vertical_info_vec().end(); it++) {
            IntentInfo* intent_info_bs = intent_info_bs_func();
            if (!intent_info_bs) { 
                CFATAL_LOG("intent_info_bs is null");
                return; 
            }
            intent_info_bs->set_query_sign(it->query_sign);
            intent_info_bs->set_query(it->query);
            intent_info_bs->set_branch(it->branch);

            CDEBUG_LOG("intent_info_bs for huichuan_youxi_rewrite_query query_sign[%lu] query[%s] branch[%u]",
                intent_info_bs->query_sign(),
                intent_info_bs->query().c_str(),
                intent_info_bs->branch());
        }
    }
}

void  FeedProxyProcessModule::add_user_intention_to_bs_request(const std::vector<UserIntentionItem>& user_intention_list, UserIntentionItemInfoFunc user_intention_item_info_bs_func, std::string type_info){
    for (size_t i = 0; i < user_intention_list.size(); i++) {
        const std::string& entity = user_intention_list[i].entity;
        if (!UserIntentionType_IsValid(user_intention_list[i].type)) {
            //CWARNING_LOG("user_intention_list type %d is not IsValid", user_intention_list[i].type);
            continue;
        }
        UserIntentionType type = static_cast<UserIntentionType>(static_cast<int>(user_intention_list[i].type));
        float click = user_intention_list[i].click;
        float show = user_intention_list[i].show;
        float conv = user_intention_list[i].conv;
        uint32_t click_timestamp = user_intention_list[i].click_timestamp;
        uint32_t show_timestamp = user_intention_list[i].show_timestamp;
        float score = user_intention_list[i].score; 
        UserIntentionItemInfo* user_intention_item = user_intention_item_info_bs_func(); 
        if (NULL == user_intention_item) {
            CWARNING_LOG("add user_intention_item failed!");
            continue;
        }
        user_intention_item->set_entity(entity.c_str());
        user_intention_item->set_type(type);
        user_intention_item->set_click(click);
        user_intention_item->set_show(show);
        user_intention_item->set_conv(conv);
        user_intention_item->set_click_timestamp(click_timestamp);
        user_intention_item->set_show_timestamp(show_timestamp);
        user_intention_item->set_score(score);
    }
    CDEBUG_LOG("add %s num [%u] to bs request", type_info.c_str(), (uint32_t)user_intention_list.size());
    return;
}

void FeedProxyProcessModule::add_intent_info_bs_list_new(im::remix::QueryContext* q_ctx, IntentInfoFunc intent_info_bs_func, const std::vector<IntentInfoAs>& info_list) {
    ThreadData& td = TD(q_ctx);
    std::vector<IntentInfoAs>::const_iterator it = info_list.begin();

    for (; it != info_list.end(); it++) {
        IntentInfo* intent_info_bs = intent_info_bs_func();
        if (!intent_info_bs) { 
            CFATAL_LOG("intent_info_bs is null");
            return; 
        }
        intent_info_bs->set_query_sign(it->query_sign);
        intent_info_bs->set_query(it->query);
        intent_info_bs->set_branch(it->branch);
        intent_info_bs->set_time_type(it->time_type);
        intent_info_bs->set_rank(it->rank);
        intent_info_bs->set_score(it->score);
        intent_info_bs->set_intent_q(it->intent_q);
        intent_info_bs->set_rsq(it->rsq);
        intent_info_bs->set_pvr(it->pvr);
        intent_info_bs->set_intent_level(it->intent_level);
        intent_info_bs->set_query_trigger(it->query_trigger);

        CDEBUG_LOG("intent_info_bs_list_new query_sign[%lu] query[%s] branch[%u] time_type[%u] rank[%u] score[%f] "
                "intent_q[%f] rsq[%f] pvr[%f] intent_level[%u] query_trigger[%s]",
            intent_info_bs->query_sign(),
            intent_info_bs->query().c_str(),
            intent_info_bs->branch(),
            intent_info_bs->time_type(),
            intent_info_bs->rank(),
            intent_info_bs->score(),
            intent_info_bs->intent_q(),
            intent_info_bs->rsq(),
            intent_info_bs->pvr(),
            intent_info_bs->intent_level(),
            intent_info_bs->query_trigger().c_str());
    }
}

extern char OCPC_RESHOW_DICT[];
void fill_reshow_info(QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    if (td.aspreq_data.mob_cuid[0] != '\0' && (!g_switches_on(ocpc_reshow_srcid_control) ||
            (g_switches_on(ocpc_reshow_srcid_control) &&
            is_src_in_config(PD()->global_params_conf->ocpc_reshow_srcids(), td.aspreq_data.src_id[0])))) {
        std::string cuid = td.aspreq_data.mob_cuid;
        if (g_switches_on(reshow_adv_sort_by_ctr)) {
            uint32_t reshow_exp_block = PD()->global_params_conf->reshow_exp_block();
            uint64_t cuid_sign = create_sign64(cuid.c_str());
            CDEBUG_LOG("cur cuid[%s] cuid_sign[%lu] reshow_exp_block[%u]",
                    cuid.c_str(), cuid_sign, reshow_exp_block);
            if (reshow_exp_block != 0 && (cuid_sign % reshow_exp_block == 0)) {
                td._is_reshow_exp_cuid = true;
                CDEBUG_LOG("cuid[%s] is used by reshow exp", cuid.c_str());
            }
        }
        std::set<uint32_t>& reshow_userid_set = td.reshow_userid_set;
        const feed::feedas::new_dict::z::OcpcReshowDict::V* ocpc_reshow_dict_ptr = NULL;
        if ((ocpc_reshow_dict_ptr = OcpcReshowDict::seek(cuid.c_str())) != NULL) {
            uint32_t user_id_size = ocpc_reshow_dict_ptr->user_ids_size();
            for (uint32_t ui = 0; ui < user_id_size; ui++) {
                uint32_t user_id = ocpc_reshow_dict_ptr->user_ids(ui);
                reshow_userid_set.insert(user_id); 
                CDEBUG_LOG("reshow_userid_set.insert %dth user_id[%llu]", ui, user_id); 
            }
            td._need_reshow = true;
        } else {
            CDEBUG_LOG("reshow userid set: cuid[%s] find no user_ids", cuid.c_str());
        }
    }
}

int set_need_reshow(QueryContext* q_ctx, advt_data_t* adv) {
    ThreadData& td = TD(q_ctx);
    if (!adv) {
        return 0;
    }
    if (td.reshow_userid_set.find(adv->user_id) != td.reshow_userid_set.end() &&
         td.reshow_userid_exclusion_set.find(adv->user_id) == td.reshow_userid_exclusion_set.end()) {
        adv->need_reshow = true;
        CDEBUG_LOG("set adv[%u] need_reshow[%u]",
            adv->user_id, adv->need_reshow);
    }
    return 0;
}

/**
 * 设置人群出价规则相关信息。
 * 自动出价广告若命中人群出价相关词典，会被屏蔽自动出价策略。
 * 为了验证业务效果，仅用于小流量实验，不会推全，预计下线 & 清理时间 2022.06
 * */
char ASSISTQ_CROWD_BID_RULE_DICT[] = "assistq_crowd_bid_rule_dict";
int set_crowd_bid_info(advt_data_t* adv, IntentServiceProcessQueryCtx* intent_ctx, const uint32_t& global_crowd_len_limit){
    if(adv == NULL || intent_ctx == NULL){
        return 0;
    }
    const feed::feedas::new_dict::z::AssistqCrowdBidRuleDict::V* result_ptr = NULL;
    if((result_ptr = AssistqCrowdBidRuleDict::seek(UNIT_ID, adv->unit_id)) != NULL){
        CDEBUG_LOG("adv_type:%u adv_type_level:%s ad_tid:%lu found in crowd bid rule dict", 
                        UNIT_ID, "unit_id", adv->unit_id);
    } else if((result_ptr = AssistqCrowdBidRuleDict::seek(USER_ID, adv->user_id)) != NULL){
        CDEBUG_LOG("adv_type:%u adv_type_level:%s ad_tid:%lu found in crowd bid rule dict", 
                        USER_ID, "user_id", adv->user_id);
    } else if((result_ptr = AssistqCrowdBidRuleDict::seek(ENTITY_ID, adv->entity_id_new)) != NULL){
        CDEBUG_LOG("adv_type:%u adv_type_level:%s ad_tid:%lu found in crowd bid rule dict", 
                        ENTITY_ID, "entity_id", adv->entity_id_new);
    }
    CDEBUG_LOG("crowd bid strategy debug, unit_id: %u # %u, user_id: %u # %u, entity_id: %u # %u",
                UNIT_ID, adv->unit_id, USER_ID, adv->user_id, ENTITY_ID, adv->entity_id_new);
    
    if(result_ptr == NULL){
        CDEBUG_LOG("adv don't match any crowd bid rule, continue, idea_id: %u", adv->idea_id);
        return 0;
    }
    // gen crowd rule dict
    int bid_rule_size = result_ptr->bid_rule_items_size();
    CDEBUG_LOG("crowd bid strategy debug, bid_rule_items_size: %u", bid_rule_size);
    std::map<uint64_t, AssistqCrowdRuleInfoItem> bid_rule_dict;
    for (int rule_idx = 0; rule_idx < bid_rule_size; ++rule_idx) {
        auto bid_rule_item = result_ptr->bid_rule_items(rule_idx);
        AssistqCrowdRuleInfoItem rule_info_item = AssistqCrowdRuleInfoItem(bid_rule_item.rule_tid(),
                                                bid_rule_item.new_ocpc_bid(),
                                                bid_rule_item.new_deep_ocpc_bid(),
                                                bid_rule_item.new_ocpc_bid_ratio());
        bid_rule_dict[bid_rule_item.crowd_id()] = rule_info_item;
    }
    // set boundary
    uint32_t new_bid_upper = result_ptr->new_bid_upper();
    uint32_t new_bid_lower = result_ptr->new_bid_lower();
    uint32_t new_deep_bid_upper = result_ptr->new_deep_bid_upper();
    uint32_t new_deep_bid_lower = result_ptr->new_deep_bid_lower();
    uint32_t lookalike_crowds_ids_len = intent_ctx->_looklike_crowds.size();
    CDEBUG_LOG("crowd bid strategy debug, looklike_crowds_size: %u, lookalike_crowds_ids_len: %u",
                lookalike_crowds_ids_len, global_crowd_len_limit);
    // initialize
    uint64_t tag_id = 0;
    uint32_t rule_tid = 0;
    uint32_t new_ocpc_bid = 0;
    uint32_t new_deep_ocpc_bid = 0;
    float new_ocpc_bid_ratio = 0;
    uint32_t raw_new_ocpc_bid = 0;
    uint32_t raw_new_deep_ocpc_bid = 0;
    adv->is_crowd_bid = false;
    // Check whether the crowd tag match is found. If yes, reset the ocpc bid
    for (uint32_t crowd_idx = 0; crowd_idx < lookalike_crowds_ids_len && crowd_idx < global_crowd_len_limit; ++crowd_idx) {
        tag_id = intent_ctx->_looklike_crowds[crowd_idx].tag_id();
        if (bid_rule_dict.find(tag_id) == bid_rule_dict.end()){
            continue;
        }
        AssistqCrowdRuleInfoItem& rule_info_item = bid_rule_dict[tag_id];
        rule_tid = rule_info_item.crowd_rule_tid;
        new_ocpc_bid = rule_info_item.crowd_rule_ocpc_bid;
        new_deep_ocpc_bid = rule_info_item.crowd_rule_deep_ocpc_bid;
        new_ocpc_bid_ratio = rule_info_item.crowd_rule_ocpc_bid_ratio;
        raw_new_ocpc_bid = 0;
        raw_new_deep_ocpc_bid = 0;
        if (rule_tid == CROWD_RULE_RATIO){  // compute bid by ratio
            if (adv->is_auto_bid){
                raw_new_ocpc_bid = static_cast<uint32_t>(adv->auto_bid_upper_bound * new_ocpc_bid_ratio);
                if(adv->is_ocpc_deep){
                    raw_new_deep_ocpc_bid = static_cast<uint32_t>(adv->auto_bid_deep_upper_bound * new_ocpc_bid_ratio);
                }
            } else {
                raw_new_ocpc_bid = static_cast<uint32_t>(adv->ocpc_bid * new_ocpc_bid_ratio);
                if(adv->is_ocpc_deep){
                    raw_new_deep_ocpc_bid = static_cast<uint32_t>(adv->deep_ocpc_bid * new_ocpc_bid_ratio);
                }
            }
        } else if(rule_tid == CROWD_RULE_NUM){ // compute bid by reset
            raw_new_ocpc_bid = new_ocpc_bid;
            if (adv->is_ocpc_deep){
                raw_new_deep_ocpc_bid = new_deep_ocpc_bid;
            }
        } else {
            CDEBUG_LOG("crowd bid strategy, rule_tid error, rule_tid: %u", rule_tid);
        }

        if (raw_new_ocpc_bid <= 0 || (adv->is_ocpc_deep && raw_new_deep_ocpc_bid <= 0)){
            // Outlier check
            CDEBUG_LOG("crowd bid strategy, crowd ocpc bid outlier, raw_new_ocpc_bid: %u, raw_new_deep_ocpc_bid: %u",
                        raw_new_ocpc_bid, raw_new_deep_ocpc_bid);
            continue;
        } 
        // threshold truncation
        raw_new_ocpc_bid = std::max(raw_new_ocpc_bid, new_bid_lower);
        raw_new_ocpc_bid = std::min(raw_new_ocpc_bid, new_bid_upper);
        if(adv->is_ocpc_deep){
            raw_new_deep_ocpc_bid = std::max(raw_new_deep_ocpc_bid, new_deep_bid_lower);
            raw_new_deep_ocpc_bid = std::min(raw_new_deep_ocpc_bid, new_deep_bid_upper);
        }
        CDEBUG_LOG("crowd bid strategy, info stat, raw_new_ocpc_bid: %u, raw_new_deep_ocpc_bid: %u,"
        "new_bid_lower: %u, new_bid_upper: %u, new_deep_bid_lower: %u, new_deep_bid_upper: %u, idea_id: %u",
        raw_new_ocpc_bid, raw_new_deep_ocpc_bid, new_bid_lower, 
        new_bid_upper, new_deep_bid_lower, new_deep_bid_upper, adv->idea_id);
        // check boundary include deep ocpc bid
        // set status
        adv->is_crowd_bid = true;
        adv->bid_before_crowd = adv->ocpc_bid;
        if (adv->is_ocpc_deep){
            adv->deep_bid_before_crowd = adv->deep_ocpc_bid;
        }
        adv->is_auto_bid_banned = adv->is_auto_bid;
        adv->source_crowd_tag = tag_id;
        adv->crowd_rule_tid = rule_tid;
        adv->crowd_rule_ocpc_bid = new_ocpc_bid;
        adv->crowd_rule_deep_ocpc_bid = new_deep_ocpc_bid;
        adv->crowd_rule_ocpc_bid_ratio = new_ocpc_bid_ratio;
        adv->crowd_bid_upper = new_bid_upper;
        adv->crowd_bid_lower = new_bid_lower;
        adv->crowd_deep_bid_upper = new_deep_bid_upper;
        adv->crowd_deep_bid_lower = new_deep_bid_lower;
        // set ocpc bid
        CDEBUG_LOG("match crowd bid rule, idea_id: %u, new_ocpc_bid: %u, old_ocpc_bid: %u", 
            adv->idea_id, raw_new_ocpc_bid, adv->ocpc_bid);
        adv->ocpc_bid = raw_new_ocpc_bid;
        // set deep ocpc bid
        if(adv->is_ocpc_deep){
            CDEBUG_LOG("match crowd deep bid rule, idea_id: %u, new_deep_ocpc_bid: %u, old_deep_ocpc_bid: %u", 
                adv->idea_id, raw_new_deep_ocpc_bid, adv->deep_ocpc_bid);
            adv->deep_ocpc_bid = raw_new_deep_ocpc_bid;
        }
        // banned auto bid no matter what
        adv->is_auto_bid = false;
        return 0;
    }

    if(!adv->is_crowd_bid){
        CDEBUG_LOG("don't match any crowd, idea_id: %u", adv->idea_id);
    }
    return 0;
}

int FeedProxyProcessModule::as_proxy_interactive_directly(QueryContext* q_ctx, KaiwuProcessQueryCtx* kaiwu_ctx,
                                    IntentServiceProcessQueryCtx* intent_ctx,
                                    PaPreProcessQueryCtx* pa_pre_ctx,
                                    PaBdrpProcessQueryCtx* pa_bdrp_ctx,
                                    bool is_transfer_pics_sign,
                                    const std::set<uint32_t>& auto_media_mining_type_set,
                                    uint32_t& adv_num_bs_mtq,
                                    bool is_realtime_cuid_sequence,
                                    uint32_t lookalike_crowds_ids_len_limit,
                                    std::unordered_map<uint64_t, idea_bid_t>& rta_bid_map,
                                    std::map<std::pair<bsl::string, advt_data_t*>, uint32_t>& antou_freq_control_keys,
                                    const std::array<const char*, 4>& device_ids) {
    ThreadData& td = TD(q_ctx);
    auto* bs_ori_advlist = bes::proxy::get_bs_ori_advlist(td.besproxy_nanosvr_qctx.context());
    auto ori_adv_iter = bs_ori_advlist->begin();

    const LogControlConf* log_conf = PD()->get_whole_log_conf(td.aspreq_data.cmatch[0]);
    bool need_log_persent_bid = false;
    bool need_log_persent_price = false;
    bool need_log_persent_adcpm_ratio = false;
    bool need_bid_float = false;

    if (FLAGS_enable_whole_log && g_switches_on(whole_log_v1) && log_conf != nullptr) {
        std::srand(unsigned(std::time(0)));
        uint32_t rand_persent = std::rand() % 100;

#define IF_NEED_LOG(name) \
    do { \
        if (rand_persent < log_conf->name()) { \
            need_##name = true; \
            CDEBUG_LOG("enable " #name " log"); \
        } \
    } while(0)

        IF_NEED_LOG(log_persent_bid);
        if (g_switches_on(whole_log_v2)) {
            IF_NEED_LOG(log_persent_price);
            IF_NEED_LOG(log_persent_adcpm_ratio);
        }

#undef IF_NEED_LOG

        if (FLAGS_bda_test) {
            need_log_persent_bid = g_switches_on(whole_log_v2);
            need_log_persent_price = g_switches_on(whole_log_v2);
            need_log_persent_adcpm_ratio = g_switches_on(whole_log_v2);
        }

        if (log_conf->enable_buy_sell() > 0 && td.cvt_crowd > CROWD_TAG_THR) {
            need_log_persent_bid = true; 
        }

        if (g_switches_on(whole_log_v3_bid_floatize) && log_conf->enable_bid_float() > 0) {
            need_bid_float = true;
            CDEBUG_LOG("enable bid float");
        }
    }
    for (; ori_adv_iter != bs_ori_advlist->end(); ori_adv_iter++) {
        bes::proxy::AdvData *adv_item = *ori_adv_iter;

        // const feed::feedproxy::AdvInfoItem& item_info = feedproxy_response->advs(item_idx);
        advt_data_t *adv = td.adv_pool.allocate();
        if (adv == NULL) {
            CFATAL_LOG("adv pool allocate return null");
            return -1;
        }

        adv->search_id = td.aspreq_data.search_id;

        if (FLAGS_enable_whole_log && g_switches_on(whole_log_v1)) {
            adv->bid.enable(need_log_persent_bid);
            adv->bid.set_switch_value_type(need_bid_float);
            adv->price.enable(need_log_persent_price);
            adv->ad_cpm_ratio.enable(need_log_persent_adcpm_ratio);
        }

        if (adv_item->ad_type == TIANYI_PRODUCT_AD_TYPE) {
            // 前卡广告开关关闭时，跳过前卡广告，不往original_adv_list中添加
            CDEBUG_LOG("tianyi switch is off , ad_type[%lu],skip tianyi adv[%s]!", adv_item->ad_type, adv->tianyi_id.c_str());
            continue;
        }

        if (g_switches_on(enable_add_q_cache_monitor)) {
            if (td.filter_cache_unit_monitor_set.find(adv_item->unit_id) != td.filter_cache_unit_monitor_set.end()) {
                CDEBUG_LOG("feedproxy response, filter_cache_unit_monitor_set find unit_id[%lu]", adv_item->unit_id);
                td.proxy_resp_cache_unit_num++;
            }

            uint64_t com_idea_id = g_besproxy_switches_on(prog_super_framework) ? adv_item->com_idea_id : 0;
            if (td.filter_cache_idea_monitor_set.find(com_idea_id) != td.filter_cache_idea_monitor_set.end()) {
                CDEBUG_LOG("feedproxy response, filter_cache_idea_monitor_set find idea_id[%lu]", com_idea_id);
                td.proxy_resp_cache_idea_num++;
            }
        }

        // 详情页明示项目：业务端设置的投放版位信息
        adv->product_type = adv_item->product_type;
        adv->user_id = adv_item->user_id;
        adv->plan_id = adv_item->plan_id;
        adv->unit_id = adv_item->unit_id;
        adv->winfo_id = adv_item->winfo_id;
        adv->idea_id = adv_item->idea_id;
        adv->bstype = adv_item->bstype;

        time_t t;
        struct tm _tm;
        struct tm *timeinfo = NULL;
        time(&t);
        timeinfo = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));

        auto cyc_time_size = sizeof(adv_item->cyc_time) / sizeof(adv_item->cyc_time[0]);
        if (g_switches_on(no_parse_pamixer_res_diff)) {
            if (adv_item->product_id / PRODUCT_ID_FEED_ALL * PRODUCT_ID_FEED_ALL != PRODUCT_ID_PA_ALL) {
                CDEBUG_LOG("cur product_id is [%u]", adv_item->product_id);
                if (timeinfo != NULL) {
                    uint32_t wday = timeinfo->tm_wday;
                    uint32_t idx = (wday + 6) % 7;
                    if (cyc_time_size > idx) {
                        adv->cyc_today = adv_item->cyc_time[(wday + 6) % 7];
                    }
                    CDEBUG_LOG("cyc_today is %u", adv->cyc_today);
                }
            }
            CDEBUG_LOG("cur product_id[%u], cyc_today[%u]", adv_item->product_id, adv->cyc_today);
        } else {
            if (timeinfo != NULL) {
                uint32_t wday = timeinfo->tm_wday;
                uint32_t idx = (wday + 6) % 7;
                if (cyc_time_size > idx)
                {
                    adv->cyc_today = adv_item->cyc_time[(wday + 6) % 7];
                }
                CDEBUG_LOG("cyc_today is %u", adv->cyc_today);
            }
        }

        /*匀速投放，解析分时投放信息*/
        if (cyc_time_size == WEEK_DAY_NUM) {
            for (int i = 0; i < WEEK_DAY_NUM; i++) {
                /*i == 0 代表周一, i == 6 代表周日*/
                adv->cyc_time[i] = adv_item->cyc_time[i];
                CDEBUG_LOG("cyc_time[%d] is %u", i, adv->cyc_time[i]);
            }
        } else {
            CWARNING_LOG("winfo_id[%lu], cyc_time_size is:%u should be %u",
                            adv_item->winfo_id, cyc_time_size, WEEK_DAY_NUM);
        }

        /*budget-server迁移至feedproxy，所需feedproxy下发字段*/
        if (g_besproxy_switches_on(move_budget_control_forward)) {
            adv->user_feed_budget = adv_item->user_feed_budget;
            adv->plan_feed_budget = adv_item->plan_feed_budget;
            adv->user_total_consume = adv_item->user_total_consume;
            adv->plan_total_consume = adv_item->plan_total_consume;
            if (!g_besproxy_switches_on(budget_less_back) || (g_besproxy_switches_on(one_click_lift_performance)
                        && adv_item->support_type & bes::proxy::ONE_CLICK_LIFT_SUPPORT)
                    || (g_besproxy_switches_on(one_click_inherit_need_bcsvr)
                        && adv_item->support_type & bes::proxy::ONE_CLICK_INHERIT_SUPPORT)) {
                adv->history_consume = adv_item->history_consume;
                adv->history_t = adv_item->history_t;
                adv->const_prob_relax_coef = adv_item->const_prob_relax_coef;
                adv->pass_consume_ratio = adv_item->pass_consume_ratio;
                adv->all_day_consume_ratio = adv_item->all_day_consume_ratio;
                adv->coefficient_a = adv_item->coefficient_a;

                std::map<uint32_t, adv_consume_t>::iterator it = adv_item->multi_id_consume_map.begin();
                for (; it != adv_item->multi_id_consume_map.end(); ++it) {
                    CDEBUG_LOG("update_multi_id_consume_map_to_list:emplace_back budget_id:%u, plan_consume:%u",
                                it->second.budget_id, it->second.plan_consume);
                    if (!g_besproxy_switches_on(trans_bcsvr_ip)) {
                        it->second.charge_ratio = it->second.ratio;
                    }
                    if (g_switches_on(update_multi_id_consume_map_to_list)) {
                        adv->multi_id_consume_list.emplace_back(it->second);
                    } else {
                        adv->multi_id_consume_map[it->second.budget_id] = it->second;
                    }
                }
            }
        }

        if (!g_switches_on(update_multi_id_consume_map_close_log)) {
            if (g_switches_on(update_multi_id_consume_map_to_list)) {
                adv->bc_result_info = adv->print_multi_id_consume_list().c_str();
                adv->notice_bc_result_info = adv->notice_print_multi_id_consume_list().c_str();
                CDEBUG_LOG("update_multi_id_consume_map_to_list:bc:%s, n_bc:%s",
                            adv->bc_result_info.c_str(), adv->notice_bc_result_info.c_str());
            } else {
                adv->bc_result_info = adv->print_multi_id_consume_map().c_str();
                adv->notice_bc_result_info = adv->notice_print_multi_id_consume_map().c_str();
            }
        }
        CDEBUG_LOG("accept budget-server fields:user_feed_budget:%lu, plan_feed_budget:%lu,"
                    " user_total_consume:%u, plan_total_consume:%u, history_consume:%lu,"
                    " history_t:%u, const_prob_relax_coef:%.2f, pass_consume_ratio:%.2f,"
                    " all_day_consume_ratio:%.2f, coefficient_a:%.2f, bc:%s, n_bc:%s",
                    adv->user_feed_budget, adv->plan_feed_budget, adv->user_total_consume,
                    adv->plan_total_consume, adv->history_consume, adv->history_t,
                    adv->const_prob_relax_coef, adv->pass_consume_ratio,
                    adv->all_day_consume_ratio, adv->coefficient_a,
                    adv->bc_result_info.c_str(), adv->notice_bc_result_info.c_str());

        /*广告主在业务端选定的投放类型*/
        uint32_t delivery_type = adv_item->budget_control_type;
        if (delivery_type == STANDARD_DELIVERY ||
            delivery_type == CONSTANT_SPEED_DELIVERY ||
            delivery_type == ACCELERATE_DELIVERY) {
            adv->delivery_status = (DeliveryStatus)delivery_type;
            CDEBUG_LOG("budget_control_type[%u] in winfoid[%lu]",
                        adv->delivery_status, adv_item->winfo_id);
        } else {
            CWARNING_LOG("wrong budget_control_type[%u]", delivery_type);
        }

        if (g_switches_on(enable_apk_name_pv_filter)) {
            if (g_besproxy_switches_on(add_apk_name_toas) && adv_item->apk_name.size() != 0) {
                adv->apk_name = adv_item->apk_name;
            }
            CDEBUG_LOG("proxy trans apk_name to as, apk_name[%s]", adv->apk_name.c_str());
        }

        if (g_switches_on(rta_to_feedproxy)) {
            if (g_besproxy_switches_on(rta_to_feedproxy)) {
                adv->is_rta = adv_item->is_rta;
            }
            if (adv->is_rta) {
                adv->rta_user_score = adv_item->rta_user_score;
            }
            CDEBUG_LOG("get is_rta[%u] rta_user_score[%u] from proxy", adv->is_rta, adv->rta_user_score);
        }
        if (g_switches_on(enable_rta_exp_id)) {
            if ((g_besproxy_switches_on(enable_bes_rta_exp_id)) && (adv_item->rta_expid != 0)) {
                adv->rta_expid = adv_item->rta_expid;
            }
            CDEBUG_LOG("get rta_expid[%u] from proxy", adv->rta_expid);
        }
        if (g_switches_on(enable_multi_miningtypes_asplog) || g_switches_on(record_mining_type_list)) {
            if (g_besproxy_switches_on(record_mining_type_list)) {
                adv->mining_type_trigger_list.swap(adv_item->mining_type_list);
            }
            if (g_besproxy_switches_on(enable_multi_miningtypes_log)) {
                adv->mining_type_trigger_list.insert(adv->mining_type_trigger_list.end(),
                                                     adv_item->unit_mining_type_list.begin(),
                                                     adv_item->unit_mining_type_list.end());
            }
        }

        if (g_switches_on(enable_replace_old_adv_info_to_als)) {
            adv->old_idea_id = adv_item->idea_id;
            CDEBUG_LOG("get old_idea_id[%lu] in feedproxy_process", adv->old_idea_id);
        }
        if (g_switches_on(prog_super_framework)) {
            adv->com_idea_id = adv_item->com_idea_id;
            if (adv->com_idea_id == 0) {
                adv->com_idea_id = adv->idea_id;
            }
            CDEBUG_LOG("get com_idea_id from feedproxy [%lu]", adv->com_idea_id);
        }
        adv->word_id = adv_item->word_id;
        adv->bid = adv_item->bid;
        if (g_switches_on(enable_cache_pa_common)) {
            if (adv_item->pa_ad_source == bes::proxy::PA_AD_ADV) {
                adv->pa_is_from_adv = true;
            } else {
                adv->pa_is_from_adv = false;
            }
            CDEBUG_LOG("proxy adv[%lu] get pa is from adv [%d]", adv->idea_id, adv->pa_is_from_adv);
        }

        if (g_besproxy_switches_on(add_pic_csid)) {
            for (int i = 0; i < adv_item->pic_csid_list.size(); i++) {
                CDEBUG_LOG("feedproxy_res_pic_csid [%s]", adv_item->pic_csid_list[i].c_str());
                adv->pic_csid.emplace_back(adv_item->pic_csid_list[i]);
                uint64_t csid = csid_to_uint64(adv_item->pic_csid_list[i]);
                adv->pic_csid64.emplace_back(csid);
                CDEBUG_LOG("feedproxy_res_pic_csid64 [%lu]", csid);
            }
        }

        if (g_switches_on(get_pic_size_from_feedbs_res)) {
            if (adv_item->ad_pic_width != 0 && adv_item->ad_pic_height != 0) {
                adv->ad_pic_width = adv_item->ad_pic_width;
                adv->ad_pic_height = adv_item->ad_pic_height;
            }
            CDEBUG_LOG("feedbs_res_width is [%u], feedbs_res_height[%u]",
                        adv->ad_pic_width, adv->ad_pic_height);
        }

        {
            const new_dict::z::UserTrade::V *trade_dict = NULL;
            if (g_switches_on(use_user_trade_precise)) {
                if (trade_dict = UserTrade::seek(adv->user_id)) {
                    adv->trade_id = trade_dict->trade3(0);
                    CDEBUG_LOG("FOUND: in new dict user_id[%u] trade_id[%u]",
                                adv->user_id, adv->trade_id);
                } else {
                    adv->trade_id = 0;
                    CDEBUG_LOG("NOT FOUND: in new dict user_id[%u]", adv->user_id);
                }
            }
        }
        feedas::dict::UserTrade meg_trade_dict;
        if (xbuiltin::RESULT_FOUND ==
            MDict::seek<MEG_USER_TRADE_DICT,
                        dict::UserTrade>(adv->user_id, &meg_trade_dict)) {
            adv->meg_trade1 = meg_trade_dict.trade1();
            adv->meg_trade2 = meg_trade_dict.trade2();
            CDEBUG_LOG("usrid [%u] meg trade1[%u] meg trade2[%u]",
                        adv->user_id, adv->meg_trade1, adv->meg_trade2);
        } else {
            adv->meg_trade1 = 0;
            adv->meg_trade2 = 0;
            CDEBUG_LOG("NOT FOUND: meg_trade for user_id[%u]", adv->user_id);
        }
        if (g_switches_on(enable_anti_attribute_from_bs)) {
            if (g_switches_on(suspect_user_punish)) {
                if (adv_item->is_cheat == 1) {
                    adv->is_cheat = 1;
                    adv->cheat_reason = adv_item->cheat_reason;
                    CDEBUG_LOG("new cheat is_cheat[%u] cheat_reason[%u]",
                                adv->is_cheat, adv->cheat_reason);
                } else if (adv_item->is_cheat == 0 && adv_item->cheat_reason != 0) {
                    // is_cheat=0 && cheat_reson!=0代表疑似作弊，此时cheat_reason代表疑似作弊的层级
                    adv->is_suspect = 1;
                    adv->suspect_level = adv_item->cheat_reason;
                    // 疑似作弊客户按照展现概率(根据疑似等级查词表得到)打上惩罚标识
                    const feed::feedas::new_dict::z::SuspectPunishRatioDict::V *res_ptr = NULL;
                    if (adv->is_suspect == 1 && (res_ptr = SuspectPunishRatioDict::seek(adv->suspect_level)) != NULL) {
                        float show_prob = res_ptr->show_prob();
                        timeval ts;
                        gettimeofday(&ts, NULL);
                        std::srand(ts.tv_usec);
                        float rand_prob = (double)rand() / RAND_MAX;
                        if (rand_prob > show_prob) {
                            adv->is_hit_suspect_punish = 1;
                        }

                        if (FLAGS_bda_test) {
                            adv->is_hit_suspect_punish = 0;
                        }

                        CDEBUG_LOG("userid[%u], suspect_level[%u], show_prob[%f], rand_prob[%f]",
                                    adv->user_id, adv->suspect_level, show_prob, rand_prob);
                    }
                }
                CDEBUG_LOG("user_id[%u] is_suspect[%u] suspect_level[%u]",
                            adv->user_id, adv->is_suspect, adv->suspect_level);
            } else {
                adv->is_cheat = adv_item->is_cheat;
                adv->cheat_reason = adv_item->cheat_reason;
                CDEBUG_LOG("new cheat is_cheat[%u] cheat_reason[%u]",
                            adv->is_cheat, adv->cheat_reason);
            }
        } else {
            if (g_switches_on(cheat_user_punish)) {
                // anti_attribute = 1:101|2:202, 1表示是否作弊, 101表示作弊原因,|后面为预留字段
                std::vector<std::string> vector_a;
                std::vector<std::string> vector_b;
                boost::split(vector_a, adv_item->anti_attribute, boost::is_any_of("|"));
                if (!vector_a.empty()) {
                    boost::split(vector_b, vector_a[0], boost::is_any_of(":"));
                    if (vector_b.size() >= 2) {
                        try {
                            adv->is_cheat = boost::lexical_cast<uint32_t>(vector_b[0].c_str());
                            adv->cheat_reason = boost::lexical_cast<uint32_t>(vector_b[1].c_str());
                        } catch (boost::bad_lexical_cast &e) {
                            CWARNING_LOG("lexical_cast fail, e[%s]", e.what());
                        }
                    }
                }
                CDEBUG_LOG("user_id[%u] is_cheat[%u] cheat_reason[%u] anti_attribute[%s]",
                            adv->user_id, adv->is_cheat, adv->cheat_reason,
                            adv_item->anti_attribute.c_str());
            }
        }

        /*广告风险系数（进楼控制）*/
        if (g_switches_on(adv_risk_floor)) {
            if (g_besproxy_switches_on(risk_level_control)) {
                adv->floor_limit = adv_item->floor_limit;
                CDEBUG_LOG("adv[%lu] get floor_limit[%d] and item_info_floor_limit[%d]",
                            adv->idea_id, adv->floor_limit, adv_item->floor_limit);
            }
        }

        adv->ori_bid = adv->bid;
        CDEBUG_LOG("adv user[%u] ideaid[%lu] ori_bid[%u]", adv->user_id,
                    adv->idea_id, adv->ori_bid);

        adv->ad_type = adv_item->ad_type;
        adv->interest_id = adv_item->interest_id;
        CDEBUG_LOG("adv user[%u] ideaid[%lu] interest_id[%lu]", adv->user_id,
                    adv->idea_id, adv->interest_id);

        adv->source = adv_item->source;
        adv->bs_weight = adv_item->bs_weight;
        adv->fourth_class_interest_id = adv_item->fourth_class_interest_id;
        CDEBUG_LOG("adv user[%u] ideaid[%lu] fourth_class_interest_id[%lu] "
                    "source[%u] weight[%u]",
                    adv->user_id, adv->idea_id,
                    adv->fourth_class_interest_id, adv->source, adv->bs_weight);

        if (g_switches_on(enable_showq_to_asp)) {
            if (g_besproxy_switches_on(add_showq_tag)) {
                adv->showq = adv_item->showq;
                adv->is_selected_by_showq = adv_item->is_selected_by_showq;
                CDEBUG_LOG("adv[%lu] showq[%lu]", adv->idea_id, adv->showq);
            }
        }

        if (g_switches_on(enable_mtq_eplay_to_asp)) {
            // proxy开关关闭, 所以不赋值
            if (g_besproxy_switches_on(enable_mtq_eplay)) {
                adv->mtq_eplay_value = adv_item->mtq_eplay_value;
            }
            if (g_besproxy_switches_on(enable_mtq_eshow)) {
                adv->mtq_eshow_value = adv_item->mtq_eshow_value;
            }
            CDEBUG_LOG("mtq eplay value[%lu] mtq eshow value[%lu]", adv->mtq_eplay_value,
                        adv->mtq_eshow_value);
        }

        if (g_switches_on(intent_trigger_info_print)) {
            const IntentInfo &intent_info = adv_item->intent_info;
            adv->intent_info.query_sign = intent_info.query_sign();
            adv->intent_info.query = intent_info.query();
            adv->intent_info.branch = intent_info.branch();
            adv->intent_info.time_type = intent_info.time_type();
            adv->intent_info.rank = intent_info.rank();
            adv->intent_info.score = intent_info.score();
            adv->intent_info.intent_q = intent_info.intent_q();
            adv->intent_info.rsq = intent_info.rsq();
            adv->intent_info.pvr = intent_info.pvr();
            adv->intent_info.intent_level = intent_info.intent_level();
            adv->intent_info.query_trigger = intent_info.query_trigger();

            CDEBUG_LOG("bs return intent_info: query_sign[%lu] query[%s] branch[%u] time_type[%u] rank[%u] "
                        "score[%f] intent_q[%f] rsq[%f] pvr[%f] intent_level[%u] query_trigger[%s]",
                        adv->intent_info.query_sign, adv->intent_info.query.c_str(),
                        adv->intent_info.branch, adv->intent_info.time_type, adv->intent_info.rank,
                        adv->intent_info.score, adv->intent_info.intent_q, adv->intent_info.rsq,
                        adv->intent_info.pvr, adv->intent_info.intent_level, adv->intent_info.query_trigger.c_str());
        }

        if (g_switches_on(add_feed_ad_entity_info)) {
            if (g_besproxy_switches_on(add_feed_ad_entity_info)) {
                adv->feed_ad_entity_tag = adv_item->feed_ad_entity_tag;
                adv->feed_ad_entity_sign = adv_item->feed_ad_entity_sign;
                CDEBUG_LOG("add feed ad_entity_info, feed_ad_entity_tag[%s], "
                            "feed_ad_entity_sign[%lu]",
                            adv->feed_ad_entity_tag.c_str(), adv->feed_ad_entity_sign);
            }
        }

        if (g_besproxy_switches_on(multi_entity)) {
            adv->entity_item_list.swap(adv_item->entity_list);
            CDEBUG_LOG("content center entity list size[%u]", adv->entity_item_list.size());
        }

        if (g_besproxy_switches_on(enable_content_center_interest)) {
            adv->interest_item_list.swap(adv_item->interest_list);
            CDEBUG_LOG("content center entity list size[%u]", adv->interest_item_list.size());
        }

        if (g_switches_on(addi_limit) && g_besproxy_switches_on(ov_download_unit_whitelist)) {
            adv->target_type = adv_item->target_type;
        }

        if (FLAGS_multiquery_interface_update) {
            const IntentPackageInfo &intent_package_info = adv_item->intent_package_info;
            adv->intent_package_info.package_name_sign = intent_package_info.package_name_sign();
            adv->intent_package_info.query = intent_package_info.query();
            adv->intent_package_info.type = intent_package_info.type();
            adv->intent_package_info.rank = intent_package_info.rank();
            adv->intent_package_info.weight = intent_package_info.weight();
        }

        const GeneralTransInfo &general_trans_info = adv_item->general_trans_info;
        if (!g_besproxy_switches_on(add_general_trans_info)) {
            general_trans_info.Clear();
        }
        adv->video_height = general_trans_info.video_height();
        adv->video_width = general_trans_info.video_width();
        adv->video_poster_height = general_trans_info.video_poster_height();
        adv->video_poster_width = general_trans_info.video_poster_width();
        adv->has_league = general_trans_info.has_league();
        CDEBUG_LOG("feedproxy has_league[%u]", adv->has_league);
        adv->app_pkg.appendf("%lu", get_creat_sign64(general_trans_info.app_info().c_str()));
        CDEBUG_LOG("feedproxy app_info[%s] sign[%s]",
                    general_trans_info.app_info().c_str(), adv->app_pkg.c_str());
        if (g_switches_on(bes_ios_appid_dedup)) {
            adv->app_id = general_trans_info.app_info();
            CDEBUG_LOG("besas: adv->app_id[%s]", general_trans_info.app_info().c_str());
        }
        if (g_switches_on(bes_appid_to_action_type)) {
            adv->app_id_new = general_trans_info.app_id().empty() ? "-" : general_trans_info.app_id();
            CDEBUG_LOG("besas: adv->app_id_new[%s]", adv->app_id_new.c_str());
        }
        adv->age_interval = general_trans_info.age_interval();
        CDEBUG_LOG("adv ideaid[%lu] get age_interval[%s]", adv->idea_id, adv->age_interval.c_str());
        // 从bs得到是否为实时位置召回
        if (g_switches_on(area_wildcard_opt)) {
            adv->is_realtime_location = general_trans_info.is_realtime_loc_trigger();
            CDEBUG_LOG("adv ideaid[%lu] is_realtime_location [%u]",
                        adv->idea_id, adv->is_realtime_location);
        }
        if (g_switches_on(add_eshop_type) && general_trans_info.has_eshop_type()) {
            adv->eshop_type = general_trans_info.eshop_type();
            CDEBUG_LOG("feedproxy get eshop_type[%s]", adv->eshop_type.c_str());
        }
        
        if (g_switches_on(buy_sell_fix_temp_v6)) {
            adv->skip_media_package = general_trans_info.skip_media_package();
            CDEBUG_LOG("adv ideaid[%lu] skip_media_package[%u]",
                    adv->idea_id, adv->skip_media_package);
        }

        if (g_switches_on(eshop_tongtou_log_print) && general_trans_info.has_etrade()) {
            adv->etrade = general_trans_info.etrade();
            CDEBUG_LOG("adv unit[%lu] got etrade[%u] from bs.", adv->unit_id, adv->etrade);
        }

        if (g_switches_on(live_ads_use_passid) && general_trans_info.has_passid()) {
            adv->passid = general_trans_info.passid();
            CDEBUG_LOG("adv unit[%lu] got passid[%lu] from bs.", adv->unit_id, adv->passid);
        }

        if (g_switches_on(enable_use_bs_style_optimize_result) && g_switches_on(enable_style_optimzation_to_proxy) && general_trans_info.has_style_optimizaiton_result()) {
            adv->style_optimizaiton_result_from_bs = general_trans_info.style_optimizaiton_result();
            adv->is_get_style_optimizaiton_result_from_bs = true;
            CDEBUG_LOG("adv ideaid [%lu], get style_optimizaiton_result_from_bs [%u]", adv->idea_id, adv->style_optimizaiton_result_from_bs);
            if (g_switches_on(enable_bes_ctrq_use_style_optimization_schemas) && adv->style_optimizaiton_result_from_bs < td.aspreq_data.style_optimizaiton_template_pic_vec.size()) {
                adv->style_optimization_template_res = td.aspreq_data.style_optimizaiton_template_pic_vec[adv->style_optimizaiton_result_from_bs];
                if (adv->style_optimization_template_res != "")
                {
                    GenerateStyleDetailNew(q_ctx, adv, adv->style_optimization_res, adv->style_optimization_template_res);
                }
            }
        }

        if (g_switches_on(enable_fc_app_seek) && general_trans_info.has_ad_fc_app_info()) {
            adv->app_req_type = general_trans_info.ad_fc_app_info().app_req_type();
            adv->app_req_key = general_trans_info.ad_fc_app_info().app_req_key();
            CDEBUG_LOG("feedproxy get app_req_type[%lu] app_req_key[%s].", adv->app_req_type, adv->app_req_key.c_str());
        }

        if (g_switches_on(pa_add_ori_idea_title) && general_trans_info.has_pa_ori_idea_title()) {
            adv->pa_ori_idea_title = general_trans_info.pa_ori_idea_title();
            CDEBUG_LOG("feedproxy get pa_ori_idea_title[%s]", adv->pa_ori_idea_title.c_str());
        }

        if (g_switches_on(enable_add_cold_hot_adv_info)) {
            // 从bs中得到广告的冷热库信息
            if (general_trans_info.has_cold_hot_adv_type()) {
                adv->cold_hot_adv_type = general_trans_info.cold_hot_adv_type();
                CDEBUG_LOG("feedproxy get cold_hot_adv_type[%u]", adv->cold_hot_adv_type);
            }
        }

        if (g_switches_on(enable_storetag)) {
            if (general_trans_info.has_on_store_tag())
            {
                adv->on_store_tag = general_trans_info.on_store_tag();
            }
        }

        if (g_switches_on(enable_add_bes_unifide_sortq)) {
            // 从bs中得到广告的统一排序排序因子
            if (general_trans_info.has_cold_hot_adv_sortq()) {
                adv->cold_hot_adv_sortq = general_trans_info.cold_hot_adv_sortq();
                CDEBUG_LOG("feedproxy get cold_hot_adv_sortq[%.2f]", adv->cold_hot_adv_sortq);
            }
        }

        if (general_trans_info.has_bjh_id()) {
            adv->bjh_id = general_trans_info.bjh_id();
            CDEBUG_LOG("feedproxy get bjh_id[%lu]", general_trans_info.bjh_id());
        }

        if (g_switches_on(enable_project_id)) {
            if (general_trans_info.has_project_id()) {
                adv->project_id = general_trans_info.project_id();
                CDEBUG_LOG("feedproxy get project_id[%lu]", general_trans_info.project_id());
            }
        }

        if (g_switches_on(unit_plan_name_wildcard)) {
            if (general_trans_info.has_unit_name()) {
                adv->unit_name = general_trans_info.unit_name();
                CDEBUG_LOG("feedproxy get unit_name[%s]", adv->unit_name.c_str());
            }
            if (general_trans_info.has_plan_name()) {
                adv->plan_name = general_trans_info.plan_name();
                CDEBUG_LOG("feedproxy get plan_name[%s]", adv->plan_name.c_str());
            }
        }
        
        if (g_switches_on(enable_project_id_k_log)) {
            if (general_trans_info.has_plan_open_flag()) {
                adv->plan_open_flag = general_trans_info.plan_open_flag();
                CDEBUG_LOG("feedproxy get plan_open_flag[%lu]", adv->plan_open_flag);
            }
        }

        if (g_switches_on(enable_replace_url_outerid)) {
            if (general_trans_info.has_product_outerid()) {
                adv->product_outerid = general_trans_info.product_outerid();
            }
            CDEBUG_LOG("feedproxy get product_outerid[%s]", adv->product_outerid.c_str());
        }

        // 从bs获取度小店商品信息，取第一个product_id
        if (g_switches_on(enable_duxiaodian_order_optimize) && general_trans_info.has_product_ids()) {
            const char *str_to_split = general_trans_info.product_ids().c_str();
            adv->dxd_ori_product_id = general_trans_info.product_ids();
            base::StringSplitter sp(str_to_split, ',');
            if (sp)
            {
                std::string first_product_id(sp.field(), sp.length());
                adv->dxd_product_id = first_product_id;
            }
            CDEBUG_LOG("adv[%lu] ori_product_ids[%s] get_product_id[%s]",
                        adv->idea_id, str_to_split, adv->dxd_product_id.c_str());
        }

        // 从bs获取到归因类型
        if (g_switches_on(enable_attribute_list)) {
            if (general_trans_info.has_attribute_list()) {
                adv->attribute_list = general_trans_info.attribute_list();
                CDEBUG_LOG("adv[%lu] get attribute_list[%u]", adv->idea_id, adv->attribute_list);
            }
        }

        // 使用漏斗平台统计函数耗时
        struct timeval parse_mtq_start;
        struct timeval parse_mtq_end;

        if (g_switches_on(print_mtq_in_asp)) {
            uint32_t mtq_comb_res_size = 0;
            if (g_besproxy_switches_on(get_prog_mtq_from_bs) && adv_item->is_program_idea) {
                mtq_comb_res_size = adv_item->mtq_comb_res.size();
            }
            if (mtq_comb_res_size > 0) {
                adv_num_bs_mtq++;
                bs_mtq_value_t &bs_mtq_value = adv->bs_mtq_value;
                for (uint32_t i = 0; i < mtq_comb_res_size; i++) {
                    auto &mtq_comb_res = adv_item->mtq_comb_res[i];
                    bs_mtq_value.mtq_comb_ctrq = std::max(mtq_comb_res.mtq_comb_ctrq, bs_mtq_value.mtq_comb_ctrq);
                    bs_mtq_value.mtq_comb_cvrq = std::max(mtq_comb_res.mtq_comb_cvrq, bs_mtq_value.mtq_comb_cvrq);
                    if (g_switches_on(no_need_request_mtq)) {
                        adv->bs_mtq_map[mtq_comb_res.mtq_comb_key_sign] = bs_mtq_value;
                        CDEBUG_LOG("set bs_mtq_map[%lu] ctrq[%lf] cvrq[%lf]",
                                    mtq_comb_res.mtq_comb_key_sign,
                                    mtq_comb_res.mtq_comb_ctrq,
                                    mtq_comb_res.mtq_comb_cvrq);
                    }
                }
                // mtq值的监控
                ubmonitor::monitor_record_general_value(q_ctx, bs_mtq_value.mtq_comb_ctrq * Q_FACTOR * 1.0,
                                                        "ctr_mtq_value_from_bs", "program_idea");
                ubmonitor::monitor_record_general_value(q_ctx, bs_mtq_value.mtq_comb_cvrq * Q_FACTOR * 1.0,
                                                        "cvr_mtq_value_from_bs", "program_idea");
                CDEBUG_LOG("set idea[%lu] bs_mtq_value ctrq[%.2lf] cvrq[%.2lf]",
                            adv->idea_id,
                            bs_mtq_value.mtq_comb_ctrq,
                            bs_mtq_value.mtq_comb_cvrq);
                // 监控:有mtq返回广告的mtq数
                ubmonitor::monitor_record_general_value(q_ctx, mtq_comb_res_size * 1.0,
                                                        "mtq_num_from_bs", "program_idea");
            }
        }

        // 从bs得到：是否为竖版视频明投横版媒体场景
        if (g_switches_on(add_heng_pic_video_mingtou)) {
            adv->vertical_video_horizon_media_mingshi = general_trans_info.vertical_video_horizon_media_mingshi();
            CDEBUG_LOG("adv ideaid[%lu] vertical_video_horizon_media_mingshi [%u]",
                        adv->idea_id, adv->vertical_video_horizon_media_mingshi);
        }

        // 从bs得到：是否为dpa商品库竖版视频明投横版广告
        if (g_switches_on(is_pa_prod_vv2h)) {
            CDEBUG_LOG("is pa prod vv2h adv, ad_type[%i], pa_mt_id[%lu], cmatch[%i]",
                        adv_item->ad_type, adv_item->pa_mt_id, td.aspreq_data.cmatch[0]);
            if (td.is_cmatch_enable_pa_prod_vv2h &&
                (adv_item->ad_type == pa::dsp::interface::PRODUCT_CREATIVE ||
                    adv_item->ad_type == pa::dsp::interface::STORE_CREATIVE) &&
                (adv_item->pa_mt_id == MT_VERTICAL_VIDEO ||
                    adv_item->pa_mt_id == MT_HORIZONTAL_VIDEO))
            {
                adv->is_pa_prod_vv2h = true;
            }
        } else {
            adv->is_pa_prod_vv2h = general_trans_info.is_pa_prod_vv2h();
            CDEBUG_LOG("adv ideaid[%lu] is_pa_prod_vv2h [%u]", adv->idea_id, adv->is_pa_prod_vv2h);
        }

        /**
         * 激励视频增加视频的文件大小和时长大小，2018-12-26，add by hengleike
         * feedbs在general_trans_info中添加相关字段，feedproxy进行透传，由feedas进行接收
         */
        if (g_switches_on(set_reward_video_filesize_duration_into_asplog)) {
            std::string style_srcids = PD()->global_params_conf->encourage_video_style_srcids();
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            if (is_src_in_config(style_srcids, src_id)) {
                // 添加这个判断逻辑，是为了尽量避免不要因为激励视频影响到其他流量，也为了性能考虑
                adv->video_file_size = general_trans_info.video_file_size();
                adv->video_duration = general_trans_info.video_duration();
                CDEBUG_LOG("feedproxy reward video filesize:[%u] duration:[%u]",
                            adv->video_file_size, adv->video_duration);
            }
        } // g_switches_on(set_reward_video_filesize_duration_into_asplog) end

        if (g_switches_on(get_duration_from_bs)) {
            if (general_trans_info.has_video_duration()) {
                adv->duration_from_bs = general_trans_info.video_duration();
                CDEBUG_LOG("feedproxy get duration [%u] from bs",
                            adv->duration_from_bs);
            }
        }
        if (g_switches_on(get_videoid_from_bs)) {
            if (general_trans_info.has_video_id()) {
                adv->videoid_from_bs = std::to_string(general_trans_info.video_id());
                CDEBUG_LOG("feedproxy get video_id [%s] from bs",
                            adv->videoid_from_bs.c_str());
                adv->ori_videoid_from_bs = adv->videoid_from_bs; // videoid_from_bs 后续可能会被修改，这里拷贝一份原始数据使用
            }
        }
        if (g_switches_on(get_videourl_from_bs)) {
            if (general_trans_info.has_video_url()) {
                adv->videourl_from_bs = general_trans_info.video_url();
                CDEBUG_LOG("feedproxy get video_url [%s] from bs",
                            adv->videourl_from_bs.c_str());
            }
        }

        /**
         * 激励视频增加ad的下载数，评论数，星级评分,2018-12-13由ResponseProceesModule中迁移到此
         * add by hengleike
         */
        // 第一部分：三个数据指标的根据配置文件进行随机生成
        std::string style_srcids = PD()->global_params_conf->encourage_video_style_srcids();
        int src_id = TD(q_ctx).aspreq_data.src_id[0];
        if (is_src_in_config(style_srcids, src_id)) {

            CDEBUG_LOG("feedproxy encourage_video_style_info is_src_in_config");

            // 1.读取配置获得基数
            float score = PD()->global_params_conf->encourage_video_score_base();
            uint32_t downloads = PD()->global_params_conf->encourage_video_downloads_base();
            uint32_t comments = PD()->global_params_conf->encourage_video_comments_base();
            struct tm _tm;
            time_t t = time(NULL);
            struct tm *tm = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));
            tm->tm_hour = 0;
            tm->tm_min = 0;
            tm->tm_sec = 0;
            tm->tm_isdst = 0;
            uint64_t today_time = mktime(tm);

            if (g_switches_on(encourage_video_style_xinxin_nodiff)) {
                today_time = 1539187200;
            }

            // 2,在基数的基础上进行计算
            score += (today_time % 2 + adv->idea_id % 3) * 0.1;
            downloads += (today_time - FIXED_TIME) / 86400 * 100 + (adv->idea_id % 10) * 1000;
            comments += (today_time - FIXED_TIME) / 86400 * 50 + (adv->idea_id % 10) * 800;

            // 第二部分：在这里进行赋值，之后的模块中的数值以此为主
            // 1,对于三个指标赋值adv
            adv->reward_video_comments = comments;
            adv->reward_video_downloads = downloads;
            adv->reward_video_score = score;

            // 2,打印日志，并且注明是在feedproxy module中生成
            CDEBUG_LOG("feedproxy process module encourage_video_style_info:"
                        "score[%f], downloads[%d], comments[%d]",
                        score, downloads, comments);

            CDEBUG_LOG("feedproxy process module encourage_video_style_info:"
                        "score[%f], downloads[%d], comments[%d]",
                        score, downloads, comments);

            CDEBUG_LOG("feedproxy encourage_video_style_info end");

        } // if (is_src_in_config(style_srcids, src_id)) end

        if (g_switches_on(idea_open_flag)) {
            adv->idea_open_flag = general_trans_info.idea_open_flag();
            CDEBUG_LOG("adv open_flag [%lu]", adv->idea_open_flag);
        }

        if (g_switches_on(ideaid_created_time)) {
            std::string add_time = "";
            if (general_trans_info.has_add_time()) {
                add_time = general_trans_info.add_time();
            }
            struct tm tm;
            if (strptime(add_time.c_str(), "%Y-%m-%d %H:%M:%S", &tm) != NULL) {
                tm.tm_isdst = 0;
                adv->ideaid_created_time = mktime(&tm);
            } else {
                adv->ideaid_created_time = 0;
            }
            CDEBUG_LOG("adv ideaid add_time [%s], ideaid_created_time [%u]",
                        add_time.c_str(), adv->ideaid_created_time);
        }

        adv->bs_ocpc_rf_bid_ratio = general_trans_info.ocpc_rf_bid_ratio();
        adv->bs_ocpc_manual_bid_ratio = general_trans_info.ocpc_manual_bid_ratio();
        adv->bs_ocpc_level_bid_ratio = general_trans_info.ocpc_level_bid_ratio();
        CDEBUG_LOG("adv bs_ocpc_rf_bid_ratio[%.1f] bs_ocpc_manual_bid_ratio[%.1f] "
                    "bs_ocpc_level_bid_ratio[%.1f]",
                    adv->bs_ocpc_rf_bid_ratio,
                    adv->bs_ocpc_manual_bid_ratio, adv->bs_ocpc_level_bid_ratio);

        float ocpclab_stage_level_bid_ratio = general_trans_info.ocpclab_stage_level_bid_ratio();
        if (ocpclab_stage_level_bid_ratio < 1e-6) {
            ocpclab_stage_level_bid_ratio = 1.0;
        }
        adv->ocpclab_stage_level_bid_ratio = ocpclab_stage_level_bid_ratio;
        CDEBUG_LOG("adv ocpclab_stage_level_bid_ratio[%.2f]", adv->ocpclab_stage_level_bid_ratio);

        if (g_switches_on(bes_media_package)) {
            if (general_trans_info.has_media_package_match()) {
                const MediaPackage &media_package = general_trans_info.media_package_match();
                if (media_package.has_media_package_tag() && media_package.has_media_package_tag_version()) {
                    adv->media_package_tag = media_package.media_package_tag();
                    adv->media_package_tag_version = media_package.media_package_tag_version();
                    CDEBUG_LOG("bs return media_package_tag[%lu] media_package_tag_version[%u]",
                                adv->media_package_tag, adv->media_package_tag_version);
                }
            } else {
                CDEBUG_LOG("tagid and version is empty.");
            }
        }

        {
            const IntentPackageInfo &intent_keywords_info = adv_item->intent_keywords_info;
            adv->intent_keywords_info.package_name_sign = intent_keywords_info.package_name_sign();
            adv->intent_keywords_info.query = intent_keywords_info.query();
            adv->intent_keywords_info.type = intent_keywords_info.type();
            adv->intent_keywords_info.rank = intent_keywords_info.rank();
            adv->intent_keywords_info.weight = intent_keywords_info.weight();

            if (g_switches_on(intent_level_dy)) {
                adv->intent_keywords_info.intent_level = intent_keywords_info.intent_level();
            }
        }
        if (g_switches_on(asplog_crowds_source)) {
            adv->crowds_source = adv_item->crowds_source;
            CDEBUG_LOG("adv crowds_source[%u]", adv->crowds_source);
        }

        if (g_switches_on(feedbs_qvalue)) {
            adv->bsq_value = adv_item->bsq_value;
            adv->is_authentic_q = adv_item->is_authentic_q;
            {
                if (g_besproxy_switches_on(enable_predict_q_value_to_as)) {
                    adv->predict_q_value = adv_item->predict_q_value;
                    CDEBUG_LOG("adv[%lu] bsq_value[%u] is_authentic_q[%u] predict_q_value[%u]",
                                adv->idea_id, adv->bsq_value, adv->is_authentic_q, adv->predict_q_value);
                }
            }
        }

        adv->ad_flag = adv_item->ad_flag;
        CDEBUG_LOG("user[%u] ad_type[%u] ad_flag[%u]",
                    adv->user_id, adv->ad_type, adv->ad_flag);

        adv->match_type = adv_item->match_type;
        adv->word_type = adv_item->word_type;
        adv->word = adv_item->word.c_str();

        if (g_switches_on(ocpc_plus_ann)) {
            if (adv->match_type == MATCH_TYPE_OCPC_ANN) {
                adv->ocpc_plus_strategy_type |= OCPC_PLUS_ANN;
                CDEBUG_LOG("ocpc_plus_ann ideaid[%lu] ocpc_plus_strategy_type[%u]", adv->idea_id, adv->ocpc_plus_strategy_type);
            }
        }

        adv->ad_lib_src = adv_item->ad_lib_src;
        CDEBUG_LOG("adv user[%u] ideaid[%lu] get ad_lib_src[%u] from feedbs", adv->user_id, adv->idea_id, adv->ad_lib_src);

        if (g_besproxy_switches_on(encourage_video_mingtou_list_v1)) {
            adv->is_reward_video_mingtou = adv_item->is_reward_video_mingtou;
            CDEBUG_LOG("adv user[%u] ideaid[%lu] get is_reward_video_mingtou[%u] from feedbs",
                        adv->user_id, adv->idea_id, adv->is_reward_video_mingtou);
        }

        {
            cs_intent_query_info_t cs_intent_query_info;
            if (bsl::HASH_EXIST ==
                td._idx_process_query_list.get(adv_item->word.c_str(), &cs_intent_query_info)) {
                if (g_switches_on(no_parse_pamixer_res_diff)) {
                    if (adv_item->product_id / PRODUCT_ID_FEED_ALL * PRODUCT_ID_FEED_ALL != PRODUCT_ID_PA_ALL) {
                        adv->word_branch = cs_intent_query_info.branch;
                    }
                    CDEBUG_LOG("cur product_id[%u], word_branch[%d]", adv_item->product_id, adv->word_branch);
                } else {
                    adv->word_branch = cs_intent_query_info.branch;
                }
                CDEBUG_LOG("get word[%s] branch [%d]", adv_item->word.c_str(), adv->word_branch);
            }
        }

        adv->matchtype_priority = adv_item->matchtype_priority;

        if (adv_item->desc.empty() || adv_item->title.empty()) {
            CWARNING_LOG("adv[%lu] has no desc or title", adv->idea_id);
            continue;
        }

        if (g_switches_on(enable_snprintf_perf_opt)) {
            uint32_t src_len = adv_item->target_url.length() + 1;
            if (src_len > MAX_ADV_URL_LEN) {
                CFATAL_LOG("idea targeturl size greater than reserve size idea[%lu] real_size[%u]",
                            adv->idea_id,
                            src_len);
                continue;
            }
            memmove(adv->target_url, adv_item->target_url.c_str(), src_len);
        } else {
            snprintf(adv->target_url, sizeof(adv->target_url), "%s",
                        adv_item->target_url.c_str());
        }

        // target_url_sign
        uint32_t target_url_sign_tmp[2];
        creat_sign_fs64(adv->target_url, strlen(adv->target_url),
                        &target_url_sign_tmp[0], &target_url_sign_tmp[1]);
        adv->target_url_sign = ((uint64_t)(target_url_sign_tmp[0]) << 32) | target_url_sign_tmp[1];

        // gen ori_target_url
        if (g_switches_on(generate_ori_target_url_sign)) {
            adv->ori_target_url_sign = adv->target_url_sign;
            CDEBUG_LOG("target_url[%s] ori_target_url_sign[%lu]",
                        adv->target_url, adv->ori_target_url_sign);
        }

        if (g_switches_on(enable_snprintf_perf_opt)) {
            uint32_t src_len = strlen(adv_item->show_url.c_str()) + 1;
            if (src_len > MAX_ADV_URL_LEN) {
                CFATAL_LOG("idea showurl size greater than reserve size idea[%lu] real_size[%u]",
                            adv->idea_id,
                            src_len);
                continue;
            }
            memmove(adv->show_url, adv_item->show_url.c_str(), src_len);
        } else {
            snprintf(adv->show_url, sizeof(adv->show_url), "%s",
                        adv_item->show_url.c_str());
        }
        adv->ori_title = adv_item->title;
        adv->title = adv_item->title;
        // title_sign
        adv->title_sign = adv_item->title_sign;
        CDEBUG_LOG("adv userid[%u] ideaid[%lu] get title[%s] title_sign[%lu] from bs",
                    adv->user_id, adv->idea_id, adv->title.c_str(), adv->title_sign);

        // gen ori_title_sign
        if (g_switches_on(generate_ori_title_sign)) {
            adv->ori_title_sign = get_creat_sign64(adv->ori_title.c_str());
            CDEBUG_LOG("ori_title[%s] ori_title_sign[%lu]", adv->ori_title.c_str(), adv->ori_title_sign);
        }

        // brand, brand_sign
        adv->brand = adv_item->brand;
        adv->brand_sign = adv_item->brand_sign;
        CDEBUG_LOG("adv userid[%u] ideaid[%lu] get brand[%s] brand_sign[%lu] from bs",
                    adv->user_id, adv->idea_id, adv->brand.c_str(), adv->brand_sign);
        adv->subject = adv_item->subject;
        CDEBUG_LOG("cur subject is [%s]", adv->subject.c_str());

        adv->desc1 = adv_item->desc;
        adv->desc2 = "";

        adv->fdmc_id = adv_item->fdmc_id.c_str();
        CDEBUG_LOG("adv user[%u] ideaid[%lu] fdmcid[%s]", adv->user_id,
                    adv->idea_id, adv->fdmc_id.c_str());
        if (g_switches_on(fdmc_id_pics_sign_change) && is_transfer_pics_sign) {
            adv->fdmc_id = adv_item->pics_sign;
        }
        adv->atp_id = adv_item->atp_id;
        CDEBUG_LOG("adv user[%u] ideaid[%lu] get atp_id[%lu] from feedbs",
                    adv->user_id, adv->idea_id, adv->atp_id);
        if (g_switches_on(add_tb_category)) {
            if (g_besproxy_switches_on(trans_bcsvr_ip)) {
                adv->tb_category = adv_item->tb_category;
                if (g_besproxy_switches_on(fix_bda_diff)) {
                    adv->tb_category = "0.0.0.0";
                }
            } else {
                adv->tb_category = adv_item->tb_category;
            }
            CDEBUG_LOG("adv user[%u] ideaid[%lu] get tb_category[%s] from feedbs",
                        adv->user_id, adv->idea_id, adv->tb_category.c_str());
        }
        if (OcpcApiDict::seek(adv->unit_id) != NULL) {
            adv->is_ocpc_api_callback = true;
            CDEBUG_LOG("adv userid[%u] unitid[%lu] hit ocpc api callback", adv->user_id, adv->unit_id);
        } else {
            adv->is_ocpc_api_callback = false;
            CDEBUG_LOG("adv userid[%u] unitid[%lu] not hit ocpc api callback", adv->user_id, adv->unit_id);
        }
        adv->src_id = td.aspreq_data.src_id[0];

        adv->bid_type = adv_item->bid_type;
        adv->cpm_transfer = adv_item->cpm_transfer;
        CDEBUG_LOG("adv user[%u] unitid[%lu] get bid_type[%u], cpm_transfer[%lu] from feedbs",
                    adv->user_id, adv->unit_id, adv->bid_type, adv->cpm_transfer);

        {
            CDEBUG_LOG("DYNC_ocpc_field_from_bs switch is on");
            adv->bid_type = adv_item->bid_type;
            adv->ocpc_bid = adv_item->ocpc_bid;
            adv->ocpc_level = adv_item->ocpc_level;
            adv->trans_type = adv_item->trans_type;
            adv->trans_form = adv_item->trans_form;
            CDEBUG_LOG("adv user[%u] unitid[%lu] get bid_type[%u], ocpc_bid[%u], ocpc_level[%u],"
                        "trans_type[%u], trans_form[%u] from feedbs",
                        adv->user_id, adv->unit_id,
                        adv->bid_type, adv->ocpc_bid, adv->ocpc_level, adv->trans_type, adv->trans_form);
            if (adv->trans_form == OCPC_API) {
                adv->is_ocpc_api_callback = true;
                CDEBUG_LOG("adv unitid[%lu] trans_form[%u] is_ocpc_api_callback[%d]",
                            adv->unit_id, adv->trans_form, adv->is_ocpc_api_callback);
            }
            if (g_switches_on(add_ocpc_web_api)) {
                if (adv->trans_form == OCPC_WEB_API) {
                    adv->is_ocpc_api_callback = true;
                    CDEBUG_LOG("adv unitid[%lu] trans_form[%u] is_ocpc_api_callback[%d]",
                                adv->unit_id, adv->trans_form, adv->is_ocpc_api_callback);
                }
            }
        }

        if (g_switches_on(trans_id_from_feedbs)) {
            const GeneralTransInfo &general_trans_info = adv_item->general_trans_info;
            if (general_trans_info.has_trans_id()) {
                adv->ocpc_trans_id = general_trans_info.trans_id();
            }
            CDEBUG_LOG("adv[%lu] ocpc_trans_id[%u]",
                        adv->idea_id, adv->ocpc_trans_id);
        }
        if (g_switches_on(ocpc_deep_trans_info)) {
            const GeneralTransInfo &general_trans_info = adv_item->general_trans_info;
            if (general_trans_info.has_is_ocpc_deep()) {
                adv->is_ocpc_deep = general_trans_info.is_ocpc_deep();
                adv->is_ocpc_deep_mt = adv->is_ocpc_deep;
            }
            if (general_trans_info.has_deep_trans_type()) {
                adv->deep_trans_type = general_trans_info.deep_trans_type();
            }
            if (general_trans_info.has_deep_ocpc_bid()) {
                adv->deep_ocpc_bid = general_trans_info.deep_ocpc_bid();
            }
            if (general_trans_info.has_bsdeeproiq_value()) {
                adv->bsdeeproiq_value = general_trans_info.bsdeeproiq_value();
            }
            if (g_switches_on(add_bsdislikeq_to_log)) {
                if (general_trans_info.has_bs_dislikeq()) {
                    adv->bs_dislikeq = general_trans_info.bs_dislikeq();
                }
            }
            if (g_switches_on(parse_deep_ocpc_status)) {
                if (general_trans_info.has_deep_ocpc_status()) {
                    adv->deep_ocpc_status = general_trans_info.deep_ocpc_status();
                    CDEBUG_LOG("parse deep_ocpc_status[%u]", adv->deep_ocpc_status);
                }
            }
            if (g_switches_on(parse_roi_info)) {
                if (general_trans_info.has_roi_ratio()) {
                    adv->roi_ratio = general_trans_info.roi_ratio();
                    CDEBUG_LOG("parse roi_ratio[%u]", adv->roi_ratio);
                }
                if (general_trans_info.has_use_roi()) {
                    adv->use_roi = general_trans_info.use_roi();
                    CDEBUG_LOG("parse use_roi[%u]", adv->use_roi);
                }
            }
            if (adv->is_ocpc_deep == 1) {
                if (adv->deep_ocpc_bid <= adv->ocpc_bid) {
                    adv->ocpc_target_deep_cvr = Q_FACTOR;
                    CWARNING_LOG("adv[%lu] deep_ocpc_bid[%u] le ocpc_bid[%u].",
                                    adv->idea_id, adv->deep_ocpc_bid, adv->ocpc_bid);
                } else {
                    float tmp_value = (float)adv->ocpc_bid / adv->deep_ocpc_bid;
                    adv->ocpc_target_deep_cvr = (uint32_t)(tmp_value * Q_FACTOR);
                }
                if (g_switches_on(ocpc_deep_from)) {
                    adv->ocpc_deep_from = OCPX_DEEP_FROM_CUSTOMER;
                }
            }
            CDEBUG_LOG("adv[%lu] is_ocpc_deep[%u] deep_trans_type[%u] "
                        "deep_ocpc_bid[%u] ocpc_target_deep_cvr[%u] ocpc_deep_from[%u]",
                        adv->idea_id, adv->is_ocpc_deep, adv->deep_trans_type,
                        adv->deep_ocpc_bid, adv->ocpc_target_deep_cvr, adv->ocpc_deep_from);
        }
        if (g_switches_on(ad_user_model_attention_info)) {
            const GeneralTransInfo &general_trans_info = adv_item->general_trans_info;
            if (general_trans_info.has_ad_user_model_attention()) {
                adv->ad_user_model_attention = general_trans_info.ad_user_model_attention();
            }
            CDEBUG_LOG("adv[%lu] parse general trans info ad_user_model_attention[%s]",
                        adv->idea_id, adv->ad_user_model_attention.c_str());
        }
        if (g_switches_on(parse_static_attention_words)) {
            const GeneralTransInfo &general_trans_info = adv_item->general_trans_info;
            if (general_trans_info.has_static_attention_word()) {
                adv->static_attention_word = general_trans_info.static_attention_word();
            }
            CDEBUG_LOG("adv[%lu] parse general trans info static_attention_word[%s]",
                        adv->idea_id, adv->static_attention_word.c_str());
        }
        if (g_switches_on(ufc_tag_into_asplog)) {
            const GeneralTransInfo &general_trans_info = adv_item->general_trans_info;
            if (general_trans_info.has_plan_type()) {
                adv->plan_type = general_trans_info.plan_type();
            }
            if (general_trans_info.has_objective()) {
                adv->objective = general_trans_info.objective();
            }
            CDEBUG_LOG("adv[%lu] parse general trans info plan_type[%u], objective[%u]",
                        adv->idea_id, adv->plan_type, adv->objective);
        }

        if (g_switches_on(enable_risk_trade)) {
            const GeneralTransInfo &general_trans_info = adv_item->general_trans_info;
            if (general_trans_info.has_risk_control_trade_id()) {
                adv->risk_control_trade_id = general_trans_info.risk_control_trade_id();
                CDEBUG_LOG("adv[%lu] parse general trans info trade_id[%u]",
                            adv->idea_id, adv->risk_control_trade_id);
            }
        }

        if (g_switches_on(bes_target_tag_log)) {
            const GeneralTransInfo &general_trans_info = adv_item->general_trans_info;
            if (general_trans_info.has_bes_target_tag()) {
                adv->bes_target_tag = general_trans_info.bes_target_tag();
                CDEBUG_LOG("adv[%lu] parse general trans info bes_target_tag[%u]",
                            adv->idea_id, adv->bes_target_tag);
            }
        }

        if (g_switches_on(bes_bs_assistq_xbox)) {
            const GeneralTransInfo &general_trans_info = adv_item->general_trans_info;
            if (general_trans_info.has_besbs_assist_info()) {
                const BesbsAssistInfo &besbs_assist_info = general_trans_info.besbs_assist_info();
                if (besbs_assist_info.has_assistq_qvalue()) {
                    adv->bs_assistq_qvalue = besbs_assist_info.assistq_qvalue();
                    if (g_switches_on(bes_new_pv_assistq)) {
                        adv->bs_assistq_valid = besbs_assist_info.assistq_valid();
                        adv->bs_assistq_model_id = besbs_assist_info.assistq_model_id();
                        CDEBUG_LOG("adv[%lu] get bs bes_assist_in model_id[%u]", adv->idea_id, adv->bs_assistq_model_id);
                    }
                }
                CDEBUG_LOG("adv[%lu] get bs besbs_assist_info assistq_qvalue[%u]",
                            adv->idea_id, adv->bs_assistq_qvalue);
            }
        }

        if (g_switches_on(parse_bes_boost_info)) {
            const GeneralTransInfo &general_trans_info = adv_item->general_trans_info;
            if (general_trans_info.has_bes_boost_info()) {
                const BesBoostInfo &bes_boost_info = general_trans_info.bes_boost_info();
                if (bes_boost_info.has_bes_boost_id()) {
                    adv->bes_boost_info.bes_boost_id = bes_boost_info.bes_boost_id();
                    CDEBUG_LOG("adv[%lu] bes_boost_id[%lu]", adv->idea_id, adv->bes_boost_info.bes_boost_id);
                }
                if (bes_boost_info.has_bes_boost_type()) {
                    adv->bes_boost_info.bes_boost_type = bes_boost_info.bes_boost_type();
                    CDEBUG_LOG("adv[%lu] bes_boost_type[%u]", adv->idea_id, adv->bes_boost_info.bes_boost_type);
                }
                if (bes_boost_info.has_bes_boost_target_budget()) {
                    adv->bes_boost_info.bes_boost_target_budget = bes_boost_info.bes_boost_target_budget();
                    CDEBUG_LOG("adv[%lu] bes_boost_target_budget[%lu]",
                                adv->idea_id, adv->bes_boost_info.bes_boost_target_budget);
                }
                if (bes_boost_info.has_bes_boost_spend_budget()) {
                    adv->bes_boost_info.bes_boost_spend_budget = bes_boost_info.bes_boost_spend_budget();
                    CDEBUG_LOG("adv[%lu] bes_boost_spend_budget[%lu]",
                                adv->idea_id, adv->bes_boost_info.bes_boost_spend_budget);
                }
                if (bes_boost_info.has_bes_boost_cpm_delta()) {
                    adv->bes_boost_info.bes_boost_cpm_delta = bes_boost_info.bes_boost_cpm_delta();
                    CDEBUG_LOG("adv[%lu] bes_boost_cpm_delta[%lu]",
                                adv->idea_id, adv->bes_boost_info.bes_boost_cpm_delta);
                    if (g_switches_on(bes_boost_cpmdelta_fix)) {
                        adv->bes_boost_info.bes_boost_cpm_delta = (uint64_t)(bes_boost_info.bes_boost_cpm_delta() / 10);
                        CDEBUG_LOG("adv[%lu] update bes_boost_cpm_delta[%lu]",
                                    adv->unit_id, adv->bes_boost_info.bes_boost_cpm_delta);
                    }
                }
                if (bes_boost_info.has_bes_boost_exit_status()) {
                    adv->bes_boost_info.bes_boost_exit_status = bes_boost_info.bes_boost_exit_status();
                    CDEBUG_LOG("adv[%lu] bes_boost_exit_status[%u]",
                                adv->idea_id, adv->bes_boost_info.bes_boost_exit_status);
                }

                // 新增排序、计价、报价调整系数
                if (g_switches_on(bes_boost_support_update)) {
                    if (bes_boost_info.has_bes_boost_cpm_ratio()) {
                        adv->bes_boost_info.bes_boost_cpm_ratio = bes_boost_info.bes_boost_cpm_ratio();
                    }
                    if (bes_boost_info.has_bes_boost_price_ratio()) {
                        adv->bes_boost_info.bes_boost_price_ratio = bes_boost_info.bes_boost_price_ratio();
                    }
                    if (bes_boost_info.has_bes_boost_adcpm_ratio()) {
                        adv->bes_boost_info.bes_boost_adcpm_ratio = bes_boost_info.bes_boost_adcpm_ratio();
                    }
                    CDEBUG_LOG("adv[%lu] get bes_boost_cpm_ratio[%f] bes_boost_price_ratio[%f] "
                                "bes_boost_adcpm_ratio[%f]",
                                adv->idea_id, adv->bes_boost_info.bes_boost_cpm_ratio,
                                adv->bes_boost_info.bes_boost_price_ratio, adv->bes_boost_info.bes_boost_adcpm_ratio);
                }

                if (g_switches_on(bes_bs_assistq_xbox)) {
                    if (bes_boost_info.has_bes_boost_sort_target()) {
                        adv->bes_boost_info.bes_boost_sort_target = bes_boost_info.bes_boost_sort_target();
                    }
                    if (bes_boost_info.has_bes_boost_bs_cpm_ratio()) {
                        adv->bes_boost_info.bes_boost_bs_cpm_ratio = bes_boost_info.bes_boost_bs_cpm_ratio();
                    }
                    if (bes_boost_info.has_bes_boost_as_cpm_ratio()) {
                        adv->bes_boost_info.bes_boost_as_cpm_ratio = bes_boost_info.bes_boost_as_cpm_ratio();
                    }
                    CDEBUG_LOG("adv[%lu] get bes_boost_sort_target[%u] bes_boost_bs_cpm_ratio[%f] "
                                "bes_boost_as_cpm_ratio[%f]",
                                adv->idea_id,
                                adv->bes_boost_info.bes_boost_sort_target,
                                adv->bes_boost_info.bes_boost_bs_cpm_ratio,
                                adv->bes_boost_info.bes_boost_as_cpm_ratio);
                }
            }
        }

        if (g_switches_on(parse_unit_add_time)) {
            const GeneralTransInfo &general_trans_info = adv_item->general_trans_info;
            std::string unit_add_time = "";
            if (general_trans_info.has_unit_add_time()) {
                unit_add_time = general_trans_info.unit_add_time();
            }
            struct tm tm;
            if (strptime(unit_add_time.c_str(), "%Y-%m-%d %H:%M:%S", &tm) != NULL) {
                tm.tm_isdst = 0;
                adv->unitid_created_time = mktime(&tm);
            } else {
                adv->unitid_created_time = 0;
            }
            CDEBUG_LOG("adv unitid add_time [%s], unitid_created_time [%u]",
                        unit_add_time.c_str(), adv->unitid_created_time);
        }

        if (g_switches_on(enable_inherit_info)
            || g_switches_on(enable_one_click_inherit)
            || g_switches_on(enable_one_click_inherit_only_q)) {
            if (general_trans_info.has_inherit_status()) {
                adv->inherit_status = general_trans_info.inherit_status();
            }
            CDEBUG_LOG("adv ideaid:%lu get inherit_status:%u.", adv->idea_id, adv->inherit_status);
            CDEBUG_LOG("one_click_inherit adv ideaid:%lu get inherit_status:%u.", adv->idea_id, adv->inherit_status);
        }

        if (g_switches_on(enable_one_click_lift)) {
            if (general_trans_info.has_lift_budget_id()) {
                adv->lift_budget_id = general_trans_info.lift_budget_id();
            }
            if (general_trans_info.has_lift_budget()) {
                adv->lift_budget = general_trans_info.lift_budget();
            }
            if (general_trans_info.has_lift_start_time()) {
                adv->lift_start_time = general_trans_info.lift_start_time();
            }
            CDEBUG_LOG("adv planid:%lu get lift_budget_id:%lu lift_budget:%u lift_start_time:%lu.",
                        adv->plan_id, adv->lift_budget_id, adv->lift_budget, adv->lift_start_time);

            is_one_click_lift(q_ctx, adv);
            CDEBUG_LOG("planid: %lu is_enter_one_click_lift: %d", adv->plan_id, adv->is_enter_one_click_lift);
        }

        if (g_switches_on(enable_bid_source_into_log)) {
            if (g_besproxy_switches_on(proxy_use_bid_source_field)) {
                adv->bid_source = adv_item->bid_source;
                CDEBUG_LOG("adv[%lu] get bid_source[%u] from proxy",
                            adv->unit_id, adv->bid_source);
            }
        }

        if (g_besproxy_switches_on(proxy_use_pay_type_field) || g_besproxy_switches_on(fetch_pay_type_from_pamixer)) {
            adv->pay_type = adv_item->pay_type;
            CDEBUG_LOG("adv[%lu] get pay_type[%u] from proxy",
                        adv->idea_id, adv->pay_type);
        }

        adv->bsroiq = adv_item->bsroiq;
        adv->coec_trans_sum = adv_item->coec_trans_sum;
        adv->coec_click_sum = adv_item->coec_click_sum;
        CDEBUG_LOG("adv unitid[%lu] bsroiq[%u] coec_trans_sum[%u] coec_click_sum[%u]",
                    adv->unit_id, adv->bsroiq, adv->coec_trans_sum, adv->coec_click_sum);

        if (g_switches_on(ctcvrq_value_from_bs)) {
            adv->ctcvrq_value = adv_item->ctcvrq_value;
            adv->is_ocpc_cpm_by_ctcvrq_value = adv_item->is_ocpc_cpm_by_ctcvrq_value;
            adv->ctcvrq_ocpc_bid_ratio = adv_item->ctcvrq_ocpc_bid_ratio;
            CDEBUG_LOG("ctcvrq_value[%u] is_ocpc_cpm_by_ctcvrq_value[%u] ctcvrq_ocpc_bid_ratio[%f]",
                        adv->ctcvrq_value, adv->is_ocpc_cpm_by_ctcvrq_value, adv->ctcvrq_ocpc_bid_ratio);
        }

        adv->ocpc_explore_mode = adv_item->ocpc_explore_mode;
        CDEBUG_LOG("adv unitid[%lu] ocpc_explore_mode[%u]",
                    adv->unit_id, adv->ocpc_explore_mode);

        if (g_switches_on(enable_ocpc_plus_from_bs)) {
            adv->ocpc_plus_strategy = adv_item->ocpc_lab_strategy;
            if (adv->ocpc_plus_strategy & 1 == 1) {
                adv->is_ocpc_plus = 1;
            }
            CDEBUG_LOG("adv unitid[%lu] ideaid[%lu] ocpc_plus[%u] ocpc_lab_strategy [%u]",
                        adv->unit_id, adv->idea_id, adv->is_ocpc_plus, adv->ocpc_plus_strategy);
        }

        // ocpc零启动 && ocpc关闭实验
        if (g_switches_on(ocpc_exp_zero_start)) {
            adv->ocpc_exp_tag = adv_item->ocpc_exp_tag;

            // 关闭ocpc实验，将二阶段改为第一阶段
            if (adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_REVERSE_UNIT ||
                adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_REVERSE_TRADE2 ||
                adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_REVERSE_TRADE1 ||
                adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_REVERSE_DEFAULT ||
                adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_REVERSE_ORIBID) {

                adv->roiq_bagging_mode = OCPC_SECOND_LEVEL_OFF;

                // ocpc零启动暗投
            } else if (adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_ZERO_START_UNIT_AT ||
                        adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_ZERO_START_USER_AT) {

                adv->roiq_bagging_mode = OCPC_ZERO_START_AT;

                // ocpc零启动明投
            } else if (adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_ZERO_START_UNIT_MT ||
                        adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_ZERO_START_USER_MT) {

                adv->roiq_bagging_mode = OCPC_ZERO_START_MT;
            }

            CDEBUG_LOG("adv ideaid[%lu] unitid[%lu] ocpc_exp_tag[%u] roiq_bagging_mode[%u]",
                        adv->idea_id, adv->unit_id, adv->ocpc_exp_tag, adv->roiq_bagging_mode);
        }

        if (g_switches_on(is_ocpc_cancel_1stage_from_bs)) {
            adv->is_ocpc_cancel_1stage = adv_item->is_ocpc_cancel_1stage;
            CDEBUG_LOG("adv user[%u] unitid[%lu] is_ocpc_cancel_1stage[%d] from feedbs",
                        adv->user_id, adv->unit_id, adv->is_ocpc_cancel_1stage);
        }

        if (bes::proxy::MINING_TYPE_DEFAULT != adv_item->mining_type) {
            adv->mining_type = adv_item->mining_type;
            CDEBUG_LOG("adv userid[%u], mining_type[%u]", adv->user_id, adv->mining_type);
        }
        if (TD(q_ctx).bes_high_quality_advs_info[BHQ_TU_HIT] && adv->mining_type == MINING_TYPE_SEEK_UPIN_ADS) {
            TD(q_ctx).bes_high_quality_advs_info[BHQ_FEEDADPLUS_RESPONSE_NUM]++;
            CDEBUG_LOG("BHQ_RESPONSE adv ideaid[%lu], mining_type[%u]", adv->idea_id, adv->mining_type);
        }

        adv->mt_id = adv_item->mt_id;
        if (adv->mt_id == 2) {
            adv->mt_id = SB_WAP_SINGLE_PIC_STYLENO;
        } else if (adv->mt_id == 3) {
            adv->mt_id = SB_WAP_MULTI_PIC_STYLENO;
        }

        adv->ori_mt_id = adv_item->ori_mt_id;
        CDEBUG_LOG("set ori_mt_id to mt_id");

        if (FLAGS_program_idea && g_switches_on(program_idea)) {
            // 这里判断mt赋值is_program_idea，只会作用于老框架
            // 新框架会读取bs回传的is_prog_adv
            if (PROGRAM_IDEA_STYLENO == adv->mt_id) {
                adv->is_program_idea = true;
                td.bs_res_prog_adv_num++;
                CDEBUG_LOG("adv[%lu] set is_program_idea", adv->idea_id);
            }
            if (PROGRAM_IDEA_DOWNLOAD_STYLENO == adv->mt_id) {
                adv->is_program_idea = true;
                adv->is_program_download_mt = true;
                td.bs_res_prog_adv_num++;
                CDEBUG_LOG("adv[%lu] set is_program_idea", adv->idea_id);
            }
        }

        if (g_switches_on(prog_super_framework)) {
            if (general_trans_info.has_is_prog_adv()) {
                adv->is_prog_adv = general_trans_info.is_prog_adv();
                if (adv->is_prog_adv) {
                    if (adv->is_program_idea) {
                        // 防止bs的返回令is_program_idea和is_prog_adv同时为true
                        CFATAL_LOG("idea[%lu] is_prog_adv and is_program_idea both true!", adv->idea_id);
                        adv->is_prog_adv = 0;
                    } else {
                        td.bs_res_prog_adv_num++;
                    }
                }
                // 做好打点的兼容，返回的程序化idea数量要监控。
                // 不再标记是否是下载样式is_program_download_mt
                // 用到is_program_download_mt的策略都会失效
                // is_program_idea字段不会赋值为1，因此老框架不执行
                // 新框架会读取bs回传的is_prog_adv
                CDEBUG_LOG("feedproxy get is_prog_adv[%d]", adv->is_prog_adv);
            }
            if (general_trans_info.has_compose_id()) {
                // 程序化创意的组合id，用于打点
                adv->compose_id = general_trans_info.compose_id();
                CDEBUG_LOG("feedproxy get compose_id[%lu]", adv->compose_id);
            }
            if (general_trans_info.has_title_element_id()) {
                // 程序化创意的标题元素id，用于打点
                adv->title_element_id = general_trans_info.title_element_id();
                CDEBUG_LOG("feedproxy get title_element_id[%lu]", adv->title_element_id);
                if (g_switches_on(enable_prog_idea_element_id_fix)) {
                    adv->program_title_id = general_trans_info.title_element_id();
                    CDEBUG_LOG("adv mt_id[%u], feedproxy get program_title_id[%lu]", adv->mt_id, adv->program_title_id);
                }
            }
            if (general_trans_info.has_media_element_id()) {
                // 程序化创意的图片/视频元素id，用于打点
                adv->media_element_id = general_trans_info.media_element_id();
                CDEBUG_LOG("feedproxy get media_element_id[%lu]", adv->media_element_id);
                if (g_switches_on(enable_prog_idea_element_id_fix)) {
                    if (td.video_mt_id_set.find(adv->mt_id) != td.video_mt_id_set.end()) {
                        adv->program_video_id = general_trans_info.media_element_id();
                        CDEBUG_LOG("adv mt_id[%u], feedproxy get program_video_id[%lu]", adv->mt_id, adv->program_video_id);
                    } else {
                        adv->program_pic_id.emplace_back(general_trans_info.media_element_id());
                        CDEBUG_LOG("adv mt_id[%u], feedproxy get program_pic_id[%lu]", adv->mt_id, adv->program_pic_id.back());
                    }
                }
            }
            if (general_trans_info.has_program_strategy()) {
                // 程序化创意的产品策略，比如随机、mtq优选、建筑大师等，共用此字段，as只打点
                adv->program_strategy = general_trans_info.program_strategy();
                CDEBUG_LOG("feedproxy get program_strategy[%u]", adv->program_strategy);
            }
            // TODO
            // is_picture_set = ???
            // according to mt_id and program_strategy, you can calculate is_picture_set
            // prog_stage_comb = ???
            // how to calculate adv_data.prog_stage_comb
        }

        if (FLAGS_enable_title_normalize && g_switches_on(enable_title_normalize)) {
            CDEBUG_LOG("normalize title switch is on");
            normalize_title(adv->title, adv->normalized_title, adv->mt_id);
            CDEBUG_LOG("feed normalize title: ori_title is [%s]", adv->title.c_str());
            adv->title = adv->normalized_title;
            CDEBUG_LOG("feed normalize title: normalized_title is [%s]", adv->title.c_str());
        }

        if (g_switches_on(enable_snprintf_perf_opt)) {
            uint32_t src_len = strlen(adv_item->mt_json.c_str()) + 1;
            if (src_len > MAX_ADV_JSON_LEN) {
                CFATAL_LOG("idea json size greater than reserve size idea[%lu] real_size[%u]",
                            adv->idea_id,
                            src_len);
                continue;
            }
            memmove(adv->mt_json, adv_item->mt_json.c_str(), src_len);
        } else {
            snprintf(adv->mt_json, sizeof(adv->mt_json), "%s", adv_item->mt_json.c_str());
        }
        CDEBUG_LOG("adv[%lu] get mt_json[%s] from proxy",
                    adv->idea_id, adv->mt_json);
        CDEBUG_LOG("adv[%lu] get mt_id[%d] from proxy_mt_id[%d]",
                    adv->idea_id, adv->mt_id, adv_item->mt_id);

        if (g_switches_on(magic_is_open)) {
            adv->pic3_transform_allowed = adv_item->pic_transform_flag;
            CDEBUG_LOG("set adv[%lu] pic_transfer_flag[%u]", adv->idea_id, adv->pic3_transform_allowed);
        }

        adv->product_id = adv_item->product_id;
        CDEBUG_LOG("set adv[%lu] product_id[%ld]", adv->idea_id, adv->product_id);

        adv->is_cpv_mode = adv_item->is_cpv_mode;
        adv->is_video_idea_exp = adv_item->is_video_idea_exp;
        adv->video_price_ratio = adv_item->video_price_ratio;
        // adv->user_ad_relevance = adv_item->user_ad_relevance;

        {
            adv->app_category = adv_item->app_category;
            CDEBUG_LOG("adv user[%u] ideaid[%u] get app_category[%s] from feedbs",
                        adv->user_id, adv->idea_id, adv->app_category.c_str());
        }

        if (g_switches_on(add_kaiwu_location)) {
            CDEBUG_LOG("DYNC_kaiwu_location switch is on");
            adv->kw_pid = adv_item->kw_pid;
            adv->kw_cid = adv_item->kw_cid;
            CDEBUG_LOG("adv[%lu] get kw_pid[%lu]  kw_cid[%lu] from feedbs",
                        adv->idea_id, adv->kw_pid, adv->kw_cid);
        }

        if (g_switches_on(andersen_status_from_bs)) {
            adv->andersen_status = adv_item->andersen_status;
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] get andersen_status[%u]",
                        adv->user_id, adv->idea_id, adv->andersen_status);
        }

        if (g_switches_on(smart_title)) {

            if (g_besproxy_switches_on(smart_title)) { 
                adv->tit_t = adv_item->tit_t;
                adv->tit_id = adv_item->tit_id;
                adv->ideaid_title = adv_item->ideaid_title;
                CDEBUG_LOG("adv userid[%u] ideaid[%lu] tit_t[%u] "
                            "tit_id[%u] ideaid_title[%s] from proxy",
                            adv->user_id, adv->idea_id,
                            adv->tit_t, adv->tit_id, adv->ideaid_title.c_str());
            }
            if (g_switches_on(print_smart_title_info) && g_besproxy_switches_on(set_smart_title_info)) {
                // get info from feedproxy
                adv->smart_title_info = adv_item->smart_title_info;
                CDEBUG_LOG("adv userid[%u] ideaid[%lu] get smart_title_info[%s] from proxy",
                            adv->user_id, adv->idea_id, adv->smart_title_info.c_str());
            }
        }

        if (g_switches_on(open_flag_from_bs)) {
            CDEBUG_LOG("open_flag_from_bs is on");
            if (g_besproxy_switches_on(add_unit_business_tag)) {
                adv->open_flag = adv_item->open_flag;
                CDEBUG_LOG("adv userid[%u] ideaid[%lu] get open_flag[%lu]",
                            adv->user_id, adv->idea_id, adv->open_flag);
            }

            if ((adv->open_flag & ONLY_DEEPLINK_FLAG) > 0) {
                adv->only_deeplink = 1;
            }
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] get only_deeplink[%u]",
                        adv->user_id, adv->idea_id, adv->only_deeplink);

            if ((adv->open_flag & REC_REASON_DISCARD_FLAG) > 0) {
                adv->rec_reason_discard_flag = 1;
            }
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] get rec_reason_discard_flag[%u]",
                        adv->user_id, adv->idea_id, adv->rec_reason_discard_flag);
        }

        if (g_switches_on(business_tag_from_bs) && g_besproxy_switches_on(add_unit_business_tag)) {
            CDEBUG_LOG("business_tag_from_bs is on");
            adv->business_tag = adv_item->business_tag;
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] get business_tag[%s]",
                        adv->user_id, adv->idea_id, (adv->business_tag).c_str());
        }

        if (g_switches_on(get_title_normalize_from_proxy) && g_besproxy_switches_on(set_normalized_title)) {
            adv->normalized_title = adv_item->normalized_title;
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] get normalized_title[%s] from proxy",
                        adv->user_id, adv->idea_id, adv->normalized_title.c_str());
        }

        if (g_switches_on(intent_intension)) {
            adv->intent_intension = adv_item->intent_intension;
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] get intent_intension[%u]",
                        adv->user_id, adv->idea_id, adv->intent_intension);
        }

        if (g_switches_on(bes_media_info) && g_besproxy_switches_on(bes_media_info)) {
            adv->media_category = adv_item->media_category;
            adv->media_name = adv_item->media_name;
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] get media_cate[%u] media_name[%s]",
                        adv->user_id, adv->idea_id, adv->media_category, (adv->media_name).c_str());
        }

        // 升级智能人群日志打点
        // 1. 智能人群 mining_type in auto_media_mining_type_list
        // 2. bes_target_tag == 0 都是cache流量, 先简易用之前的td._automedia_userid_map_tag中存储的userid->tag的映射进行补充
        if (g_switches_on(auto_media_update_feedas_v5)
            && (auto_media_mining_type_set.find(adv->mining_type) != auto_media_mining_type_set.end())
            && adv->bes_target_tag == 0) {

            CDEBUG_LOG("auto_media_update_feedas_v5 (FeedproxyProcessModule): "
                        "adv userid[%lu] ideaid[%lu] mining_type[%u] bes_target_tag[%u]",
                        adv->user_id, adv->idea_id, adv->mining_type, adv->bes_target_tag);
            uint64_t tmp_user_id = adv->user_id; // userid暂存
            // 若map中已存储了本userid
            if (td._automedia_userid_map_tag.find(tmp_user_id) != td._automedia_userid_map_tag.end()) {
                // 打点tag
                uint32_t tmp_bes_target_tag = td._automedia_userid_map_tag[tmp_user_id];
                // bes_target_tag打点
                adv->bes_target_tag = tmp_bes_target_tag;
                // asp日志打点tag
                adv->media_name = std::to_string(tmp_bes_target_tag);

                CDEBUG_LOG("in automedia_userid_map_tag (FeedproxyProcessModule) "
                            "adv userid[%lu] ideaid[%lu] mining_type[%u] bes_target_tag[%u] media_name[%s]",
                            adv->user_id, adv->idea_id, adv->mining_type, adv->bes_target_tag, (adv->media_name).c_str());
            }
        }

        if (g_switches_on(get_enetity_id_from_proxy) && g_besproxy_switches_on(add_entity_id)) {
            adv->entity_id_new = adv_item->entity_id;
            CDEBUG_LOG("adv userid[%u] get entity_id_new[%lu]",
                        adv->user_id, adv->entity_id_new);
        }

        adv->life_stage = adv_item->life_stage;
        CDEBUG_LOG("feedproxy adv life_stage = [%u] in winfoid[%lu]",
                    adv->life_stage, adv_item->winfo_id);

        // 以下为pamixer独有字段
        // pa_match_type
        if (g_switches_on(pa_in_asp_response)) {
            // get poi info from kaiwu
            uap::utility::ei_transformer::mizong::UserLocations *user_locs;
            if (g_switches_on(add_new_intent) && td._is_req_intent) {
                user_locs = &(intent_ctx->_kaiwu_attr.kaiwu_user_locations);
            } else {
                user_locs = &(kaiwu_ctx->_kaiwu_attr.kaiwu_user_locations);
            }
            if (user_locs->current_locations_size() != 0) {
                if (user_locs->current_locations(0).has_mct_lat_lng()) {
                    adv->pa_lat = user_locs->current_locations(0).mct_lat_lng().lat();
                    adv->pa_lng = user_locs->current_locations(0).mct_lat_lng().lng();
                }
            }
            adv->pa_adv_trigger_type = adv_item->pa_adv_trigger_type;
            adv->pa_bid_word_type = adv_item->pa_bid_word_type;
            adv->pa_extend_word_type = adv_item->pa_extend_word_type;
            adv->app_filter_method = adv_item->app_filter_method;
            adv->app_tag = adv_item->app_tag;
            adv->app_timestamp = adv_item->app_timestamp;
            adv->pa_replace_picture_num = adv_item->pa_replace_picture_num;
            adv->is_water_mark = adv_item->is_water_mark;
            adv->is_floating_layer = adv_item->is_floating_layer;
            adv->pa_mt_id = adv_item->pa_mt_id;
            adv->pa_unit_info = adv_item->pa_unit_info;

            CDEBUG_LOG("adv[%lu] bid_word_type[%u] extend_word_type[%u] adv_trigger_type[%u]"
                        " app_filter_method[%u] app_tag[%lu] app_timestamp[%u] replace_picture_num[%u]"
                        " is_water_mark[%d] is_floating_layer[%d] pa_mt_id[%lu] unit_info[%lu]",
                        adv->unit_id, adv->pa_bid_word_type, adv->pa_extend_word_type,
                        adv->pa_adv_trigger_type, adv->app_filter_method, adv->app_tag,
                        adv->app_timestamp, adv->pa_replace_picture_num, adv->is_water_mark,
                        adv->is_floating_layer, adv->pa_mt_id, adv->pa_unit_info);

            adv->pa_product_trigger_type_list.swap(adv_item->pa_product_trigger_type_list);
        }

        adv->product_set_id = adv_item->product_set_id;
        adv->product_list.swap(adv_item->product_list);

        // appsid+tu粒度的标题控制逻辑（trunc_bottom~trunc_top个字符范围内）
        if (g_switches_on(enable_appsid_tu_title_trunc)) {
            const char *app_sid = td.aspreq_data.chargelog[0].app_sid;
            const char *tu = td.aspreq_data.chargelog[0].tu;

            // 判断appsid及tu是否为空或与?认值相??
            if (app_sid != NULL && tu != NULL && app_sid[0] != '\0' && tu[0] != '\0') {
                uint32_t trunc_bottom_tmp = td.title_trunc_bottom_num;
                uint32_t trunc_top_tmp = td.title_trunc_top_num;
                // 上下限异常
                if (trunc_bottom_tmp == 0 && trunc_top_tmp == 0) {
                    CDEBUG_LOG("In appsid tu title truncate (FeedProxyModule) trunc_top_num and trunc_bottom_num invalid");
                } else {
                    // 上下限正常
                    std::string adv_title = adv->title;
                    if (gbk_str_length(adv_title) < trunc_bottom_tmp) {
                        // 标题长度小于最低限，过滤广告
                        CDEBUG_LOG("FOUND: in appsid tu title truncate (FeedProxyModule): adv_title is [%s]",
                                    adv_title.c_str());
                        continue;
                    }
                }
            } else {
                CDEBUG_LOG("In appsid tu title truncate (FeedProxyModule) app_sid invalid or tu invalid");
            }
        }

        if (general_trans_info.has_pa_general_trans_info()) {
            const PaGeneralTransInfo &pa_general_trans_info =
                general_trans_info.pa_general_trans_info();
            if (pa_general_trans_info.has_is_rta()) {
                adv->is_rta = pa_general_trans_info.is_rta();
                CDEBUG_LOG("proxy_parse_is_rta_info adv[%lu] is_rta[%d]", adv->idea_id, adv->is_rta);
            }
            if (pa_general_trans_info.has_rta_user_score()) {
                adv->rta_user_score = pa_general_trans_info.rta_user_score();
                CDEBUG_LOG("proxy_parse_is_rta_info adv[%lu] rta_user_score[%u]", adv->idea_id, adv->rta_user_score);
            }
        }

        // 闪投透传信息,解析rta结果，用于update_device
        if (FLAGS_enable_pa_pre_process && g_switches_on(enable_pa_pre_process)) {
            ExRtContext *ex_rt = &pa_pre_ctx->ex_rt;
            if (FLAGS_move_pa_bdrp_to_upin_phase && g_switches_on(move_pa_bdrp_to_upin_phase)) {
                ex_rt = &pa_bdrp_ctx->ex_rt;
            }
            do {
                const PaGeneralTransInfo &pa_general_trans_info = general_trans_info.pa_general_trans_info();
                if (pa_general_trans_info.has_is_rta() && pa_general_trans_info.is_rta() == true) {
                    // 填充的时候+1了
                    int32_t cust_id = pa_general_trans_info.cust_id() - 1;
                    if (cust_id < 0) {
                        CDEBUG_LOG("adv[%lu] cust_id[%lu] is illegal", adv->idea_id, pa_general_trans_info.cust_id());
                        break;
                    }
                    ExRtSession *cust_sess = ex_rt->get_vir_session(cust_id);
                    if (cust_sess == nullptr) {
                        CDEBUG_LOG("adv[%lu] cust_id[%lu] is illegal, ex_rt_session is nullptr",
                                    adv->idea_id, pa_general_trans_info.cust_id());
                        break;
                    }
                    cust_sess->set_need_ad_rta_update(true);
                }
            } while (0);
        }

        parse_pa_program_idea(general_trans_info, adv);

        CDEBUG_LOG("pastore refactor adv winfoid[%llu] is_pa_refactor[%d] is_store_refactor[%d] ",
                    adv->winfo_id, adv_item->is_pa_refactor, adv_item->is_store_refactor);
        if (FLAGS_enable_pastore_refactor && g_switches_on(enable_pastore_refactor)) {
            if (g_besproxy_switches_on(enable_pabs_merge) && adv_item->is_pa_refactor) {
                if (!pa_pre_ctx->is_valid_pa_flow()) {
                    CDEBUG_LOG("filter pa refactor adv[%llu] under invalid flow", adv->winfo_id);
                    continue;
                }
                adv->is_pa_refactor = true;
            } else {
                adv->is_pa_refactor = false;
            }

            if (g_besproxy_switches_on(enable_pabs_merge) && adv_item->is_store_refactor) {
                if (!pa_pre_ctx->is_valid_store_flow()) {
                    CDEBUG_LOG("filter store refactor adv[%llu] under invalid flow", adv->winfo_id);
                    continue;
                }
                adv->is_store_refactor = true;
            } else {
                adv->is_store_refactor = false;
            }

            if (adv->is_pa_refactor) {
                adv->is_valid_pastore = true;
                adv->native_trans_from = adv_item->trans_form;
                if (parse_pa_info(q_ctx, adv_item, adv) != 0) {
                    CWARNING_LOG("parse pa info failed");
                    continue;
                }
            } else if (adv->is_store_refactor) {
                adv->is_valid_pastore = true;
                adv->native_trans_from = adv_item->trans_form;
                if (parse_store_info(adv_item, adv) != 0) {
                    CWARNING_LOG("parse store info failed");
                    continue;
                }
            } else {
                adv->is_valid_pastore = false;
            }
            CDEBUG_LOG("pastore is_pa_refactor[%d] is_valid_pastore[%d] product_list_size[%d]",
                        adv->is_pa_refactor, adv->is_valid_pastore, adv->product_list.size());
        }

        if (g_switches_on(pa_add_adrest_idea_title)) {
            if (adv->is_store_refactor || adv->is_pa_refactor) {
                adv->pa_ori_idea_title = adv->ori_title;
                CDEBUG_LOG("set pa ori idea title[%s] from pastore idea ori title", adv->ori_title.c_str());
            }
        }

        // 自提图标记
        adv->all_img_ziti = general_trans_info.pa_general_trans_info().all_img_ziti();
        CDEBUG_LOG("idea:%lu, all_img_ziti:%u", adv->idea_id, adv->all_img_ziti);

        if (g_switches_on(adv_add_huitu)) {
            adv->huitu_id = adv_item->huitu_id;
            CDEBUG_LOG("adv huitu_id is [%d].", adv->huitu_id);
        }

        if (g_switches_on(adv_add_pa_pdsq)) {
            adv->pa_pdsq_list.swap(adv_item->pa_pdsq_list);
            CDEBUG_LOG("adv pa_pdsq_list size is [%d].", adv->pa_pdsq_list.size());
        }

        // attached_styles 叠加mt
        adv->adrest_newstyle_list.swap(adv_item->adrest_newstyle_list);

        // fill intent keyword feature info
        if (adv->match_type == MATCH_TYPE_INTENT_KEYWORDS) {
            adv->pa_intent_keywords_info.package_name_sign = adv_item->pa_intent_keywords_info.package_name_sign();
            adv->pa_intent_keywords_info.query = adv_item->pa_intent_keywords_info.query();
            adv->pa_intent_keywords_info.type = adv_item->pa_intent_keywords_info.type();
            adv->pa_intent_keywords_info.rank = adv_item->pa_intent_keywords_info.rank();
            adv->pa_intent_keywords_info.weight = adv_item->pa_intent_keywords_info.weight();
        }

        // 解析proxy返回qury title sim
        if (g_besproxy_switches_on(send_query_tite_sim_to_as)) {
            adv->query_title_sim = adv_item->query_title_sim;
        }
        if (adv->query_title_sim > -2.0) {
            //-2.0 为默认值，大于-2.0 则为相似度计算成功
            ubmonitor::monitor_record_general_value(q_ctx, adv->query_title_sim, "query_title_sim_value", "query_title_sim");
            ubmonitor::monitor_record_general_value(q_ctx, 1.0, "get_query_title_sim_success_num", "query_title_sim");
        } else {
            ubmonitor::monitor_record_general_value(q_ctx, 0.0, "get_query_title_sim_success_num", "query_title_sim");
        }
        CDEBUG_LOG("adv[%lu] query_title_sim[%.3f]", adv->idea_id, adv->query_title_sim);

        if (g_besproxy_switches_on(use_ocpc_common_tag)) {
            adv->ocpc_common_tag = adv_item->ocpc_common_tag;
            CDEBUG_LOG("adv[%lu] use_ocpc_common_tag[%u]", adv->idea_id, adv->ocpc_common_tag);
        }

        if (g_switches_on(receive_boost_info_as_a_whole)) {
            adv->boost_info_bundle.Swap(&adv_item->boost_info);
        }

        if (g_switches_on(bes_proxy_add_rta_obid)) {
            if (g_besproxy_switches_on(proxy_add_rta_obid) && adv_item->is_rta) {
                adv->rta_bid_type = adv_item->rta_bid_type;
                CDEBUG_LOG("feedproxy adv[%lu] get rta_bid_type[%lu]", adv->user_id, adv->rta_bid_type);
                adv->ori_ocpc_bid = adv_item->ori_ocpc_bid;
                CDEBUG_LOG("feedproxy adv[%lu] get ori_ocpc_bid[%lu]", adv->user_id, adv->ori_ocpc_bid);
            }
            if (adv->rta_bid_type == RTA_BID) {
                td.pv_has_rta_bid_type = true;
            }
            if ((g_switches_on(enable_feed_rta_bid_type) || g_switches_on(support_rta_cpc_bid))) {
                if (g_besproxy_switches_on(proxy_add_rta_obid) && adv_item->is_rta && g_besproxy_switches_on(proxy_add_rta_cpc_bid)) {
                    adv->rta_origin_bid = adv_item->rta_ori_bid;
                    CDEBUG_LOG("feedproxy adv[%lu] get ori_bid[%lu]", adv->user_id, adv->rta_origin_bid);
                }
            }
            // 设置cpc rta出价的最大值
            if (g_switches_on(bes_rta_bid_adv_adjust) &&
                adv->rta_bid_type == RTA_BID && adv->bid_type == CPC_BID_TYPE) {
                if (BesRtaBidUseridDict::seek(adv->user_id, adv->bid_type) != NULL) {
                    td.pv_cpc_rta_bid = adv->bid > td.pv_cpc_rta_bid ? adv->bid : td.pv_cpc_rta_bid;
                    CDEBUG_LOG("set pv_cpc_rta_bid[%u] adv[%lu] bid_type[%u]",
                                td.pv_cpc_rta_bid, adv->user_id, adv->bid_type);
                }
            }
        }

        if (g_switches_on(enable_custom_exp_id) && g_besproxy_switches_on(enable_custom_exp_id)) {
            adv->rta_custom_exp_id = adv_item->rta_custom_exp_id;
            CDEBUG_LOG("proxy adv[%lu] get rta_custom_exp_id[%lu]", adv->user_id, adv->rta_custom_exp_id);
        }

        if (g_switches_on(url_wildcard_add_rta_cache_qid) && g_besproxy_switches_on(proxy_add_rta_cache_qid)) {
            adv->rta_cache_qid = adv_item->rta_cache_qid;
            CDEBUG_LOG("proxy adv[%lu] get rta_cache_qid[%llu]", adv->user_id, adv->rta_cache_qid);
        }

        if (g_switches_on(ecom_prod_price_bid_ratio) && g_besproxy_switches_on(enable_product_price_rank)) {
            adv->ecom_ads_price_bid_ratio = adv_item->ecom_ads_price_bid_ratio;
            CDEBUG_LOG("adv[%lu] got ecom_ads_price_bid_ratio[%f]", adv->idea_id, adv->ecom_ads_price_bid_ratio);
        }

        if (g_switches_on(parse_rta_status)) {
            if (g_besproxy_switches_on(rta_to_feedproxy) && adv_item->is_rta && g_besproxy_switches_on(rta_status_to_feedas)) {
                adv->rta_status = adv_item->rta_status;
                CDEBUG_LOG("adv[%lu] set rta_status[%u]", adv->idea_id, adv->rta_status);
            }
            if (adv->rta_status > 0) {
                bsl::string rta_interact_info = "";
                // 是否命中redis返回
                int redis_res = adv->rta_status & (1 << 0);
                // 广告主返回投放状态
                int user_res = 0;
                user_res |= ((adv->rta_status & (1 << 1)) != 0) ? FEED_RTA_ALL : 0;
                user_res |= ((adv->rta_status & (1 << 2)) != 0) ? FEED_RTA_REJECT : 0;
                user_res |= ((adv->rta_status & (1 << 3)) != 0) ? FEED_RTA_PART : 0;
                // 广告主投放是否命中这个创意
                int part_res = ((adv->rta_status & (1 << 4)) != 0) ? 1 : 0;
                rta_interact_info.appendf("%d|%d|%d", redis_res, user_res, part_res);
                adv->rta_interact_info = rta_interact_info.c_str();
                CDEBUG_LOG("adv[%lu] set rta_interact_info[%s]", adv->idea_id, adv->rta_interact_info.c_str());
            }
        }
        if (g_switches_on(bes_update_rta_bid_rise)) {
            if (g_besproxy_switches_on(rta_to_feedproxy) && adv_item->is_rta && g_besproxy_switches_on(enable_rta_bid_rise)) {
                adv->rta_bid_rise = adv_item->rta_bid_rise;
                CDEBUG_LOG("adv[%lu] get rta_bid_rise[%.3f]", adv->idea_id, adv->rta_bid_rise);
            }
        }

        // 设置app安装状态
        if (g_switches_on(set_bes_app_install) && td.aspreq_data.iad_ex_list.size() > 0) {
            const feed::feedas::new_dict::z::BesUseridAppbitDict::V *bes_userid_appbit_ptr;
            if ((bes_userid_appbit_ptr = BesUseridAppbitDict::seek(adv->user_id)) != NULL) {
                // 读app安装位数
                uint32_t app_bit = bes_userid_appbit_ptr->app_bit();
                uint32_t iad_ex_idx = app_bit >> REALTIME_APP_IAD_ID_POS_SHIFT;
                CDEBUG_LOG("feedproxy adv[%lu] get app_bit[%u] iad_ex_idx[%u]", adv->user_id, app_bit, iad_ex_idx);
                // 根据位数读嗅探列表获取安装状态
                if (iad_ex_idx < td.aspreq_data.iad_ex_list.size()) {
                    uint64_t iad_id = td.aspreq_data.iad_ex_list[iad_ex_idx];
                    uint32_t bit_idx = app_bit & REALTIME_APP_IAD_ID_POS_MASK;
                    uint64_t iad_id_match = iad_id & (((uint64_t)1) << bit_idx);
                    adv->bes_app_install = iad_id_match > 0 ? 1 : 0;
                    CDEBUG_LOG("feedproxy adv[%lu] bit_idx[%u] iad_id_match[%lu] app_install[%u]",
                                adv->user_id, bit_idx, iad_id_match, adv->bes_app_install);
                }
            }
        }

        if (g_switches_on(video_sign_in_als) && g_besproxy_switches_on(add_video_sign)) {
            adv->video_sign = adv_item->video_sign;
            CDEBUG_LOG("adv[%lu] use_video_sign[%u]", adv->idea_id, adv->video_sign);
        }

        adv->comp_info.swap(adv_item->comp_info);

        if (g_switches_on(get_budget_exp_framework_info_from_proxy) && g_besproxy_switches_on(record_all_budget_info)) {
            adv->budget_exp_framework_info.swap(adv_item->budget_exp_framework_info);
            CDEBUG_LOG("adv user_id[%llu] plan_id[%llu] unit_id[%lu]: %s",
                        adv->user_id, adv->plan_id, adv->unit_id,
                        adv->print_budget_exp_framework_info().c_str());
        }

        if (g_switches_on(as_use_autobid_field)) {
            if (g_besproxy_switches_on(set_autobid_field)) {
                adv->auto_bid_upper_bound = adv_item->auto_bid_upper_bound;
                adv->auto_bid_lower_bound = adv_item->auto_bid_lower_bound;
                adv->auto_bid_max_charge = adv_item->auto_bid_max_charge;
                adv->is_auto_bid = adv_item->is_auto_bid;
            }
            adv->orig_auto_bid_upper_bound = adv_item->auto_bid_upper_bound;
            adv->orig_auto_bid_lower_bound = adv_item->auto_bid_lower_bound;
            if (g_switches_on(use_deep_autobid_field)) {
                if (g_besproxy_switches_on(use_deep_autobid_field)) {
                    adv->auto_bid_deep_upper_bound = adv_item->auto_bid_deep_upper_bound;
                    adv->auto_bid_deep_lower_bound = adv_item->auto_bid_deep_lower_bound;
                }
                adv->orig_auto_bid_deep_upper_bound = adv_item->auto_bid_deep_upper_bound;
                adv->orig_auto_bid_deep_lower_bound = adv_item->auto_bid_deep_lower_bound;
                CDEBUG_LOG("adv[%lu] use autobid_field, deep_upper_bound[%u] deep_lower_bound[%u]",
                            adv->idea_id, adv->auto_bid_deep_upper_bound, adv->auto_bid_deep_lower_bound);
            }
            if (g_switches_on(besrta_add_autobid_field) && g_besproxy_switches_on(add_is_auto_bid_manual)) {
                adv->is_auto_bid_manual = adv_item->is_auto_bid_manual;
            }
            CDEBUG_LOG("adv[%lu] use autobid_field, upper_bound[%u] lower_bound[%u] max_charge[%u] is_auto_bid[%d]",
                        adv->idea_id, adv->auto_bid_upper_bound, adv->auto_bid_lower_bound,
                        adv->auto_bid_max_charge, adv->is_auto_bid);
        }

        if (g_switches_on(enable_crowd_bid_strategy)) {
            CDEBUG_LOG("adv[%u] set crowd bid info.", adv->idea_id);
            set_crowd_bid_info(adv, intent_ctx, lookalike_crowds_ids_len_limit);
        }

        if (g_switches_on(ocpc_reshow_prepos) && td._need_reshow) {
            CDEBUG_LOG("adv[%u] run set need reshow", adv->user_id);
            set_need_reshow(q_ctx, adv);
        }

        if (g_switches_on(enable_realtime_cuid_sequence) && is_realtime_cuid_sequence) {
            auto it = td.realtime_subject_eshow_sequence_map.find(adv->subject);
            if (it != td.realtime_subject_eshow_sequence_map.end()) {
                adv->realtime_subject_eshow_sequence = it->second;
            }
            it = td.realtime_subject_click_sequence_map.find(adv->subject);
            if (it != td.realtime_subject_click_sequence_map.end()) {
                adv->realtime_subject_click_sequence = it->second;
            }
            if (adv->entity_item_list.size() > 0) {
                it = td.realtime_entity_eshow_sequence_map.find(adv->entity_item_list[0].entity_tag);
                if (it != td.realtime_entity_eshow_sequence_map.end()) {
                    adv->realtime_entity_eshow_sequence = it->second;
                }
                it = td.realtime_entity_click_sequence_map.find(adv->entity_item_list[0].entity_tag);
                if (it != td.realtime_entity_click_sequence_map.end()) {
                    adv->realtime_entity_click_sequence = it->second;
                }
            }
            it = td.realtime_brand_eshow_sequence_map.find(adv->brand);
            if (it != td.realtime_brand_eshow_sequence_map.end()) {
                adv->realtime_brand_eshow_sequence = it->second;
            }
            it = td.realtime_brand_click_sequence_map.find(adv->brand);
            if (it != td.realtime_brand_click_sequence_map.end()) {
                adv->realtime_brand_click_sequence = it->second;
            }
            CDEBUG_LOG("feedproxy sequential event realtime_subject_eshow_sequence[%u] realtime_subject_click_sequence[%u] realtime_entity_eshow_sequence[%u] realtime_entity_click_sequence[%u] realtime_brand_eshow_sequence[%u] realtime_brand_click_sequence[%u] for adv[%lu]",
                        adv->realtime_subject_eshow_sequence, adv->realtime_subject_click_sequence, adv->realtime_entity_eshow_sequence, adv->realtime_entity_click_sequence, adv->realtime_brand_eshow_sequence, adv->realtime_brand_click_sequence, adv->idea_id);
        }

        if (g_switches_on(enable_collaborate_recall_repeat_type) && g_besproxy_switches_on(enable_collaborate_repeat_log)) {
            adv->collaborate_recall_repeat_type = adv_item->collaborate_recall_repeat_type;
            CDEBUG_LOG("adv[%lu] user_id[%lu] hit collaborate_recall_repeat_type[%lu]",
                        adv->idea_id, adv->user_id, adv->collaborate_recall_repeat_type);
        }

        if (FLAGS_enable_geed && g_switches_on(enable_geed) && adv_item->ad_type == GD_PRODUCT_AD_TYPE) {
            snprintf(adv->mt_newstyle, sizeof(adv->mt_newstyle), "%s", adv->mt_json);
            // bs adv已注释该字段，赋值无意义
            // adv->gd_tpl_id = adv_item->gd_tpl_id;
            // adv->gd_ext_info = adv_item->gd_ext_info;
            // adv->gd_expend = adv_item->gd_expend;
            // adv->src_id = adv_item->gd_src_id;
            // adv->gd_speed = adv_item->gd_speed;

            CDEBUG_LOG("geed adv[%lu] has src_id[%d]", adv->idea_id, adv->src_id);
            td.original_gd_advlist.insert_adv(adv);
            td.gd_res_adv_num++;
        } else {
            td.original_advlist.insert_adv(adv);
        }
        RECORD_ADV_MONITOR(q_ctx, adv, ORI_NUM, 1);
        if (g_switches_on(trace_mri_with_tag_id)) {
            td.mri_adv_monitor.add_item(q_ctx, &MRI_ENTRY_NUM, tag_id_type::ADV_FILTER, adv);
        }
        if (g_switches_on(enable_bid_mri)) {
            td.mri_adv_monitor.add_item(q_ctx, &MRI_BID_ENTRY_NUM, tag_id_type::ADV_FILTER, adv, true);
        }
        td.proxy_res_adv_num++;

        if (g_switches_on(game_midpage_select_idea_srcid)) {
            if (general_trans_info.src_id_size() > 0) {
                adv->idea_src_id = general_trans_info.src_id(0);
                CDEBUG_LOG("game midpage select idea[%lu] has src_id[%d]", adv->idea_id, adv->idea_src_id);
            }
        }

        // if (g_switches_on(global_bid_adjustment) && item_info.has_global_bid_adjustment()) {
        //     adv->global_bid_adjustment.CopyFrom(item_info.global_bid_adjustment());
        //     execute_global_bid_adjustment(q_ctx, adv);
        // }
        // if (g_switches_on(proxy_assistq_model) && td.is_need_proxy_assistq && item_info.has_assistq_info()) {
        //     adv->proxy_assistq_info = item_info.assistq_info();
        //     CDEBUG_LOG("adv[%lu] assistq info [%s]", adv->idea_id, adv->proxy_assistq_info.c_str());
        // }

        // if (g_switches_on(index_assistq_model)) {
        //     adv->index_assistq_info = item_info.index_assistq_info();
        //     CDEBUG_LOG("adv[%lu] index assistq [%s]", adv->idea_id, adv->index_assistq_info.c_str());
        // }

        if (g_switches_on(receive_adv_inheritance_fields) || g_switches_on(enable_one_click_inherit) || g_switches_on(enable_one_click_inherit_only_q)) {
            if (g_besproxy_switches_on(enable_bes_one_click_inherit)) {
                adv->is_being_inherited = adv_item->is_being_inherited;
                adv->unit_ids_inherited_from.swap(adv_item->unit_ids_inherited_from);
                adv->inheritor_state = adv_item->inheritor_state;
                CDEBUG_LOG("one_click_inherit idea_id[%lu] is being inherited [%d] inheritor state [%d]", adv->idea_id,
                            adv->is_being_inherited, adv->inheritor_state);
            }
        }

        if (g_switches_on(enable_rta_idea_bid) && adv_item->recv_bid) {
            idea_bid_t idea_bid_value;
            if (g_besproxy_switches_on(enable_rta_idea_bid) && adv_item->is_rta) {
                idea_bid_value.ignore = adv_item->ignore_bid;
                idea_bid_value.idea_bid = adv_item->idea_bid;
            }
            rta_bid_map[adv_item->idea_id] = idea_bid_value;
        }

        // 针对暗投爆量的情况，进行暗投频控
        // feedproxy -> filter
        if (g_switches_on(antou_freq_control) && is_src_in_config(PD()->global_params_conf->antou_freq_control_srcids(), src_id)) {

            uint32_t cmatch = td.aspreq_data.cmatch[0];
            {
                std::tuple<uint32_t, uint32_t, uint32_t, uint32_t, uint32_t> keys[] = {
                    {cmatch, adv->ad_lib_src, td.cvt_crowd, adv->user_id, 0},
                    {cmatch, adv->ad_lib_src, td.cvt_crowd, 0, adv->trans_type},
                    {cmatch, adv->ad_lib_src, 0, adv->user_id, 0},
                    {cmatch, adv->ad_lib_src, 0, 0, adv->trans_type},
                    {cmatch, adv->ad_lib_src, 0, 0, 0}};
                if (AntouFreqControlWithRedisNew::seek_any(keys, [&adv](const auto *item) {
                    adv->antou_freq_ttl = item->ttl();
                    adv->antou_freq_thr = item->value();
                    return true; })) {

                    if (adv->antou_freq_ttl > 0) {
                        bsl::string temp;
                        temp.appendf("%u_%u", cmatch, adv->user_id);
                        antou_freq_control_keys.emplace(std::make_pair(temp, adv), adv->antou_freq_ttl);
                        CDEBUG_LOG("adv[%u] antou freq control for cmatch[%u] f_type[%u] crowd_tag[%u]",
                                    adv->user_id, cmatch, adv->ad_lib_src, td.cvt_crowd());
                    }
                }
            }
        }
    }
    return 0;
}

char BES_USERID_APPBIT_DICT[] = "bes_userid_appbit_dict";
char FEEDPROXY_IDEAID_TITLE_MAP[] = "feedproxy_ideaid_title_map";
char ANTOU_FREQ_CONTROL_WITH_REDIS_NEW[] = "antou_freq_control_with_redis_new";
int FeedProxyProcessModule::parse_feedproxy_response(QueryContext* q_ctx,
        feed::feedproxy::FeedProxyResponse* feedproxy_response) {
    if (q_ctx == NULL || feedproxy_response == NULL) {
        CFATAL_LOG("q_ctx or feedproxy_response is NULL");
        return -1;
    }

    if (g_switches_on(ocpc_reshow_prepos)) {
        CDEBUG_LOG("run fill reshow info");
        fill_reshow_info(q_ctx);
    }

    ThreadData& td = TD(q_ctx);
    KaiwuProcessQueryCtx* kaiwu_ctx =
        dynamic_cast<KaiwuProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
    if (kaiwu_ctx == NULL) {
        CFATAL_LOG("kaiwu_ctx is null");
        return REMIX_ERROR;
    }
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (intent_ctx == NULL) {
        CFATAL_LOG("intent ctx is null");
        return REMIX_ERROR;
    }

    ReqProcessQueryCtx* req_process_q_ctx =
        dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
    CHECK_STAT((req_process_q_ctx != NULL), -1, "req_process_q_ctx is null");
    
    PaPreProcessQueryCtx* pa_pre_ctx = 
        dynamic_cast<PaPreProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, PaPreProcessModule));
    if (pa_pre_ctx == nullptr) {
        CFATAL_LOG("pa_pre_ctx is null");
        return REMIX_ERROR;
    }
    PaBdrpProcessQueryCtx* pa_bdrp_ctx = 
        dynamic_cast<PaBdrpProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, PaBdrpProcessModule));
    if (pa_bdrp_ctx == nullptr) {
        CFATAL_LOG("pa_bdrp_ctx is null");
        return REMIX_ERROR;
    }
    
    uint32_t src_id = td.aspreq_data.src_id[0];
    bool is_transfer_pics_sign = false;
    if (g_switches_on(fdmc_id_pics_sign_change)) {
        const SrcConf* src_conf = PD()->get_freq_control_src_conf(src_id);
        if (src_conf != NULL) {
            is_transfer_pics_sign = src_conf->is_transfer_pics_sign() == 1 ? true : false;
            CDEBUG_LOG("src_id[%d] is_transfer_pics_sign is [%d]", src_id,
                is_transfer_pics_sign == true ? 1 : 0);
        }else {
            CDEBUG_LOG("src_id[%d] seek is_transfer_pics_sign fail", src_id);
        }
    }

    uint32_t item_size = feedproxy_response->advs_size();

    /*budget-server迁移至feedproxy，判断是否命中实验, 以接收所需feedproxy下发字段*/
    std::string move_srclist = PD()->global_params_conf->move_budget_serv_srclist();
    std::string move_srclist_exp = PD()->global_params_conf->move_budget_serv_srclist_exp();
    std::string move_srclist_reverse = 
        PD()->global_params_conf->move_budget_serv_srclist_reverse();

    // 解析set
    std::set<uint32_t> auto_media_mining_type_set;
    if (g_switches_on(auto_media_update_feedas_v5) 
            && PD()->global_params_conf->has_auto_media_mining_type_list()) {
        const std::string& auto_media_mining_type_list = PD()->global_params_conf->auto_media_mining_type_list();
        auto_media_mining_type_set.clear();
        parse_string_into_uint_set(auto_media_mining_type_list, auto_media_mining_type_set);
        CDEBUG_LOG("global_params->auto_media_mining_type_list size[%u]", auto_media_mining_type_set.size());
    }

    uint32_t adv_num_bs_mtq = 0;
    bool is_realtime_cuid_sequence = false;
    if (g_switches_on(enable_realtime_cuid_sequence)) {
        const std::string& realtime_cuid_sequence_srcids = PD()->global_params_conf->realtime_cuid_sequence_srcids();
        is_realtime_cuid_sequence = is_src_in_config(realtime_cuid_sequence_srcids, src_id);
    }

    uint32_t lookalike_crowds_ids_len_limit = PD()->global_params_conf->lookalike_crowds_ids_len_limit();

    if (g_switches_on(enable_rta_idea_bid)) {
        RtaserverProcessQueryCtx* rtaserver_ctx = dynamic_cast<RtaserverProcessQueryCtx*>
            (GET_MODULE_CONTEXT(q_ctx, RtaserverProcessModule));
        if (rtaserver_ctx != NULL && rtaserver_ctx->get_rtaserver_req() != NULL) {
            auto* rtaserver_req = rtaserver_ctx->get_rtaserver_req();
            if (td.rtaserver_bid_client.get_request() != nullptr) {
                auto* bid_request = td.rtaserver_bid_client.get_request();
                bid_request->CopyFrom(*rtaserver_req);
                bid_request->clear_interact_info();
                for (int i = 0; i < feedproxy_response->interact_info_size(); i++) {
                    auto* info = bid_request->add_interact_info();
                    if (info == NULL) {
                        CFATAL_LOG("add_interact_info fail from feedproxy_response");
                        continue;
                    }
                    info->CopyFrom(feedproxy_response->interact_info(i));
                }
            }
        }
    }

    auto& rta_bid_map = td.rtaserver_bid_client.get_rta_bid_map();
    std::map<std::pair<bsl::string, advt_data_t*>, uint32_t> antou_freq_control_keys;

    std::array<const char*, 4> device_ids{
        td.aspreq_data.device_id, 
        td.aspreq_data.imei, 
        td.aspreq_data.oaid, 
        td.aspreq_data.idfa
    };

    const LogControlConf* log_conf = PD()->get_whole_log_conf(td.aspreq_data.cmatch[0]);
    bool need_log_persent_bid = false;
    bool need_log_persent_price = false;
    bool need_log_persent_adcpm_ratio = false;
    bool need_bid_float = false;

    if (FLAGS_enable_whole_log && g_switches_on(whole_log_v1) && log_conf != nullptr) {
        std::srand(unsigned(std::time(0)));
        uint32_t rand_persent = std::rand() % 100;

#define IF_NEED_LOG(name) \
    do { \
        if (rand_persent < log_conf->name()) { \
            need_##name = true; \
            CDEBUG_LOG("enable " #name " log"); \
        } \
    } while(0)

        IF_NEED_LOG(log_persent_bid);
        if (g_switches_on(whole_log_v2)) {
            IF_NEED_LOG(log_persent_price);
            IF_NEED_LOG(log_persent_adcpm_ratio);
        }

#undef IF_NEED_LOG

        if (FLAGS_bda_test) {
            need_log_persent_bid = g_switches_on(whole_log_v2);
            need_log_persent_price = g_switches_on(whole_log_v2);
            need_log_persent_adcpm_ratio = g_switches_on(whole_log_v2);
        }

        if (log_conf->enable_buy_sell() > 0 && td.cvt_crowd > CROWD_TAG_THR) {
            need_log_persent_bid = true;
            CDEBUG_LOG("enable bid log for buy sell[%u]", td.cvt_crowd());
        }

        if (g_switches_on(whole_log_v3_bid_floatize) && log_conf->enable_bid_float() > 0) {
            need_bid_float = true;
            CDEBUG_LOG("enable bid float");
        }
    }

    if (g_switches_on(as_proxy_interactive_optimize)) {
        as_proxy_interactive_directly(q_ctx, kaiwu_ctx, intent_ctx, pa_pre_ctx, pa_bdrp_ctx, is_transfer_pics_sign, auto_media_mining_type_set,
                                      adv_num_bs_mtq, is_realtime_cuid_sequence, lookalike_crowds_ids_len_limit, rta_bid_map, antou_freq_control_keys,
                                      device_ids);
        td.original_advlist.print_advlist("Optimize");
        goto END_PARSE_ADVS;
    }

    for (uint32_t item_idx = 0; item_idx < item_size; item_idx++) {
        const feed::feedproxy::AdvInfoItem& item_info = feedproxy_response->advs(item_idx);
        advt_data_t* adv = td.adv_pool.allocate();
        if (adv == NULL) {
            CFATAL_LOG("adv pool allocate return null");
            return -1;
        }

        adv->search_id = td.aspreq_data.search_id;

        if (FLAGS_enable_whole_log && g_switches_on(whole_log_v1)) {
            adv->bid.enable(need_log_persent_bid);
            adv->bid.set_switch_value_type(need_bid_float);
            adv->price.enable(need_log_persent_price);
            adv->ad_cpm_ratio.enable(need_log_persent_adcpm_ratio);
        }
        
        if (item_info.ad_type() == TIANYI_PRODUCT_AD_TYPE) {
            // 前卡广告开关关闭时，跳过前卡广告，不往original_adv_list中添加
            CDEBUG_LOG("tianyi switch is off ,skip tianyi adv[%s]!", item_info.tianyi_id().c_str());
            continue;
        }

        if (g_switches_on(enable_add_q_cache_monitor)) {
            if (td.filter_cache_unit_monitor_set.find(item_info.unit_id()) != td.filter_cache_unit_monitor_set.end()) {
                CDEBUG_LOG("feedproxy response, filter_cache_unit_monitor_set find unit_id[%lu]", item_info.unit_id());
                td.proxy_resp_cache_unit_num++;
            }
            if (td.filter_cache_idea_monitor_set.find(item_info.com_idea_id()) != td.filter_cache_idea_monitor_set.end()) {
                CDEBUG_LOG("feedproxy response, filter_cache_idea_monitor_set find idea_id[%lu]", item_info.com_idea_id());
                td.proxy_resp_cache_idea_num++;
            }
        }

        time_t t;
        struct tm _tm;
        struct tm * timeinfo = NULL;
        time(&t);
        timeinfo = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));

        if (g_switches_on(no_parse_pamixer_res_diff)) {
            if (item_info.product_id() / PRODUCT_ID_FEED_ALL * PRODUCT_ID_FEED_ALL
                    != PRODUCT_ID_PA_ALL) {
                CDEBUG_LOG("cur product_id is [%u]", item_info.product_id());
                if (timeinfo != NULL) {
                    uint32_t wday = timeinfo->tm_wday;
                    uint32_t idx = (wday + 6) % 7;
                    if (item_info.cyc_time_size() > idx) {
                        adv->cyc_today = item_info.cyc_time((wday + 6) % 7);
                    }
                    CDEBUG_LOG("cyc_today is %u", adv->cyc_today);
                }
            }
            CDEBUG_LOG("cur product_id[%u], cyc_today[%u]", item_info.product_id(), adv->cyc_today);
        } else {
            if (timeinfo != NULL) {
                uint32_t wday = timeinfo->tm_wday;
                uint32_t idx = (wday + 6) % 7;
                if (item_info.cyc_time_size() > idx) {
                    adv->cyc_today = item_info.cyc_time((wday + 6) % 7);
                }
                CDEBUG_LOG("cyc_today is %u", adv->cyc_today);
            }
        }

        /*匀速投放，解析分时投放信息*/
        if (item_info.cyc_time_size() == WEEK_DAY_NUM) {
            for (int i = 0; i < WEEK_DAY_NUM; i++) {
                /*i == 0 代表周一, i == 6 代表周日*/
                adv->cyc_time[i] = item_info.cyc_time(i);
                CDEBUG_LOG("cyc_time[%d] is %u", i, adv->cyc_time[i]);
            }

        } else {
            CWARNING_LOG("winfo_id[%lu], cyc_time_size is:%u should be %u",
                    item_info.winfo_id(), item_info.cyc_time_size(), WEEK_DAY_NUM);
        }

        /*budget-server迁移至feedproxy，所需feedproxy下发字段*/
        if (item_info.has_user_feed_budget()) {
            adv->user_feed_budget = item_info.user_feed_budget();
        }
        if (item_info.has_plan_feed_budget()) {
            adv->plan_feed_budget = item_info.plan_feed_budget();
        }
        if (item_info.has_user_total_consume()) {
            adv->user_total_consume = (uint32_t)(item_info.user_total_consume());
        }
        if (item_info.has_plan_total_consume()) {
            adv->plan_total_consume = (uint32_t)(item_info.plan_total_consume());
        }
        if (item_info.has_history_consume()) {
            adv->history_consume = item_info.history_consume();
        }
        if (item_info.has_history_t()) {
            adv->history_t = item_info.history_t();
        }
        if (item_info.has_const_prob_relax_coef()) {
            adv->const_prob_relax_coef = item_info.const_prob_relax_coef();
        }
        if (item_info.has_pass_consume_ratio()) {
            adv->pass_consume_ratio = item_info.pass_consume_ratio();
        }
        if (item_info.has_all_day_consume_ratio()) {
            adv->all_day_consume_ratio = item_info.all_day_consume_ratio();
        }
        if (item_info.has_coefficient_a()) {
            adv->coefficient_a = item_info.coefficient_a();
        }
        
        if (item_info.adv_consume_t_list_size() > 0) {
            for (int i = 0; i < item_info.adv_consume_t_list_size(); i++) {
                if (!g_switches_on(update_multi_id_consume_map_close_insert)) {
                    adv_consume_t adv_consume;
                    if (item_info.adv_consume_t_list(i).has_budget_id()) {
                        adv_consume.budget_id = item_info.adv_consume_t_list(i).budget_id();
                    }
                    if (item_info.adv_consume_t_list(i).has_user_consume()) {
                        adv_consume.user_consume = item_info.adv_consume_t_list(i).user_consume();
                    }
                    if (item_info.adv_consume_t_list(i).has_plan_consume()) {
                        adv_consume.plan_consume = item_info.adv_consume_t_list(i).plan_consume();
                    }
                    if (item_info.adv_consume_t_list(i).has_ratio()) {
                        adv_consume.ratio = item_info.adv_consume_t_list(i).ratio();
                    }
                    if (item_info.adv_consume_t_list(i).has_charge_ratio()) {
                        adv_consume.charge_ratio = item_info.adv_consume_t_list(i).charge_ratio();
                    }
                    if (item_info.adv_consume_t_list(i).has_ocpc_plus_charge_ratio()) {
                        adv_consume.ocpc_plus_charge_ratio =
                            item_info.adv_consume_t_list(i).ocpc_plus_charge_ratio();
                    }
                    if (item_info.adv_consume_t_list(i).has_charge_abs()) {
                        adv_consume.charge_abs = item_info.adv_consume_t_list(i).charge_abs();
                    }
                    if (g_switches_on(update_multi_id_consume_map_to_list)) {
                        CDEBUG_LOG("update_multi_id_consume_map_to_list:emplace_back budget_id:%u, plan_consume:%u",
                            adv_consume.budget_id, adv_consume.plan_consume);
                        adv->multi_id_consume_list.emplace_back(adv_consume);
                    } else {
                        adv->multi_id_consume_map[adv_consume.budget_id] = adv_consume;
                    }
                }
            }
            if (!g_switches_on(update_multi_id_consume_map_close_log)) {
                if (g_switches_on(update_multi_id_consume_map_to_list)) {
                    adv->bc_result_info = adv->print_multi_id_consume_list().c_str();
                    adv->notice_bc_result_info = adv->notice_print_multi_id_consume_list().c_str();
                    CDEBUG_LOG("update_multi_id_consume_map_to_list:bc:%s, n_bc:%s",
                            adv->bc_result_info.c_str(), adv->notice_bc_result_info.c_str());
                } else {
                    adv->bc_result_info = adv->print_multi_id_consume_map().c_str();
                    adv->notice_bc_result_info = adv->notice_print_multi_id_consume_map().c_str();
                }
            }
        }
        CDEBUG_LOG("accept budget-server fields:user_feed_budget:%lu, plan_feed_budget:%lu,"
                " user_total_consume:%u, plan_total_consume:%u, history_consume:%lu,"
                " history_t:%u, const_prob_relax_coef:%.2f, pass_consume_ratio:%.2f,"
                " all_day_consume_ratio:%.2f, coefficient_a:%.2f, bc:%s, n_bc:%s",
                adv->user_feed_budget, adv->plan_feed_budget, adv->user_total_consume,
                adv->plan_total_consume, adv->history_consume, adv->history_t,
                adv->const_prob_relax_coef, adv->pass_consume_ratio,
                adv->all_day_consume_ratio, adv->coefficient_a,
                adv->bc_result_info.c_str(), adv->notice_bc_result_info.c_str());

        /*广告主在业务端选定的投放类型*/
        if (item_info.has_budget_control_type()) {
            uint32_t delivery_type = item_info.budget_control_type();
            if (delivery_type == STANDARD_DELIVERY ||
                delivery_type == CONSTANT_SPEED_DELIVERY ||
                delivery_type == ACCELERATE_DELIVERY) {
                adv->delivery_status = (DeliveryStatus)delivery_type;
                CDEBUG_LOG("budget_control_type[%u] in winfoid[%lu]",
                        adv->delivery_status, item_info.winfo_id());
            } else {
                CWARNING_LOG("wrong budget_control_type[%u]", delivery_type);
            }

        } else {
            CWARNING_LOG("lost budget_control_type in winfoid[%lu]", item_info.winfo_id());
        }

        if(g_switches_on(enable_apk_name_pv_filter) && item_info.has_apk_name()) {
            adv->apk_name = item_info.apk_name();
            CDEBUG_LOG("proxy trans apk_name to as, apk_name[%s]", adv->apk_name.c_str());
        }

        if (g_switches_on(rta_to_feedproxy)) {
            if (item_info.has_is_rta()) {
                adv->is_rta = item_info.is_rta();
            }
            if (item_info.has_rta_user_score()) {
                adv->rta_user_score = item_info.rta_user_score();
            }
            CDEBUG_LOG("get is_rta[%u] rta_user_score[%u] from proxy", adv->is_rta, adv->rta_user_score);
        }
        if (g_switches_on(enable_rta_exp_id) && item_info.has_rta_expid()) {
             adv->rta_expid = item_info.rta_expid();
             CDEBUG_LOG("get rta_expid[%u] from proxy", adv->rta_expid);
        }
        if (g_switches_on(enable_multi_miningtypes_asplog) || g_switches_on(record_mining_type_list)) {
            for (int i = 0; i < item_info.mining_type_trigger_list_size(); i++) {
                adv->mining_type_trigger_list.emplace_back(item_info.mining_type_trigger_list(i));
                CDEBUG_LOG("feedproxy_res_mining_type[%u]", item_info.mining_type_trigger_list(i));
            }
        }

        // 详情页明示项目：业务端设置的投放版位信息
        adv->product_type = item_info.product_type();
        adv->user_id = item_info.user_id();
        adv->plan_id = item_info.plan_id();
        adv->unit_id = item_info.unit_id();
        adv->winfo_id = item_info.winfo_id();
        adv->idea_id = item_info.idea_id();
        adv->bstype = item_info.bstype();
        if (g_switches_on(enable_replace_old_adv_info_to_als)) {
            adv->old_idea_id = item_info.idea_id();
            CDEBUG_LOG("get old_idea_id[%lu] in feedproxy_process", adv->old_idea_id);
        }
        if (g_switches_on(prog_super_framework)) {
            if (item_info.has_com_idea_id()) {
                adv->com_idea_id = item_info.com_idea_id();
            }
            if (adv->com_idea_id == 0) {
                adv->com_idea_id = adv->idea_id;
            }
            CDEBUG_LOG("get com_idea_id from feedproxy [%lu]", adv->com_idea_id);
        }
        adv->word_id = item_info.word_id();
        adv->bid = item_info.bid();
        if (g_switches_on(enable_cache_pa_common)) {
            adv->pa_is_from_adv = item_info.pa_is_from_adv();
            CDEBUG_LOG("proxy adv[%lu] get pa is from adv [%d]", adv->idea_id, adv->pa_is_from_adv);
        }


        for (int i = 0; i < item_info.pic_csid_size(); i++) {
            CDEBUG_LOG("feedproxy_res_pic_csid [%s]", item_info.pic_csid(i).c_str());
            adv->pic_csid.push_back(item_info.pic_csid(i));
            uint64_t csid = csid_to_uint64(item_info.pic_csid(i));
            adv->pic_csid64.push_back(csid);
            CDEBUG_LOG("feedproxy_res_pic_csid64 [%lu]", csid);
        }

        if (g_switches_on(get_pic_size_from_feedbs_res)) {
            adv->ad_pic_width = item_info.width();
            adv->ad_pic_height = item_info.height();
            CDEBUG_LOG("feedbs_res_width is [%u], feedbs_res_height[%u]",
                    adv->ad_pic_width, adv->ad_pic_height);
        }

        {
            const new_dict::z::UserTrade::V* trade_dict = NULL;
            if (g_switches_on(use_user_trade_precise)) {
                if (trade_dict = UserTrade::seek(adv->user_id)) {
                    adv->trade_id = trade_dict->trade3(0);
                    CDEBUG_LOG("FOUND: in new dict user_id[%u] trade_id[%u]",
                            adv->user_id, adv->trade_id);
                } else {
                    adv->trade_id = 0;
                    CDEBUG_LOG("NOT FOUND: in new dict user_id[%u]", adv->user_id);
                }
            }
        }
        feedas::dict::UserTrade meg_trade_dict;
        if (xbuiltin::RESULT_FOUND ==
                MDict::seek<MEG_USER_TRADE_DICT,
                dict::UserTrade>(adv->user_id, &meg_trade_dict)) {
            adv->meg_trade1 = meg_trade_dict.trade1();
            adv->meg_trade2 = meg_trade_dict.trade2();
            CDEBUG_LOG("usrid [%u] meg trade1[%u] meg trade2[%u]",
                    adv->user_id, adv->meg_trade1, adv->meg_trade2);
        } else {
            adv->meg_trade1 = 0;
            adv->meg_trade2 = 0;
            CDEBUG_LOG("NOT FOUND: meg_trade for user_id[%u]", adv->user_id);
        } 
        if (g_switches_on(enable_anti_attribute_from_bs)) {
            if (g_switches_on(suspect_user_punish)) {
                if (item_info.is_cheat() == 1) {
                    adv->is_cheat = 1;
                    adv->cheat_reason = item_info.cheat_reason();
                    CDEBUG_LOG("new cheat is_cheat[%u] cheat_reason[%u]",
                                    adv->is_cheat, adv->cheat_reason);
                } else if (item_info.is_cheat() == 0 &&
                        item_info.cheat_reason() != 0) {
                    // is_cheat=0 && cheat_reson!=0代表疑似作弊，此时cheat_reason代表疑似作弊的层级
                    adv->is_suspect = 1;
                    adv->suspect_level = item_info.cheat_reason();
                    // 疑似作弊客户按照展现概率(根据疑似等级查词表得到)打上惩罚标识
                    const feed::feedas::new_dict::z::SuspectPunishRatioDict::V* res_ptr = NULL;
                    if (adv->is_suspect == 1 && (res_ptr = SuspectPunishRatioDict::seek(adv->suspect_level)) != NULL) {
                        float show_prob = res_ptr->show_prob();
                        timeval ts;
                        gettimeofday(&ts, NULL);
                        std::srand(ts.tv_usec);
                        float rand_prob = (double)rand() / RAND_MAX;
                        if (rand_prob > show_prob) {
                            adv->is_hit_suspect_punish = 1;
                        }

                        if (FLAGS_bda_test) {
                            adv->is_hit_suspect_punish = 0;
                        }

                        CDEBUG_LOG("userid[%u], suspect_level[%u], show_prob[%f], rand_prob[%f]",
                                adv->user_id, adv->suspect_level, show_prob, rand_prob);
                    }
                }
                CDEBUG_LOG("user_id[%u] is_suspect[%u] suspect_level[%u]",
                        adv->user_id, adv->is_suspect, adv->suspect_level);
            } else {
                adv->is_cheat = item_info.is_cheat();
                adv->cheat_reason = item_info.cheat_reason();
                CDEBUG_LOG("new cheat is_cheat[%u] cheat_reason[%u]",
                                adv->is_cheat, adv->cheat_reason);
            }
        } else {
            if (g_switches_on(cheat_user_punish)) {
                // anti_attribute = 1:101|2:202, 1表示是否作弊, 101表示作弊原因,|后面为预留字段
                std::vector<std::string> vector_a;
                std::vector<std::string> vector_b;
                boost::split(vector_a, item_info.anti_attribute(), boost::is_any_of("|"));
                if (!vector_a.empty()) {
                    boost::split(vector_b, vector_a[0], boost::is_any_of(":"));
                    if (vector_b.size() >=2) {
                        try {
                            adv->is_cheat = boost::lexical_cast<uint32_t>(vector_b[0].c_str());
                            adv->cheat_reason = boost::lexical_cast<uint32_t>(vector_b[1].c_str());
                        } catch (boost::bad_lexical_cast & e) {
                            CWARNING_LOG("lexical_cast fail, e[%s]", e.what());
                        }
                    }
                }
                CDEBUG_LOG("user_id[%u] is_cheat[%u] cheat_reason[%u] anti_attribute[%s]",
                        adv->user_id, adv->is_cheat, adv->cheat_reason,
                        item_info.anti_attribute().c_str());
            }
        }

        /*广告风险系数（进楼控制）*/
        if (g_switches_on(adv_risk_floor)) {
            if (item_info.has_floor_limit()) {
                adv->floor_limit = item_info.floor_limit();
                CDEBUG_LOG("adv[%lu] get floor_limit[%d] and item_info_floor_limit[%d]", 
                        adv->idea_id, adv->floor_limit, item_info.floor_limit());
            }
        }

        adv->ori_bid = adv->bid;
        CDEBUG_LOG("adv user[%u] ideaid[%lu] ori_bid[%u]", adv->user_id,
                adv->idea_id, adv->ori_bid);


        adv->ad_type = item_info.ad_type();
        adv->interest_id = item_info.interest_id();
        CDEBUG_LOG("adv user[%u] ideaid[%lu] interest_id[%lu]", adv->user_id,
                adv->idea_id, adv->interest_id);

        adv->source = item_info.source();
        adv->bs_weight = item_info.weight();
        adv->fourth_class_interest_id = item_info.fourth_class_interest_id();
        CDEBUG_LOG("adv user[%u] ideaid[%lu] fourth_class_interest_id[%lu] "
                "source[%u] weight[%u]",
                adv->user_id, adv->idea_id,
                adv->fourth_class_interest_id, adv->source, adv->bs_weight);

        if (g_switches_on(enable_showq_to_asp)) {
            adv->showq = item_info.showq();
            adv->is_selected_by_showq = item_info.is_selected_by_showq();
            CDEBUG_LOG("adv[%lu] showq[%lu]", adv->idea_id, adv->showq);
        }

        if (g_switches_on(enable_mtq_eplay_to_asp)) {
            adv->mtq_eplay_value = item_info.mtq_eplay_value();
            adv->mtq_eshow_value = item_info.mtq_eshow_value();
            CDEBUG_LOG("mtq eplay value[%lu] mtq eshow value[%lu]", adv->mtq_eplay_value,
                    adv->mtq_eshow_value);
        }

        if (g_switches_on(intent_trigger_info_print)) {
            const IntentInfo& intent_info = item_info.intent_info();
            adv->intent_info.query_sign = intent_info.query_sign();
            adv->intent_info.query = intent_info.query();
            adv->intent_info.branch = intent_info.branch();
            adv->intent_info.time_type = intent_info.time_type();
            adv->intent_info.rank = intent_info.rank();
            adv->intent_info.score = intent_info.score();
            adv->intent_info.intent_q = intent_info.intent_q();
            adv->intent_info.rsq = intent_info.rsq();
            adv->intent_info.pvr = intent_info.pvr();
            adv->intent_info.intent_level = intent_info.intent_level();
            adv->intent_info.query_trigger = intent_info.query_trigger();

            CDEBUG_LOG("bs return intent_info: query_sign[%lu] query[%s] branch[%u] time_type[%u] rank[%u] "
                    "score[%f] intent_q[%f] rsq[%f] pvr[%f] intent_level[%u] query_trigger[%s]",
                    adv->intent_info.query_sign, adv->intent_info.query.c_str(),
                    adv->intent_info.branch, adv->intent_info.time_type, adv->intent_info.rank,
                    adv->intent_info.score, adv->intent_info.intent_q, adv->intent_info.rsq,
                    adv->intent_info.pvr, adv->intent_info.intent_level, adv->intent_info.query_trigger.c_str());
        }

        if (g_switches_on(add_feed_ad_entity_info)) {
            if (item_info.has_feed_ad_entity_tag() &&
                    item_info.has_feed_ad_entity_sign()) {
                adv->feed_ad_entity_tag = item_info.feed_ad_entity_tag();
                adv->feed_ad_entity_sign = item_info.feed_ad_entity_sign();
                CDEBUG_LOG("add feed ad_entity_info, feed_ad_entity_tag[%s], " \
                                    "feed_ad_entity_sign[%lu]",
                                    adv->feed_ad_entity_tag.c_str(), adv->feed_ad_entity_sign);
            }
        }

        CDEBUG_LOG("content center entity list size[%u]", item_info.entity_list_size());
        for (uint32_t i = 0; i < item_info.entity_list_size(); ++i) {
            const feed::feedproxy::AdvInfoItem::EntityItem& entity_item = 
                item_info.entity_list(i);
            adv->entity_item_list.emplace_back(entity_item.entity_tag(), entity_item.entity_sign(), entity_item.score());
            CDEBUG_LOG("adv[%lu] add entity_tag[%s] entity_sign[%lu] entity_score[%f]",
                       adv->idea_id, adv->entity_item_list.back().entity_tag.c_str(),
                       adv->entity_item_list.back().entity_sign,
                       adv->entity_item_list.back().score);
        }

        if (g_switches_on(add_content_center_interest)) {
            interest_item content_center_interest_info;
            if (item_info.interest_list_size() > 0) {
                CDEBUG_LOG("content center interest list size[%u]", item_info.interest_list_size());
                for (uint32_t i = 0; i < item_info.interest_list_size(); i++) {
                    const feed::feedproxy::AdvInfoItem::InterestItem& interest_item = 
                        item_info.interest_list(i);
                    content_center_interest_info.interest_tag = interest_item.interest_tag();
                    content_center_interest_info.score = interest_item.score();
                    adv->interest_item_list.push_back(content_center_interest_info);
                    CDEBUG_LOG("adv[%lu] add interest_tag[%s] score[%f]",
                            adv->idea_id, adv->interest_item_list.back().interest_tag.c_str(),
                            adv->interest_item_list.back().score);
                }
            } else {
                CDEBUG_LOG("content center interest list is empty");
            }
        }
        
        if (g_switches_on(addi_limit) && item_info.has_target_type()) {
            adv->target_type = item_info.target_type();
        }

        if (FLAGS_multiquery_interface_update) {
            const IntentPackageInfo& intent_package_info = item_info.intent_package_info();
            adv->intent_package_info.package_name_sign = intent_package_info.package_name_sign();
            adv->intent_package_info.query= intent_package_info.query();
            adv->intent_package_info.type = intent_package_info.type();
            adv->intent_package_info.rank = intent_package_info.rank();
            adv->intent_package_info.weight = intent_package_info.weight();
        }

        const GeneralTransInfo general_trans_info = item_info.general_trans_info();
        adv->video_height = general_trans_info.video_height();
        adv->video_width = general_trans_info.video_width();
        adv->video_poster_height = general_trans_info.video_poster_height();
        adv->video_poster_width = general_trans_info.video_poster_width();
        adv->has_league = general_trans_info.has_league();
        CDEBUG_LOG("feedproxy has_league[%u]", adv->has_league);
        adv->app_pkg.appendf("%lu", get_creat_sign64(general_trans_info.app_info().c_str()));
        CDEBUG_LOG("feedproxy app_info[%s] sign[%s]",
                general_trans_info.app_info().c_str(), adv->app_pkg.c_str());
        if (g_switches_on(bes_ios_appid_dedup)) {
            adv->app_id = general_trans_info.app_info();
            CDEBUG_LOG("besas: adv->app_id[%s]", general_trans_info.app_info().c_str());
        }
        if (g_switches_on(bes_appid_to_action_type)) {
            adv->app_id_new = general_trans_info.app_id().empty() ? "-" : general_trans_info.app_id();
            CDEBUG_LOG("besas: adv->app_id_new[%s]", adv->app_id_new.c_str());
        }
        adv->age_interval = general_trans_info.age_interval();
        CDEBUG_LOG("adv ideaid[%lu] get age_interval[%s]", adv->idea_id, adv->age_interval.c_str());
        // 从bs得到是否为实时位置召回
        if (g_switches_on(area_wildcard_opt)) {
            adv->is_realtime_location = general_trans_info.is_realtime_loc_trigger();
            CDEBUG_LOG("adv ideaid[%lu] is_realtime_location [%u]" ,
                    adv->idea_id, adv->is_realtime_location);
        }
        if (g_switches_on(add_eshop_type) && general_trans_info.has_eshop_type()) {
            adv->eshop_type = general_trans_info.eshop_type(); 
            CDEBUG_LOG("feedproxy get eshop_type[%s]", adv->eshop_type.c_str());
        }

        if (g_switches_on(skip_media_package)) {
            adv->skip_media_package = general_trans_info.skip_media_package();
            CDEBUG_LOG("adv ideaid[%lu] skip_media_package[%u]",
                    adv->idea_id, adv->skip_media_package);
        }

        if (g_switches_on(eshop_tongtou_log_print) && general_trans_info.has_etrade()) {
            adv->etrade = general_trans_info.etrade();
            CDEBUG_LOG("adv unit[%lu] got etrade[%u] from bs.", adv->unit_id, adv->etrade);
        }

        if (g_switches_on(live_ads_use_passid) && general_trans_info.has_passid()) {
            adv->passid = general_trans_info.passid();
            CDEBUG_LOG("adv unit[%lu] got passid[%lu] from bs.", adv->unit_id, adv->passid);
        }
        
        if(g_switches_on(enable_use_bs_style_optimize_result) && g_switches_on(enable_style_optimzation_to_proxy) && general_trans_info.has_style_optimizaiton_result()){
            adv->style_optimizaiton_result_from_bs = general_trans_info.style_optimizaiton_result();
            adv->is_get_style_optimizaiton_result_from_bs = true;
            CDEBUG_LOG("adv ideaid [%lu], get style_optimizaiton_result_from_bs [%u]", adv->idea_id, adv->style_optimizaiton_result_from_bs);
            if(g_switches_on(enable_bes_ctrq_use_style_optimization_schemas) && adv->style_optimizaiton_result_from_bs < td.aspreq_data.style_optimizaiton_template_pic_vec.size()){
                adv->style_optimization_template_res = td.aspreq_data.style_optimizaiton_template_pic_vec[adv->style_optimizaiton_result_from_bs];
                if (adv->style_optimization_template_res != ""){
                    GenerateStyleDetailNew(q_ctx, adv, adv->style_optimization_res, adv->style_optimization_template_res);
                }
            }
        }

        if (g_switches_on(enable_fc_app_seek) && general_trans_info.has_ad_fc_app_info()) {
            adv->app_req_type = general_trans_info.ad_fc_app_info().app_req_type();
            adv->app_req_key = general_trans_info.ad_fc_app_info().app_req_key();
            CDEBUG_LOG("feedproxy get app_req_type[%lu] app_req_key[%s].", adv->app_req_type, adv->app_req_key.c_str());
        }

        if (g_switches_on(pa_add_ori_idea_title) && general_trans_info.has_pa_ori_idea_title()) {
            adv->pa_ori_idea_title = general_trans_info.pa_ori_idea_title();
            CDEBUG_LOG("feedproxy get pa_ori_idea_title[%s]", adv->pa_ori_idea_title.c_str());
        }

        if (g_switches_on(enable_add_cold_hot_adv_info)) {
            // 从bs中得到广告的冷热库信息
            if (general_trans_info.has_cold_hot_adv_type()) {
                adv->cold_hot_adv_type = general_trans_info.cold_hot_adv_type();
                CDEBUG_LOG("feedproxy get cold_hot_adv_type[%u]", adv->cold_hot_adv_type);
            }
        }

        if (g_switches_on(enable_storetag)) {
            if (general_trans_info.has_on_store_tag()) {
                adv->on_store_tag = general_trans_info.on_store_tag();
            }
        }
    
        if (g_switches_on(enable_add_bes_unifide_sortq)) {
            // 从bs中得到广告的统一排序排序因子
            if (general_trans_info.has_cold_hot_adv_sortq()) {
                adv->cold_hot_adv_sortq = general_trans_info.cold_hot_adv_sortq();
                CDEBUG_LOG("feedproxy get cold_hot_adv_sortq[%.2f]", adv->cold_hot_adv_sortq);
            }
        }
        

        if (general_trans_info.has_bjh_id()) {
            adv->bjh_id = general_trans_info.bjh_id();
            CDEBUG_LOG("feedproxy get bjh_id[%lu]", general_trans_info.bjh_id());
        }
        
        if (g_switches_on(enable_project_id)) {
            if (general_trans_info.has_project_id()) {
                adv->project_id = general_trans_info.project_id();
                CDEBUG_LOG("feedproxy get project_id[%lu]", general_trans_info.project_id());
            }
        }



        if (g_switches_on(unit_plan_name_wildcard)) {
            if (general_trans_info.has_unit_name()) {
                adv->unit_name = general_trans_info.unit_name();
                CDEBUG_LOG("feedproxy get unit_name[%s]", adv->unit_name.c_str());
            }
            if (general_trans_info.has_plan_name()) {
                adv->plan_name = general_trans_info.plan_name();
                CDEBUG_LOG("feedproxy get plan_name[%s]", adv->plan_name.c_str());
            }
        }
        
        if (g_switches_on(enable_project_id_k_log)) {
            if (general_trans_info.has_plan_open_flag()) {
                adv->plan_open_flag = general_trans_info.plan_open_flag();
                CDEBUG_LOG("feedproxy get plan_open_flag[%lu]", adv->plan_open_flag);
            }
        }

        if(g_switches_on(enable_replace_url_outerid)) {
            if (general_trans_info.has_product_outerid()) {
                adv->product_outerid = general_trans_info.product_outerid();
            }
            CDEBUG_LOG("feedproxy get product_outerid[%s]", adv->product_outerid.c_str());
        }

        // 从bs获取度小店商品信息，取第一个product_id
        if (g_switches_on(enable_duxiaodian_order_optimize) && general_trans_info.has_product_ids()) {
            const char* str_to_split = general_trans_info.product_ids().c_str();
            adv->dxd_ori_product_id = general_trans_info.product_ids();
            base::StringSplitter sp(str_to_split, ',');
            if (sp) {
                std::string first_product_id(sp.field(), sp.length());
                adv->dxd_product_id = first_product_id;
            }
            CDEBUG_LOG("adv[%lu] ori_product_ids[%s] get_product_id[%s]", 
                adv->idea_id, str_to_split, adv->dxd_product_id.c_str());
        }

        // 从bs获取到归因类型
        if (g_switches_on(enable_attribute_list)) {
            if (general_trans_info.has_attribute_list()) {
                adv->attribute_list = general_trans_info.attribute_list();
                CDEBUG_LOG("adv[%lu] get attribute_list[%u]", adv->idea_id, adv->attribute_list);
            }
        }
       
        // 使用漏斗平台统计函数耗时
        struct timeval parse_mtq_start;
        struct timeval parse_mtq_end;
        
        if (g_switches_on(print_mtq_in_asp)) {
            uint32_t mtq_comb_res_size = item_info.mtq_comb_res_size();
            if (mtq_comb_res_size > 0) {
                adv_num_bs_mtq++;
		        bs_mtq_value_t& bs_mtq_value = adv->bs_mtq_value;
		        for (uint32_t i = 0; i < mtq_comb_res_size; i++) {
		            const MtqCombRes& mtq_comb_res = item_info.mtq_comb_res(i);
			    	if (mtq_comb_res.has_mtq_comb_ctrq()) {
			    		bs_mtq_value.mtq_comb_ctrq = std::max(mtq_comb_res.mtq_comb_ctrq(), bs_mtq_value.mtq_comb_ctrq);
			    	}
                    if (mtq_comb_res.has_mtq_comb_cvrq()) {
                        bs_mtq_value.mtq_comb_cvrq = std::max(mtq_comb_res.mtq_comb_cvrq(), bs_mtq_value.mtq_comb_cvrq);
                    }
                    if (g_switches_on(no_need_request_mtq)
                            && mtq_comb_res.has_mtq_comb_key_sign()
                            && mtq_comb_res.has_mtq_comb_ctrq()
                            && mtq_comb_res.has_mtq_comb_cvrq()) {
                        adv->bs_mtq_map[mtq_comb_res.mtq_comb_key_sign()] = bs_mtq_value;
                        CDEBUG_LOG("set bs_mtq_map[%lu] ctrq[%lf] cvrq[%lf]",
                                mtq_comb_res.mtq_comb_key_sign(), 
                                mtq_comb_res.mtq_comb_ctrq(),
                                mtq_comb_res.mtq_comb_cvrq());
                    }
                }
		        // mtq值的监控
		        ubmonitor::monitor_record_general_value(q_ctx, bs_mtq_value.mtq_comb_ctrq * Q_FACTOR * 1.0,
		            "ctr_mtq_value_from_bs", "program_idea");
		        ubmonitor::monitor_record_general_value(q_ctx, bs_mtq_value.mtq_comb_cvrq * Q_FACTOR * 1.0,
		            "cvr_mtq_value_from_bs", "program_idea");
		        CDEBUG_LOG("set idea[%lu] bs_mtq_value ctrq[%.2lf] cvrq[%.2lf]",
		                adv->idea_id,
		                bs_mtq_value.mtq_comb_ctrq,
		                bs_mtq_value.mtq_comb_cvrq);
                // 监控:有mtq返回广告的mtq数
                ubmonitor::monitor_record_general_value(q_ctx, mtq_comb_res_size * 1.0,
                        "mtq_num_from_bs", "program_idea");
            }
        }
        
        // 从bs得到：是否为竖版视频明投横版媒体场景
        if (g_switches_on(add_heng_pic_video_mingtou)) {
            adv->vertical_video_horizon_media_mingshi = general_trans_info.vertical_video_horizon_media_mingshi();
            CDEBUG_LOG("adv ideaid[%lu] vertical_video_horizon_media_mingshi [%u]" ,
                    adv->idea_id, adv->vertical_video_horizon_media_mingshi);
        }
        
        // 从bs得到：是否为dpa商品库竖版视频明投横版广告
        if (g_switches_on(is_pa_prod_vv2h)) {
            CDEBUG_LOG("is pa prod vv2h adv, ad_type[%i], pa_mt_id[%lu], cmatch[%i]",
                    item_info.ad_type(), item_info.pa_mt_id(), td.aspreq_data.cmatch[0]);
            if (td.is_cmatch_enable_pa_prod_vv2h &&
                    (item_info.ad_type() == pa::dsp::interface::PRODUCT_CREATIVE ||
                            item_info.ad_type() == pa::dsp::interface::STORE_CREATIVE) && 
                    (item_info.pa_mt_id() == MT_VERTICAL_VIDEO || 
                            item_info.pa_mt_id() == MT_HORIZONTAL_VIDEO)) {
                adv->is_pa_prod_vv2h = true;
            }
        } else {
            adv->is_pa_prod_vv2h = general_trans_info.is_pa_prod_vv2h();
            CDEBUG_LOG("adv ideaid[%lu] is_pa_prod_vv2h [%u]", adv->idea_id, adv->is_pa_prod_vv2h);
        }
        
         /**
          * 激励视频增加视频的文件大小和时长大小，2018-12-26，add by hengleike
          * feedbs在general_trans_info中添加相关字段，feedproxy进行透传，由feedas进行接收
          */
        if (g_switches_on(set_reward_video_filesize_duration_into_asplog)) {   
            std::string style_srcids = PD()->global_params_conf->encourage_video_style_srcids();
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            if (is_src_in_config(style_srcids, src_id)) {
               // 添加这个判断逻辑，是为了尽量避免不要因为激励视频影响到其他流量，也为了性能考虑
               adv->video_file_size = general_trans_info.video_file_size();
               adv->video_duration  = general_trans_info.video_duration();
               CDEBUG_LOG("feedproxy reward video filesize:[%u] duration:[%u]", 
                                adv->video_file_size, adv->video_duration);
            }
        }// g_switches_on(set_reward_video_filesize_duration_into_asplog) end

        if (g_switches_on(get_duration_from_bs)) {
            if (general_trans_info.has_video_duration()) {
                adv->duration_from_bs = general_trans_info.video_duration();
                CDEBUG_LOG("feedproxy get duration [%u] from bs",
                                adv->duration_from_bs);
            }
        }
        if (g_switches_on(get_videoid_from_bs)) {
            if (general_trans_info.has_video_id()) {
                adv->videoid_from_bs = std::to_string(general_trans_info.video_id());
                CDEBUG_LOG("feedproxy get video_id [%s] from bs",
                                adv->videoid_from_bs.c_str());                
                adv->ori_videoid_from_bs = adv->videoid_from_bs; // videoid_from_bs 后续可能会被修改，这里拷贝一份原始数据使用
            }
        }
        if (g_switches_on(get_videourl_from_bs)) {
            if (general_trans_info.has_video_url()) {
                adv->videourl_from_bs = general_trans_info.video_url();
                CDEBUG_LOG("feedproxy get video_url [%s] from bs",
                                adv->videourl_from_bs.c_str());                
            }
        }
                
        /**
 	 * 激励视频增加ad的下载数，评论数，星级评分,2018-12-13由ResponseProceesModule中迁移到此
         * add by hengleike
         */
        // 第一部分：三个数据指标的根据配置文件进行随机生成 
        std::string style_srcids = PD()->global_params_conf->encourage_video_style_srcids();
        int src_id = TD(q_ctx).aspreq_data.src_id[0];
        if (is_src_in_config(style_srcids, src_id)) {

            CDEBUG_LOG("feedproxy encourage_video_style_info is_src_in_config");

            // 1.读取配置获得基数
            float score = PD()->global_params_conf->encourage_video_score_base();
            uint32_t downloads = PD()->global_params_conf->encourage_video_downloads_base();
            uint32_t comments = PD()->global_params_conf->encourage_video_comments_base();
            struct tm _tm;
            time_t t = time(NULL);
            struct tm *tm = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));
            tm->tm_hour = 0; 
            tm->tm_min = 0; 
            tm->tm_sec = 0;
            tm->tm_isdst = 0;
            uint64_t today_time = mktime(tm);
     
            if (g_switches_on(encourage_video_style_xinxin_nodiff)) {
                today_time = 1539187200;
            }    

            // 2,在基数的基础上进行计算
            score += (today_time % 2 + adv->idea_id % 3) * 0.1;     
            downloads += (today_time - FIXED_TIME) / 86400 * 100 + (adv->idea_id % 10) * 1000;
            comments += (today_time - FIXED_TIME) / 86400 * 50 + (adv->idea_id % 10) * 800; 
     
            // 第二部分：在这里进行赋值，之后的模块中的数值以此为主
            // 1,对于三个指标赋值adv
            adv->reward_video_comments  = comments;
            adv->reward_video_downloads = downloads;
            adv->reward_video_score = score;

            // 2,打印日志，并且注明是在feedproxy module中生成
            CDEBUG_LOG( "feedproxy process module encourage_video_style_info:"
                                    "score[%f], downloads[%d], comments[%d]",
                                    score, downloads, comments);

            CDEBUG_LOG( "feedproxy process module encourage_video_style_info:"
                                    "score[%f], downloads[%d], comments[%d]",
                                    score, downloads, comments);


            CDEBUG_LOG("feedproxy encourage_video_style_info end");

        }// if (is_src_in_config(style_srcids, src_id)) end

        if (g_switches_on(idea_open_flag)) {
            adv->idea_open_flag = general_trans_info.idea_open_flag();
            CDEBUG_LOG("adv open_flag [%lu]", adv->idea_open_flag);
        }

        if (g_switches_on(ideaid_created_time)) {
            std::string add_time = "";
            if (general_trans_info.has_add_time()) {
                add_time = general_trans_info.add_time();
            }
            struct tm tm;
            if (strptime(add_time.c_str(), "%Y-%m-%d %H:%M:%S", &tm) != NULL) {
                tm.tm_isdst = 0;
                adv->ideaid_created_time = mktime(&tm);
            } else {
                adv->ideaid_created_time = 0;
            }
            CDEBUG_LOG("adv ideaid add_time [%s], ideaid_created_time [%u]",
                    add_time.c_str(), adv->ideaid_created_time);
        }

        adv->bs_ocpc_rf_bid_ratio = general_trans_info.ocpc_rf_bid_ratio();
        adv->bs_ocpc_manual_bid_ratio = general_trans_info.ocpc_manual_bid_ratio();
        adv->bs_ocpc_level_bid_ratio = general_trans_info.ocpc_level_bid_ratio();
        CDEBUG_LOG("adv bs_ocpc_rf_bid_ratio[%.1f] bs_ocpc_manual_bid_ratio[%.1f] "
                "bs_ocpc_level_bid_ratio[%.1f]", adv->bs_ocpc_rf_bid_ratio, 
                adv->bs_ocpc_manual_bid_ratio, adv->bs_ocpc_level_bid_ratio);

        float ocpclab_stage_level_bid_ratio = general_trans_info.ocpclab_stage_level_bid_ratio();
        if (ocpclab_stage_level_bid_ratio < 1e-6) {
            ocpclab_stage_level_bid_ratio = 1.0;
        }
        adv->ocpclab_stage_level_bid_ratio = ocpclab_stage_level_bid_ratio;
        CDEBUG_LOG("adv ocpclab_stage_level_bid_ratio[%.2f]", adv->ocpclab_stage_level_bid_ratio);

        if (g_switches_on(bes_media_package)) {
            if (general_trans_info.has_media_package_match()) {
                const MediaPackage& media_package = general_trans_info.media_package_match();
                if (media_package.has_media_package_tag() && media_package.has_media_package_tag_version()) {
                    adv->media_package_tag = media_package.media_package_tag();
                    adv->media_package_tag_version = media_package.media_package_tag_version();
                    CDEBUG_LOG("bs return media_package_tag[%lu] media_package_tag_version[%u]",
                            adv->media_package_tag, adv->media_package_tag_version);
                }
            } else {
                CDEBUG_LOG("tagid and version is empty.");
            }
        }

        {
            const IntentPackageInfo& intent_keywords_info = item_info.intent_keywords_info();
            adv->intent_keywords_info.package_name_sign = intent_keywords_info.package_name_sign();
            adv->intent_keywords_info.query = intent_keywords_info.query();
            adv->intent_keywords_info.type = intent_keywords_info.type();
            adv->intent_keywords_info.rank = intent_keywords_info.rank();
            adv->intent_keywords_info.weight = intent_keywords_info.weight();

            if (g_switches_on(intent_level_dy)) {
                adv->intent_keywords_info.intent_level = intent_keywords_info.intent_level();
            }
        }
        if (g_switches_on(asplog_crowds_source)) {
            if (item_info.has_crowds_source()){
                adv->crowds_source = item_info.crowds_source();
            }
            else {
                adv->crowds_source = 0;
            }
            CDEBUG_LOG("adv crowds_source[%u]", adv->crowds_source);
        }

        if (g_switches_on(feedbs_qvalue)) {
            adv->bsq_value = item_info.q_value();
            adv->is_authentic_q = item_info.q_authentic();
            {
                adv->predict_q_value = item_info.predict_q_value();
                CDEBUG_LOG("adv[%lu] bsq_value[%u] is_authentic_q[%u] predict_q_value[%u]",
                        adv->idea_id, adv->bsq_value, adv->is_authentic_q, adv->predict_q_value);
            }
        }

        adv->ad_flag = (feed::feedas::AdFlag)item_info.ad_flag();
        CDEBUG_LOG("user[%u] ad_type[%u] ad_flag[%u], budget_pool[%d]",
                adv->user_id, adv->ad_type, adv->ad_flag, item_info.budget_pool());

        adv->match_type = item_info.match_type();
        adv->word_type = item_info.word_type();
        adv->word = item_info.word().c_str();

        if (g_switches_on(ocpc_plus_ann)) {
            if (adv->match_type == MATCH_TYPE_OCPC_ANN) {
                adv->ocpc_plus_strategy_type |= OCPC_PLUS_ANN;
                CDEBUG_LOG("ocpc_plus_ann ideaid[%lu] ocpc_plus_strategy_type[%u]", adv->idea_id, adv->ocpc_plus_strategy_type);
            }
        }

        if (item_info.has_ad_lib_src()) {
            adv->ad_lib_src = item_info.ad_lib_src();
            CDEBUG_LOG("adv user[%u] ideaid[%lu] get ad_lib_src[%u] from feedbs", adv->user_id, adv->idea_id, adv->ad_lib_src);
        }
        
        if (item_info.has_is_reward_video_mingtou()) {
            adv->is_reward_video_mingtou = item_info.is_reward_video_mingtou();
            CDEBUG_LOG("adv user[%u] ideaid[%lu] get is_reward_video_mingtou[%u] from feedbs", 
                    adv->user_id, adv->idea_id, adv->is_reward_video_mingtou);
        }

        {
            cs_intent_query_info_t cs_intent_query_info;
            if (bsl::HASH_EXIST ==
                    td._idx_process_query_list.get(item_info.word().c_str(), &cs_intent_query_info)) {
                if (g_switches_on(no_parse_pamixer_res_diff)) {
                    if (item_info.product_id() / PRODUCT_ID_FEED_ALL * PRODUCT_ID_FEED_ALL
                            != PRODUCT_ID_PA_ALL) {
                        adv->word_branch = cs_intent_query_info.branch;
                    }
                    CDEBUG_LOG("cur product_id[%u], word_branch[%d]", item_info.product_id(), adv->word_branch);
                } else {
                    adv->word_branch = cs_intent_query_info.branch;
                }
                CDEBUG_LOG("get word[%s] branch [%d]", item_info.word().c_str(), adv->word_branch);
            }
        }

        adv->matchtype_priority = item_info.matchtype_priority();


        if (!item_info.has_desc() || item_info.desc().empty() ||
                !item_info.has_title() || item_info.title().empty()) {
            CWARNING_LOG("adv[%lu] has no desc or title", adv->idea_id);
            continue;
        }


        if (g_switches_on(enable_snprintf_perf_opt)) {
            uint32_t src_len = item_info.target_url().length() + 1;
            if (src_len > MAX_ADV_URL_LEN) {
                CFATAL_LOG("idea targeturl size greater than reserve size idea[%lu] real_size[%u]",
                                adv->idea_id,
                                src_len);
                continue;
            }
            memmove(adv->target_url, item_info.target_url().c_str(), src_len);
        } else {
            snprintf(adv->target_url, sizeof(adv->target_url), "%s",
                    item_info.target_url().c_str());
        }

        // target_url_sign
        uint32_t target_url_sign_tmp[2];
        creat_sign_fs64(adv->target_url, strlen(adv->target_url),
                &target_url_sign_tmp[0], &target_url_sign_tmp[1]);
        adv->target_url_sign = ((uint64_t)(target_url_sign_tmp[0]) << 32) | target_url_sign_tmp[1];
        
        // gen ori_target_url
        if (g_switches_on(generate_ori_target_url_sign)) {
            adv->ori_target_url_sign = adv->target_url_sign;
            CDEBUG_LOG("target_url[%s] ori_target_url_sign[%lu]", 
                    adv->target_url, adv->ori_target_url_sign);
        }

        if (g_switches_on(enable_snprintf_perf_opt)) {
            uint32_t src_len = strlen(item_info.show_url().c_str()) + 1;
            if (src_len > MAX_ADV_URL_LEN) {
                CFATAL_LOG("idea showurl size greater than reserve size idea[%lu] real_size[%u]",
                                adv->idea_id,
                                src_len);
                continue;
            }
            memmove(adv->show_url, item_info.show_url().c_str(), src_len);
        } else {
            snprintf(adv->show_url, sizeof(adv->show_url), "%s",
                    item_info.show_url().c_str());
        }
        adv->ori_title = item_info.title();
        adv->title = item_info.title();
        // title_sign
        adv->title_sign = item_info.title_sign();
        CDEBUG_LOG("adv userid[%u] ideaid[%lu] get title[%s] title_sign[%lu] from bs",
                adv->user_id, adv->idea_id, adv->title.c_str(), adv->title_sign);
        
        // gen ori_title_sign
        if (g_switches_on(generate_ori_title_sign)) {
            adv->ori_title_sign = get_creat_sign64(adv->ori_title.c_str());
            CDEBUG_LOG("ori_title[%s] ori_title_sign[%lu]", adv->ori_title.c_str(), adv->ori_title_sign);
        }

        // brand, brand_sign
        adv->brand = item_info.brand();
        adv->brand_sign = item_info.brand_sign();
        CDEBUG_LOG("adv userid[%u] ideaid[%lu] get brand[%s] brand_sign[%lu] from bs",
                adv->user_id, adv->idea_id, adv->brand.c_str(), adv->brand_sign);
        adv->subject = item_info.subject();
        CDEBUG_LOG("cur subject is [%s]", adv->subject.c_str());

        adv->desc1 = item_info.desc();
        adv->desc2 = "";

        adv->fdmc_id = item_info.mc_id();
        CDEBUG_LOG("adv user[%u] ideaid[%lu] fdmcid[%s]", adv->user_id,
                adv->idea_id, adv->fdmc_id.c_str());
        if (g_switches_on(fdmc_id_pics_sign_change) && is_transfer_pics_sign) {
            adv->fdmc_id = item_info.pics_sign();
        }
        adv->atp_id = item_info.atp_id();
        CDEBUG_LOG("adv user[%u] ideaid[%lu] get atp_id[%lu] from feedbs",
                adv->user_id, adv->idea_id, adv->atp_id);
        if (g_switches_on(add_tb_category)) {
            adv->tb_category = item_info.tb_category();
            CDEBUG_LOG("adv user[%u] ideaid[%lu] get tb_category[%s] from feedbs",
                    adv->user_id, adv->idea_id, adv->tb_category.c_str());
        }
        if (OcpcApiDict::seek(adv->unit_id) != NULL) {
            adv->is_ocpc_api_callback = true;
            CDEBUG_LOG("adv userid[%u] unitid[%lu] hit ocpc api callback", adv->user_id, adv->unit_id);
        } else {
            adv->is_ocpc_api_callback = false;
            CDEBUG_LOG("adv userid[%u] unitid[%lu] not hit ocpc api callback", adv->user_id, adv->unit_id);
        }
        adv->src_id = td.aspreq_data.src_id[0];

        adv->bid_type = item_info.bid_type();
        adv->cpm_transfer = item_info.cpm_transfer();
        CDEBUG_LOG("adv user[%u] unitid[%lu] get bid_type[%u], cpm_transfer[%lu] from feedbs",
                adv->user_id, adv->unit_id, adv->bid_type, adv->cpm_transfer);


        {
            CDEBUG_LOG("DYNC_ocpc_field_from_bs switch is on");
            adv->bid_type  = item_info.bid_type();
            adv->ocpc_bid  = item_info.ocpc_bid();
            adv->ocpc_level  = item_info.ocpc_level();
            adv->trans_type = item_info.trans_type();
            adv->trans_form = item_info.trans_form();
            CDEBUG_LOG("adv user[%u] unitid[%lu] get bid_type[%u], ocpc_bid[%u], ocpc_level[%u],"
                    "trans_type[%u], trans_form[%u] from feedbs", adv->user_id, adv->unit_id,
                    adv->bid_type, adv->ocpc_bid, adv->ocpc_level, adv->trans_type, adv->trans_form);
            if (adv->trans_form == OCPC_API) {
                adv->is_ocpc_api_callback = true;
                CDEBUG_LOG("adv unitid[%lu] trans_form[%u] is_ocpc_api_callback[%d]",
                        adv->unit_id, adv->trans_form, adv->is_ocpc_api_callback);
            }
            if (g_switches_on(add_ocpc_web_api)) {
                if (adv->trans_form == OCPC_WEB_API) {
                    adv->is_ocpc_api_callback = true;
                    CDEBUG_LOG("adv unitid[%lu] trans_form[%u] is_ocpc_api_callback[%d]",
                            adv->unit_id, adv->trans_form, adv->is_ocpc_api_callback);
                }
            }
        }

        if (g_switches_on(trans_id_from_feedbs)) {
            const GeneralTransInfo& general_trans_info = item_info.general_trans_info();
            if (general_trans_info.has_trans_id()) {
                adv->ocpc_trans_id = general_trans_info.trans_id();
            }
            CDEBUG_LOG("adv[%lu] ocpc_trans_id[%u]",
                    adv->idea_id, adv->ocpc_trans_id);
        }
        if (g_switches_on(ocpc_deep_trans_info)) {
            const GeneralTransInfo& general_trans_info = item_info.general_trans_info();
            if (general_trans_info.has_is_ocpc_deep()) {
                adv->is_ocpc_deep = general_trans_info.is_ocpc_deep();
                adv->is_ocpc_deep_mt = adv->is_ocpc_deep;
            }
            if (general_trans_info.has_deep_trans_type()) {
                adv->deep_trans_type = general_trans_info.deep_trans_type();
            }
            if (general_trans_info.has_deep_ocpc_bid()) {
                adv->deep_ocpc_bid = general_trans_info.deep_ocpc_bid();
            }
            if (general_trans_info.has_bsdeeproiq_value()) {
                adv->bsdeeproiq_value = general_trans_info.bsdeeproiq_value();
            }
            if (g_switches_on(add_bsdislikeq_to_log)) {
                if (general_trans_info.has_bs_dislikeq()) {
                    adv->bs_dislikeq = general_trans_info.bs_dislikeq();
                }
            }
            if (g_switches_on(parse_deep_ocpc_status)) {
                if (general_trans_info.has_deep_ocpc_status()) {
                    adv->deep_ocpc_status = general_trans_info.deep_ocpc_status();
                    CDEBUG_LOG("parse deep_ocpc_status[%u]", adv->deep_ocpc_status);
                }
            }
            if (g_switches_on(parse_roi_info)) {
                if (general_trans_info.has_roi_ratio()) {
                    adv->roi_ratio = general_trans_info.roi_ratio();
                    CDEBUG_LOG("parse roi_ratio[%u]", adv->roi_ratio);
                }
                if (general_trans_info.has_use_roi()) {
                    adv->use_roi = general_trans_info.use_roi();
                    CDEBUG_LOG("parse use_roi[%u]", adv->use_roi);
                }
            }
            if (adv->is_ocpc_deep == 1) {
                if (adv->deep_ocpc_bid <= adv->ocpc_bid) {
                    adv->ocpc_target_deep_cvr = Q_FACTOR;
                    CWARNING_LOG("adv[%lu] deep_ocpc_bid[%u] le ocpc_bid[%u].", 
                        adv->idea_id, adv->deep_ocpc_bid, adv->ocpc_bid);
                } else {
                    float tmp_value = (float)adv->ocpc_bid / adv->deep_ocpc_bid;
                    adv->ocpc_target_deep_cvr = (uint32_t)(tmp_value * Q_FACTOR);
                }
                if (g_switches_on(ocpc_deep_from)) {
                    adv->ocpc_deep_from = OCPX_DEEP_FROM_CUSTOMER;
                }
            }
            CDEBUG_LOG("adv[%lu] is_ocpc_deep[%u] deep_trans_type[%u] "
                    "deep_ocpc_bid[%u] ocpc_target_deep_cvr[%u] ocpc_deep_from[%u]",
                    adv->idea_id, adv->is_ocpc_deep, adv->deep_trans_type,
                    adv->deep_ocpc_bid, adv->ocpc_target_deep_cvr, adv->ocpc_deep_from);
        }
        if (g_switches_on(ad_user_model_attention_info)) {
            const GeneralTransInfo& general_trans_info = item_info.general_trans_info();
            if (general_trans_info.has_ad_user_model_attention()) {
                adv->ad_user_model_attention = general_trans_info.ad_user_model_attention();
            }
            CDEBUG_LOG("adv[%lu] parse general trans info ad_user_model_attention[%s]",
                    adv->idea_id, adv->ad_user_model_attention.c_str());
        }
        if (g_switches_on(parse_static_attention_words)) {
            const GeneralTransInfo& general_trans_info = item_info.general_trans_info();
            if (general_trans_info.has_static_attention_word()) {
                adv->static_attention_word = general_trans_info.static_attention_word();
            }
            CDEBUG_LOG("adv[%lu] parse general trans info static_attention_word[%s]",
                             adv->idea_id, adv->static_attention_word.c_str());
        }
        if (g_switches_on(ufc_tag_into_asplog)) {
            const GeneralTransInfo& general_trans_info = item_info.general_trans_info();
            if (general_trans_info.has_plan_type()) {
                adv->plan_type = general_trans_info.plan_type();
            }
            if (general_trans_info.has_objective()) {
                adv->objective = general_trans_info.objective();
            }
            CDEBUG_LOG("adv[%lu] parse general trans info plan_type[%u], objective[%u]",
                            adv->idea_id, adv->plan_type, adv->objective);
        }

        if (g_switches_on(enable_risk_trade)) {
            const GeneralTransInfo& general_trans_info = item_info.general_trans_info();
            if (general_trans_info.has_risk_control_trade_id()) {
                adv->risk_control_trade_id = general_trans_info.risk_control_trade_id();
                CDEBUG_LOG("adv[%lu] parse general trans info trade_id[%u]",
                    adv->idea_id, adv->risk_control_trade_id);
            }
        }

        if (g_switches_on(bes_target_tag_log)) {
            const GeneralTransInfo& general_trans_info = item_info.general_trans_info();
            if (general_trans_info.has_bes_target_tag()) {
                adv->bes_target_tag = general_trans_info.bes_target_tag();
                CDEBUG_LOG("adv[%lu] parse general trans info bes_target_tag[%u]",
                    adv->idea_id, adv->bes_target_tag);
            }
        }
        
        if (g_switches_on(bes_bs_assistq_xbox)) {
            const GeneralTransInfo& general_trans_info = item_info.general_trans_info();
            if (general_trans_info.has_besbs_assist_info()) {
                const BesbsAssistInfo& besbs_assist_info = general_trans_info.besbs_assist_info();
                if (besbs_assist_info.has_assistq_qvalue()) {
                    adv->bs_assistq_qvalue = besbs_assist_info.assistq_qvalue();
                    if (g_switches_on(bes_new_pv_assistq)) {
                        adv->bs_assistq_valid = besbs_assist_info.assistq_valid();
                        adv->bs_assistq_model_id = besbs_assist_info.assistq_model_id();
                        CDEBUG_LOG("adv[%lu] get bs bes_assist_in model_id[%u]", adv->bs_assistq_model_id);
                    }
                }
                CDEBUG_LOG("adv[%lu] get bs besbs_assist_info assistq_qvalue[%u]",
                        adv->idea_id, adv->bs_assistq_qvalue);
            }
        }

        if (g_switches_on(parse_bes_boost_info)) {
            const GeneralTransInfo& general_trans_info = item_info.general_trans_info();
            if (general_trans_info.has_bes_boost_info()) {
                const BesBoostInfo& bes_boost_info = general_trans_info.bes_boost_info();
                if (bes_boost_info.has_bes_boost_id()) {
                    adv->bes_boost_info.bes_boost_id = bes_boost_info.bes_boost_id();
                    CDEBUG_LOG("adv[%lu] bes_boost_id[%lu]", adv->idea_id, adv->bes_boost_info.bes_boost_id);
                }
                if (bes_boost_info.has_bes_boost_type()) {
                    adv->bes_boost_info.bes_boost_type = bes_boost_info.bes_boost_type();
                    CDEBUG_LOG("adv[%lu] bes_boost_type[%u]", adv->idea_id, adv->bes_boost_info.bes_boost_type);
                }
                if (bes_boost_info.has_bes_boost_target_budget()) {
                    adv->bes_boost_info.bes_boost_target_budget = bes_boost_info.bes_boost_target_budget();
                    CDEBUG_LOG("adv[%lu] bes_boost_target_budget[%lu]", 
                            adv->idea_id, adv->bes_boost_info.bes_boost_target_budget);
                }
                if (bes_boost_info.has_bes_boost_spend_budget()) {
                    adv->bes_boost_info.bes_boost_spend_budget = bes_boost_info.bes_boost_spend_budget();
                    CDEBUG_LOG("adv[%lu] bes_boost_spend_budget[%lu]", 
                            adv->idea_id, adv->bes_boost_info.bes_boost_spend_budget);
                }
                if (bes_boost_info.has_bes_boost_cpm_delta()) {
                    adv->bes_boost_info.bes_boost_cpm_delta = bes_boost_info.bes_boost_cpm_delta();
                    CDEBUG_LOG("adv[%lu] bes_boost_cpm_delta[%lu]", 
                            adv->idea_id, adv->bes_boost_info.bes_boost_cpm_delta);
                   if (g_switches_on(bes_boost_cpmdelta_fix)) {
                        adv->bes_boost_info.bes_boost_cpm_delta 
                                = (uint64_t)(bes_boost_info.bes_boost_cpm_delta() / 10);
                        CDEBUG_LOG("adv[%lu] update bes_boost_cpm_delta[%lu]", 
                                adv->unit_id, adv->bes_boost_info.bes_boost_cpm_delta);
                    } 
                }
                if (bes_boost_info.has_bes_boost_exit_status()) {
                    adv->bes_boost_info.bes_boost_exit_status = bes_boost_info.bes_boost_exit_status();
                    CDEBUG_LOG("adv[%lu] bes_boost_exit_status[%u]", 
                            adv->idea_id, adv->bes_boost_info.bes_boost_exit_status);
                }

                //新增排序、计价、报价调整系数
                if (g_switches_on(bes_boost_support_update)) {
                    if (bes_boost_info.has_bes_boost_cpm_ratio()) {
                        adv->bes_boost_info.bes_boost_cpm_ratio = bes_boost_info.bes_boost_cpm_ratio();
                    }
                    if (bes_boost_info.has_bes_boost_price_ratio()) {
                        adv->bes_boost_info.bes_boost_price_ratio = bes_boost_info.bes_boost_price_ratio();
                    }
                    if (bes_boost_info.has_bes_boost_adcpm_ratio()) {
                        adv->bes_boost_info.bes_boost_adcpm_ratio = bes_boost_info.bes_boost_adcpm_ratio();
                    }    
                    CDEBUG_LOG("adv[%lu] get bes_boost_cpm_ratio[%f] bes_boost_price_ratio[%f] "
                           "bes_boost_adcpm_ratio[%f]", adv->idea_id, adv->bes_boost_info.bes_boost_cpm_ratio,
                           adv->bes_boost_info.bes_boost_price_ratio, adv->bes_boost_info.bes_boost_adcpm_ratio);
                }
                
                if (g_switches_on(bes_bs_assistq_xbox)) {
                    if (bes_boost_info.has_bes_boost_sort_target()) {
                        adv->bes_boost_info.bes_boost_sort_target = bes_boost_info.bes_boost_sort_target();
                    }
                    if (bes_boost_info.has_bes_boost_bs_cpm_ratio()) {
                        adv->bes_boost_info.bes_boost_bs_cpm_ratio = bes_boost_info.bes_boost_bs_cpm_ratio();
                    }
                    if (bes_boost_info.has_bes_boost_as_cpm_ratio()) {
                        adv->bes_boost_info.bes_boost_as_cpm_ratio = bes_boost_info.bes_boost_as_cpm_ratio();
                    }
                    CDEBUG_LOG("adv[%lu] get bes_boost_sort_target[%u] bes_boost_bs_cpm_ratio[%f] "
                            "bes_boost_as_cpm_ratio[%f]", adv->idea_id,
                            adv->bes_boost_info.bes_boost_sort_target,
                            adv->bes_boost_info.bes_boost_bs_cpm_ratio,
                            adv->bes_boost_info.bes_boost_as_cpm_ratio);
                }
            }
        }

        if (g_switches_on(parse_unit_add_time)) {
            const GeneralTransInfo& general_trans_info = item_info.general_trans_info();
            std::string unit_add_time = "";
            if (general_trans_info.has_unit_add_time()) {
                unit_add_time = general_trans_info.unit_add_time();
            }
            struct tm tm;
            if (strptime(unit_add_time.c_str(), "%Y-%m-%d %H:%M:%S", &tm) != NULL) {
                tm.tm_isdst = 0;
                adv->unitid_created_time = mktime(&tm);
            } else {
                adv->unitid_created_time = 0;
            }
            CDEBUG_LOG("adv unitid add_time [%s], unitid_created_time [%u]",
                       unit_add_time.c_str(), adv->unitid_created_time);
        }

        if (g_switches_on(enable_inherit_info) || g_switches_on(enable_one_click_inherit) 
            || g_switches_on(enable_one_click_inherit_only_q)) {
            if (general_trans_info.has_inherit_status()) {
                adv->inherit_status = general_trans_info.inherit_status();
            }
            CDEBUG_LOG("adv ideaid:%lu get inherit_status:%u.", adv->idea_id, adv->inherit_status);
            CDEBUG_LOG("one_click_inherit adv ideaid:%lu get inherit_status:%u.", adv->idea_id, adv->inherit_status);
        }
        
        if (g_switches_on(enable_one_click_lift)) {
            if (general_trans_info.has_lift_budget_id()) {
                adv->lift_budget_id = general_trans_info.lift_budget_id();
            }
            if (general_trans_info.has_lift_budget()) {
                adv->lift_budget = general_trans_info.lift_budget();
            }
            if (general_trans_info.has_lift_start_time()) {
                adv->lift_start_time = general_trans_info.lift_start_time();
            }
            CDEBUG_LOG("adv planid:%lu get lift_budget_id:%lu lift_budget:%u lift_start_time:%lu.",
                    adv->plan_id, adv->lift_budget_id, adv->lift_budget, adv->lift_start_time);
            
            is_one_click_lift(q_ctx, adv);
            CDEBUG_LOG("planid: %lu is_enter_one_click_lift: %d", adv->plan_id, adv->is_enter_one_click_lift);
        }

        if (g_switches_on(enable_bid_source_into_log)) {
            if(item_info.has_bid_source()) {
                adv->bid_source = item_info.bid_source();
                CDEBUG_LOG("adv[%lu] get bid_source[%u] from proxy",
                        adv->unit_id, adv->bid_source);
            }
        }

        adv->pay_type = item_info.pay_type();
        CDEBUG_LOG("adv[%lu] get pay_type[%u] from proxy",
                adv->idea_id, adv->pay_type);

        adv->bsroiq = item_info.roi_q_value();
        adv->coec_trans_sum = item_info.coec_trans_sum();
        adv->coec_click_sum = item_info.coec_click_sum();
        CDEBUG_LOG("adv unitid[%lu] bsroiq[%u] coec_trans_sum[%u] coec_click_sum[%u]",
                    adv->unit_id, adv->bsroiq, adv->coec_trans_sum, adv->coec_click_sum);

        if (g_switches_on(ctcvrq_value_from_bs)) {
            adv->ctcvrq_value = item_info.ctcvrq_value();
            adv->is_ocpc_cpm_by_ctcvrq_value = item_info.is_ocpc_cpm_by_ctcvrq_value();
            adv->ctcvrq_ocpc_bid_ratio = item_info.ctcvrq_ocpc_bid_ratio();
            CDEBUG_LOG("ctcvrq_value[%u] is_ocpc_cpm_by_ctcvrq_value[%u] ctcvrq_ocpc_bid_ratio[%f]",
                    adv->ctcvrq_value, adv->is_ocpc_cpm_by_ctcvrq_value, adv->ctcvrq_ocpc_bid_ratio);
        }

        adv->ocpc_explore_mode = item_info.ocpc_explore_mode();
        CDEBUG_LOG("adv unitid[%lu] ocpc_explore_mode[%u]",
                    adv->unit_id, adv->ocpc_explore_mode);

        if (g_switches_on(enable_ocpc_plus_from_bs)) {
            adv->ocpc_plus_strategy = item_info.ocpc_lab_strategy();
            if (adv->ocpc_plus_strategy & 1 == 1) {
                adv->is_ocpc_plus = 1;
            }
            CDEBUG_LOG("adv unitid[%lu] ideaid[%lu] ocpc_plus[%u] ocpc_lab_strategy [%u]",
                        adv->unit_id, adv->idea_id, adv->is_ocpc_plus, adv->ocpc_plus_strategy);
        }

        //ocpc零启动 && ocpc关闭实验
        if (g_switches_on(ocpc_exp_zero_start)) {
            adv->ocpc_exp_tag = item_info.ocpc_exp_tag();

            //关闭ocpc实验，将二阶段改为第一阶段
            if (adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_REVERSE_UNIT ||
                    adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_REVERSE_TRADE2 ||
                    adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_REVERSE_TRADE1 ||
                    adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_REVERSE_DEFAULT ||
                    adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_REVERSE_ORIBID) {

                    adv->roiq_bagging_mode = OCPC_SECOND_LEVEL_OFF;

            //ocpc零启动暗投
            } else if (adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_ZERO_START_UNIT_AT ||
                    adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_ZERO_START_USER_AT) {

                    adv->roiq_bagging_mode = OCPC_ZERO_START_AT;

            //ocpc零启动明投
            } else if (adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_ZERO_START_UNIT_MT ||
                        adv->ocpc_exp_tag == OCPC_PRODUCT_EXP_ZERO_START_USER_MT) {

                    adv->roiq_bagging_mode = OCPC_ZERO_START_MT;
            }

            CDEBUG_LOG("adv ideaid[%lu] unitid[%lu] ocpc_exp_tag[%u] roiq_bagging_mode[%u]",
                        adv->idea_id, adv->unit_id, adv->ocpc_exp_tag, adv->roiq_bagging_mode);
        }

        if (g_switches_on(is_ocpc_cancel_1stage_from_bs)) {
            adv->is_ocpc_cancel_1stage = item_info.is_ocpc_cancel_1stage();
            CDEBUG_LOG("adv user[%u] unitid[%lu] is_ocpc_cancel_1stage[%d] from feedbs",
                    adv->user_id, adv->unit_id, adv->is_ocpc_cancel_1stage);
        }

        adv->mining_type = item_info.mining_type();
        CDEBUG_LOG("adv userid[%u], mining_type[%u]", adv->user_id, adv->mining_type);
        if (TD(q_ctx).bes_high_quality_advs_info[BHQ_TU_HIT] && adv->mining_type == MINING_TYPE_SEEK_UPIN_ADS) {
            TD(q_ctx).bes_high_quality_advs_info[BHQ_FEEDADPLUS_RESPONSE_NUM]++;
            CDEBUG_LOG("BHQ_RESPONSE adv ideaid[%lu], mining_type[%u]", adv->idea_id, adv->mining_type);
        }

        adv->mt_id = item_info.mt_id();
        if (adv->mt_id == 2) {
            adv->mt_id = SB_WAP_SINGLE_PIC_STYLENO;
        } else if (adv->mt_id == 3) {
            adv->mt_id = SB_WAP_MULTI_PIC_STYLENO;
        }

        adv->ori_mt_id = item_info.ori_mt_id();
        CDEBUG_LOG("set ori_mt_id to mt_id");

        if (FLAGS_program_idea && g_switches_on(program_idea)) {
            //这里判断mt赋值is_program_idea，只会作用于老框架
            //新框架会读取bs回传的is_prog_adv
            if (PROGRAM_IDEA_STYLENO == adv->mt_id) {
                adv->is_program_idea = true;
                td.bs_res_prog_adv_num++;
                CDEBUG_LOG("adv[%lu] set is_program_idea", adv->idea_id);
            }
            if (PROGRAM_IDEA_DOWNLOAD_STYLENO == adv->mt_id) {
                adv->is_program_idea = true;
                adv->is_program_download_mt = true;
                td.bs_res_prog_adv_num++;
                CDEBUG_LOG("adv[%lu] set is_program_idea", adv->idea_id);
            }
        }

        if (g_switches_on(prog_super_framework)) {
            if (general_trans_info.has_is_prog_adv()) {
                adv->is_prog_adv = general_trans_info.is_prog_adv();
                if (adv->is_prog_adv) {
                    if (adv->is_program_idea) {
                        //防止bs的返回令is_program_idea和is_prog_adv同时为true
                        CFATAL_LOG("idea[%lu] is_prog_adv and is_program_idea both true!", adv->idea_id);
                        adv->is_prog_adv = 0;
                    } else {
                        td.bs_res_prog_adv_num++;
                    }
                }
                //做好打点的兼容，返回的程序化idea数量要监控。
                //不再标记是否是下载样式is_program_download_mt
                //用到is_program_download_mt的策略都会失效
                //is_program_idea字段不会赋值为1，因此老框架不执行
                //新框架会读取bs回传的is_prog_adv
                CDEBUG_LOG("feedproxy get is_prog_adv[%d]", adv->is_prog_adv);
            }
            if (general_trans_info.has_compose_id()) {
                //程序化创意的组合id，用于打点
                adv->compose_id = general_trans_info.compose_id();
                CDEBUG_LOG("feedproxy get compose_id[%lu]", adv->compose_id);
            }
            if (general_trans_info.has_title_element_id()) {
                //程序化创意的标题元素id，用于打点
                adv->title_element_id = general_trans_info.title_element_id();
                CDEBUG_LOG("feedproxy get title_element_id[%lu]", adv->title_element_id);
                if (g_switches_on(enable_prog_idea_element_id_fix)) {
                    adv->program_title_id = general_trans_info.title_element_id();
                    CDEBUG_LOG("adv mt_id[%u], feedproxy get program_title_id[%lu]", adv->mt_id, adv->program_title_id);
                }
            }
            if (general_trans_info.has_media_element_id()) {
                //程序化创意的图片/视频元素id，用于打点
                adv->media_element_id = general_trans_info.media_element_id();
                CDEBUG_LOG("feedproxy get media_element_id[%lu]", adv->media_element_id);
                if (g_switches_on(enable_prog_idea_element_id_fix)) {
                    if (td.video_mt_id_set.find(adv->mt_id) != td.video_mt_id_set.end()) {
                        adv->program_video_id = general_trans_info.media_element_id();
                        CDEBUG_LOG("adv mt_id[%u], feedproxy get program_video_id[%lu]", adv->mt_id, adv->program_video_id);
                    } else {
                        adv->program_pic_id.emplace_back(general_trans_info.media_element_id());
                        CDEBUG_LOG("adv mt_id[%u], feedproxy get program_pic_id[%lu]", adv->mt_id, adv->program_pic_id.back());
                    }          
                }
            }
            if (general_trans_info.has_program_strategy()) {
                //程序化创意的产品策略，比如随机、mtq优选、建筑大师等，共用此字段，as只打点
                adv->program_strategy = general_trans_info.program_strategy();
                CDEBUG_LOG("feedproxy get program_strategy[%u]", adv->program_strategy);
            }
            //TODO
            //is_picture_set = ???
            //according to mt_id and program_strategy, you can calculate is_picture_set
            //prog_stage_comb = ???
            //how to calculate adv_data.prog_stage_comb
        }

        if (FLAGS_enable_title_normalize && g_switches_on(enable_title_normalize)) {
            CDEBUG_LOG("normalize title switch is on");
            normalize_title(adv->title, adv->normalized_title, adv->mt_id);
            CDEBUG_LOG("feed normalize title: ori_title is [%s]", adv->title.c_str());
            adv->title = adv->normalized_title;
            CDEBUG_LOG("feed normalize title: normalized_title is [%s]", adv->title.c_str());
        }
        
        if (g_switches_on(enable_snprintf_perf_opt)) {
            uint32_t src_len = strlen(item_info.mt_json().c_str()) + 1;
            if (src_len > MAX_ADV_JSON_LEN) {
                CFATAL_LOG("idea json size greater than reserve size idea[%lu] real_size[%u]",
                                adv->idea_id,
                                src_len);
                continue;
            }
            memmove(adv->mt_json, item_info.mt_json().c_str(), src_len);
        } else {
            snprintf(adv->mt_json, sizeof(adv->mt_json), "%s", item_info.mt_json().c_str());
        }
        CDEBUG_LOG("adv[%lu] get mt_json[%s] from proxy",
                adv->idea_id, adv->mt_json);
        CDEBUG_LOG("adv[%lu] get mt_id[%d] from proxy_mt_id[%d]",
                adv->idea_id, adv->mt_id, item_info.mt_id());

        if (g_switches_on(magic_is_open)) {
            adv->pic3_transform_allowed = item_info.pic_transform_flag();
            CDEBUG_LOG("set adv[%lu] pic_transfer_flag[%u]", adv->idea_id, adv->pic3_transform_allowed);
        }

        adv->product_id = item_info.product_id();
        CDEBUG_LOG("set adv[%lu] product_id[%ld]", adv->idea_id, adv->product_id);

        adv->is_cpv_mode = item_info.is_cpv_mode();
        adv->is_video_idea_exp = item_info.is_video_idea_exp();
        adv->product_id = item_info.product_id();
        adv->video_price_ratio = item_info.video_price_ratio();
        adv->user_ad_relevance = item_info.user_ad_relevance();

        {
            adv->app_category = item_info.app_category();
            CDEBUG_LOG("adv user[%u] ideaid[%u] get app_category[%s] from feedbs",
                    adv->user_id, adv->idea_id, adv->app_category.c_str());
        }

        /* // item_info无此字段
        if (g_switches_on(add_basic_bid)) {
            CDEBUG_LOG("DYNC_basic_bid switch is on");
            adv->basic_bid = item_info.basic_bid();
            CDEBUG_LOG("adv[%lu] get basic_bid[%u] from feedbs", adv->idea_id, adv->basic_bid);
        }
        */

        if (g_switches_on(add_kaiwu_location)) {
            CDEBUG_LOG("DYNC_kaiwu_location switch is on");
            adv->kw_pid = item_info.kw_pid();
            adv->kw_cid = item_info.kw_cid();
            CDEBUG_LOG("adv[%lu] get kw_pid[%lu]  kw_cid[%lu] from feedbs",
                    adv->idea_id, adv->kw_pid, adv->kw_cid);
        }

        if (g_switches_on(andersen_status_from_bs)) {
            adv->andersen_status = item_info.andersen_status();
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] get andersen_status[%u]",
                    adv->user_id, adv->idea_id, adv->andersen_status);
        }

        if (g_switches_on(smart_title)) {
            adv->tit_t = item_info.smart_title_status();
            adv->tit_id = item_info.smart_title_id();
            adv->ideaid_title = item_info.ideaid_title();
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] tit_t[%u] "\
                    "tit_id[%u] ideaid_title[%s] from proxy",
                    adv->user_id, adv->idea_id,
                    adv->tit_t, adv->tit_id, adv->ideaid_title.c_str());
            if (g_switches_on(print_smart_title_info)) {
                // get info from feedproxy
                adv->smart_title_info = item_info.candidate_smart_title_info();
                CDEBUG_LOG("adv userid[%u] ideaid[%lu] get smart_title_info[%s] from proxy",
                        adv->user_id, adv->idea_id, adv->smart_title_info.c_str());
            }
        }

        if (g_switches_on(open_flag_from_bs)) {
            CDEBUG_LOG("open_flag_from_bs is on");
            adv->open_flag = item_info.open_flag();
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] get open_flag[%lu]",
                    adv->user_id, adv->idea_id, adv->open_flag);

            if ((adv->open_flag & ONLY_DEEPLINK_FLAG) > 0) {
                adv->only_deeplink = 1;
            }
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] get only_deeplink[%u]",
                    adv->user_id, adv->idea_id, adv->only_deeplink);

            if ((adv->open_flag & REC_REASON_DISCARD_FLAG) > 0) {
                adv->rec_reason_discard_flag = 1;
            }
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] get rec_reason_discard_flag[%u]",
                    adv->user_id, adv->idea_id, adv->rec_reason_discard_flag);
        }

        if (g_switches_on(business_tag_from_bs)) {
            CDEBUG_LOG("business_tag_from_bs is on");
            adv->business_tag = item_info.business_tag();
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] get business_tag[%s]",
                    adv->user_id, adv->idea_id, (adv->business_tag).c_str());
        }

        if (g_switches_on(get_title_normalize_from_proxy)) {
            adv->normalized_title = item_info.normalized_title();
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] get normalized_title[%s] from proxy",
                    adv->user_id, adv->idea_id, adv->normalized_title.c_str());
        }

        if (g_switches_on(intent_intension)) {
            adv->intent_intension = item_info.intent_intension();
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] get intent_intension[%u]",
                    adv->user_id, adv->idea_id, adv->intent_intension);
        }

        if (g_switches_on(bes_media_info)) {
            adv->media_category = item_info.media_category();
            adv->media_name = item_info.media_name();
            CDEBUG_LOG("adv userid[%u] ideaid[%lu] get media_cate[%u] media_name[%s]",
                    adv->user_id, adv->idea_id, adv->media_category, (adv->media_name).c_str());
        }

        // 升级智能人群日志打点
        // 1. 智能人群 mining_type in auto_media_mining_type_list
        // 2. bes_target_tag == 0 都是cache流量, 先简易用之前的td._automedia_userid_map_tag中存储的userid->tag的映射进行补充
        if (g_switches_on(auto_media_update_feedas_v5)
                && (auto_media_mining_type_set.find(adv->mining_type)
                    != auto_media_mining_type_set.end())
                && adv->bes_target_tag == 0) {

            CDEBUG_LOG("auto_media_update_feedas_v5 (FeedproxyProcessModule): "
                    "adv userid[%lu] ideaid[%lu] mining_type[%u] bes_target_tag[%u]",
                    adv->user_id, adv->idea_id, adv->mining_type, adv->bes_target_tag);
            uint64_t tmp_user_id = adv->user_id;  //userid暂存

            //若map中已存储了本userid
            if (td._automedia_userid_map_tag.find(tmp_user_id) != td._automedia_userid_map_tag.end()) {

                //打点tag
                uint32_t tmp_bes_target_tag = td._automedia_userid_map_tag[tmp_user_id];
                // bes_target_tag打点
                adv->bes_target_tag = tmp_bes_target_tag;
                //asp日志打点tag
                adv->media_name = std::to_string(tmp_bes_target_tag);

                CDEBUG_LOG("in automedia_userid_map_tag (FeedproxyProcessModule) "
                        "adv userid[%lu] ideaid[%lu] mining_type[%u] bes_target_tag[%u] media_name[%s]",
                        adv->user_id, adv->idea_id, adv->mining_type, adv->bes_target_tag, (adv->media_name).c_str());
            }
        }

        if (g_switches_on(get_enetity_id_from_proxy)) {
            adv->entity_id_new = item_info.entity_id();
            CDEBUG_LOG("adv userid[%u] get entity_id_new[%lu]",
                    adv->user_id, adv->entity_id_new);
        }

        if (item_info.has_life_stage()) {
            adv->life_stage = item_info.life_stage();
            CDEBUG_LOG("feedproxy adv life_stage = [%u] in winfoid[%lu]", 
                      adv->life_stage, item_info.winfo_id());
        }

        // 以下为pamixer独有字段
        // pa_match_type
        if (g_switches_on(pa_in_asp_response)) {
            // get poi info from kaiwu
            uap::utility::ei_transformer::mizong::UserLocations* user_locs;
            if (g_switches_on(add_new_intent) && td._is_req_intent) {
                user_locs = &(intent_ctx->_kaiwu_attr.kaiwu_user_locations);
            } else {
                user_locs = &(kaiwu_ctx->_kaiwu_attr.kaiwu_user_locations);
            }
            if (user_locs->current_locations_size() != 0) {
                if (user_locs->current_locations(0).has_mct_lat_lng()) {
                    adv->pa_lat = user_locs->current_locations(0).mct_lat_lng().lat();
                    adv->pa_lng = user_locs->current_locations(0).mct_lat_lng().lng();
                }
            }
            adv->pa_adv_trigger_type = item_info.pa_match_type();
            adv->pa_bid_word_type = item_info.bid_word_type();
            adv->pa_extend_word_type = item_info.extend_word_type();
            adv->app_filter_method = item_info.app_filter_method();
            adv->app_tag = item_info.app_tag();
            adv->app_timestamp = item_info.app_time();
            adv->pa_replace_picture_num = item_info.replace_picture_num();
            adv->is_water_mark = item_info.is_water_mark();
            adv->is_floating_layer = item_info.is_floating_layer();
            adv->pa_mt_id = item_info.pa_mt_id();
            adv->pa_unit_info = item_info.unit_info();

            CDEBUG_LOG("adv[%lu] bid_word_type[%u] extend_word_type[%u] adv_trigger_type[%u]"
                    " app_filter_method[%u] app_tag[%lu] app_timestamp[%u] replace_picture_num[%u]"
                    " is_water_mark[%d] is_floating_layer[%d] pa_mt_id[%lu] unit_info[%lu]",
                    adv->unit_id, adv->pa_bid_word_type, adv->pa_extend_word_type,
                    adv->pa_adv_trigger_type, adv->app_filter_method, adv->app_tag,
                    adv->app_timestamp, adv->pa_replace_picture_num, adv->is_water_mark,
                    adv->is_floating_layer, adv->pa_mt_id, adv->pa_unit_info);

            for (int i = 0; i < item_info.product_trigger_type_size(); i++) {
                adv->pa_product_trigger_type_list.push_back(item_info.product_trigger_type(i));
                CDEBUG_LOG("adv[%lu] product trigger type[%u]", item_info.product_trigger_type(i));
            }
        }

        adv->product_set_id = item_info.product_set_id();
        for (int i = 0; i < item_info.product_list_size(); i++) {
            adv->product_list.emplace_back(item_info.product_list(i));
            CDEBUG_LOG("adv[%lu] product_set_id[%lu] product_id[%lu]",
                    adv->idea_id, item_info.product_set_id(), item_info.product_list(i));
        }

        //appsid+tu粒度的标题控制逻辑（trunc_bottom~trunc_top个字符范围内）
        if (g_switches_on(enable_appsid_tu_title_trunc)) {
            const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
            const char* tu = td.aspreq_data.chargelog[0].tu;

            //判断appsid及tu是否为空或与?认值相??
            if (app_sid != NULL && tu != NULL && app_sid[0] != '\0' && tu[0] != '\0') {
                uint32_t trunc_bottom_tmp = td.title_trunc_bottom_num;
                uint32_t trunc_top_tmp = td.title_trunc_top_num;
                //上下限异常
                if (trunc_bottom_tmp == 0 && trunc_top_tmp == 0){
                    CDEBUG_LOG("In appsid tu title truncate (FeedProxyModule) trunc_top_num and trunc_bottom_num invalid");
                } else {
                    //上下限正常
                    std::string adv_title = adv->title;
                    if (gbk_str_length(adv_title) < trunc_bottom_tmp) {
                        //标题长度小于最低限，过滤广告
                        CDEBUG_LOG("FOUND: in appsid tu title truncate (FeedProxyModule): adv_title is [%s]",
                            adv_title.c_str());
                        continue;
                    }
                }
            } else {
                CDEBUG_LOG("In appsid tu title truncate (FeedProxyModule) app_sid invalid or tu invalid");
            }
        }

        if (general_trans_info.has_pa_general_trans_info()) {
            const PaGeneralTransInfo& pa_general_trans_info =
                general_trans_info.pa_general_trans_info();
            if (pa_general_trans_info.has_is_rta()) {
                adv->is_rta = pa_general_trans_info.is_rta();
                CDEBUG_LOG("proxy_parse_is_rta_info adv[%lu] is_rta[%d]", adv->idea_id, adv->is_rta);
            }
            if (pa_general_trans_info.has_rta_user_score()) {
                adv->rta_user_score = pa_general_trans_info.rta_user_score();
                CDEBUG_LOG("proxy_parse_is_rta_info adv[%lu] rta_user_score[%u]", adv->idea_id, adv->rta_user_score);
            }
        }
        
        // 闪投透传信息,解析rta结果，用于update_device
        if (FLAGS_enable_pa_pre_process && g_switches_on(enable_pa_pre_process)) {
            ExRtContext* ex_rt = &pa_pre_ctx->ex_rt;
            if (FLAGS_move_pa_bdrp_to_upin_phase && g_switches_on(move_pa_bdrp_to_upin_phase)) {
                ex_rt = &pa_bdrp_ctx->ex_rt;
            }
            do {
                const PaGeneralTransInfo& pa_general_trans_info = general_trans_info.pa_general_trans_info();
                if (pa_general_trans_info.has_is_rta() && pa_general_trans_info.is_rta() == true) {
                    // 填充的时候+1了
                    int32_t cust_id = pa_general_trans_info.cust_id() - 1;
                    if (cust_id < 0) {
                        CDEBUG_LOG("adv[%lu] cust_id[%lu] is illegal", adv->idea_id, pa_general_trans_info.cust_id());
                        break;
                    }
                    ExRtSession* cust_sess = ex_rt->get_vir_session(cust_id);
                    if (cust_sess == nullptr) {
                        CDEBUG_LOG("adv[%lu] cust_id[%lu] is illegal, ex_rt_session is nullptr",
                                adv->idea_id, pa_general_trans_info.cust_id());
                        break;
                    }
                    cust_sess->set_need_ad_rta_update(true);
                }
            } while(0);
        }

        parse_pa_program_idea(general_trans_info, adv);

        CDEBUG_LOG("pastore refactor adv winfoid[%llu] has_is_pa_refactor[%d] has_is_store_refactor[%d] "
                "is_pa_refactor[%d] is_store_refactor[%d]",
                adv->winfo_id, item_info.has_is_pa_refactor(), item_info.has_is_store_refactor(),
                item_info.is_pa_refactor(), item_info.is_store_refactor());
        CDEBUG_LOG("pastore refactor adv winfoid[%llu] has_pastore_info[%d] pastore_info[%s]", 
                adv->winfo_id, item_info.has_pa_store_info(), item_info.pa_store_info().ShortDebugString().c_str());
        if (FLAGS_enable_pastore_refactor && g_switches_on(enable_pastore_refactor)) {
            if (item_info.has_is_pa_refactor() && item_info.is_pa_refactor()) {
                if (!pa_pre_ctx->is_valid_pa_flow()) {
                    CDEBUG_LOG("filter pa refactor adv[%llu] under invalid flow", adv->winfo_id);
                    continue;
                }
                adv->is_pa_refactor = true;
            } else {
                adv->is_pa_refactor = false;
            }
            
            if (item_info.has_is_store_refactor() && item_info.is_store_refactor()) {
                if (!pa_pre_ctx->is_valid_store_flow()) {
                    CDEBUG_LOG("filter store refactor adv[%llu] under invalid flow", adv->winfo_id);
                    continue;
                }
                adv->is_store_refactor = true;
            } else {
                adv->is_store_refactor = false;
            }
           
            if (adv->is_pa_refactor) {
                adv->is_valid_pastore = true;
                adv->native_trans_from = item_info.trans_form();
                if (parse_pa_info(q_ctx, item_info.pa_store_info(), adv) != 0) {
                    CWARNING_LOG("parse pa info failed");
                    continue;
                }
            } else if (adv->is_store_refactor) {
                adv->is_valid_pastore = true;
                adv->native_trans_from = item_info.trans_form();
                if (parse_store_info(item_info.pa_store_info(), adv) != 0) {
                    CWARNING_LOG("parse store info failed");
                    continue;
                }
            } else {
                adv->is_valid_pastore = false;
            }
            CDEBUG_LOG("pastore is_pa_refactor[%d] is_valid_pastore[%d] product_list_size[%d]",
                    adv->is_pa_refactor, adv->is_valid_pastore, adv->product_list.size());
        }

        if (g_switches_on(pa_add_adrest_idea_title)) {
            if (adv->is_store_refactor || adv->is_pa_refactor) {
                adv->pa_ori_idea_title = adv->ori_title;
                CDEBUG_LOG("set pa ori idea title[%s] from pastore idea ori title", adv->ori_title.c_str());
            }
        }
        
        // 自提图标记
        adv->all_img_ziti = general_trans_info.pa_general_trans_info().all_img_ziti();
        CDEBUG_LOG("idea:%lu, all_img_ziti:%u", adv->idea_id, adv->all_img_ziti);

        if (g_switches_on(adv_add_huitu)) {
            adv->huitu_id = item_info.huitu_id();
            CDEBUG_LOG("adv huitu_id is [%d].", adv->huitu_id);
        }

        if (g_switches_on(adv_add_pa_pdsq)) {
            for (int i = 0; i < item_info.pdsq_list_size(); i++) {
                adv->pa_pdsq_list.push_back(item_info.pdsq_list(i));
            }
            CDEBUG_LOG("adv pa_pdsq_list size is [%d].", adv->pa_pdsq_list.size());
        }

        // attached_styles 叠加mt
        adrest_newstyle_info_t style_info;
        for (uint32_t idx = 0; idx < item_info.attached_styles_size(); ++idx) {
            const feed::feedproxy::AdvInfoItem::AttachedStyle & style =
                item_info.attached_styles(idx);
            style_info.newstyle_id = style.mt_id();
            style_info.mt_json = style.mt_json().c_str();
            adv->adrest_newstyle_list.push_back(style_info);
            CDEBUG_LOG("adv[%lu] add newstyle[%u] json_id[%lu] mt_json[%s]",
                    adv->idea_id, style_info.newstyle_id,
                    style_info.json_id, style_info.mt_json.c_str());
        }

        // fill intent keyword feature info
        if (item_info.match_type() == MATCH_TYPE_INTENT_KEYWORDS && item_info.has_pa_intent_keywords_info()) {
            adv->pa_intent_keywords_info.package_name_sign = item_info.pa_intent_keywords_info().package_name_sign();
            adv->pa_intent_keywords_info.query = item_info.pa_intent_keywords_info().query();
            adv->pa_intent_keywords_info.type = item_info.pa_intent_keywords_info().type();
            adv->pa_intent_keywords_info.rank = item_info.pa_intent_keywords_info().rank();
            adv->pa_intent_keywords_info.weight = item_info.pa_intent_keywords_info().weight();
        }

        //解析proxy返回qury title sim
        adv->query_title_sim = item_info.query_title_sim();    
        if (adv->query_title_sim > -2.0) {
        //-2.0 为默认值，大于-2.0 则为相似度计算成功
            ubmonitor::monitor_record_general_value(q_ctx, adv->query_title_sim, "query_title_sim_value", "query_title_sim");
            ubmonitor::monitor_record_general_value(q_ctx, 1.0, "get_query_title_sim_success_num", "query_title_sim");
        } else {
            ubmonitor::monitor_record_general_value(q_ctx, 0.0, "get_query_title_sim_success_num", "query_title_sim");
        }
        CDEBUG_LOG("adv[%lu] query_title_sim[%.3f]", adv->idea_id, adv->query_title_sim);
        if (item_info.has_ocpc_common_tag()) {
            adv->ocpc_common_tag = item_info.ocpc_common_tag();
            CDEBUG_LOG("adv[%lu] use_ocpc_common_tag[%u]", adv->idea_id, adv->ocpc_common_tag);
        }

        if (g_switches_on(auto_bid_ori_info)) {
            if (item_info.has_auto_bid_bid_ori()) {
                adv->auto_bid_bid_ori = item_info.auto_bid_bid_ori();
            }
            if (item_info.has_auto_bid_deep_obid_ori()) {
                adv->auto_bid_deep_obid_ori = item_info.auto_bid_deep_obid_ori();
            }
            CDEBUG_LOG("adv[%lu] auto_bid  bid_ori[%u], deep_obid_ori[%u]",
                    adv->idea_id, adv->auto_bid_bid_ori, adv->auto_bid_deep_obid_ori);
        }

        if (!g_switches_on(disable_boost_info)) {
            if (item_info.has_boost_info_bundle()) {
                const feed::BoostInfo& boost_info_bundle = item_info.boost_info_bundle();
                adv->boost_info.boost_id = boost_info_bundle.boost_id();
                adv->boost_info.boost_type = boost_info_bundle.boost_type();
                adv->boost_info.boost_target_budget = boost_info_bundle.boost_target_budget();
                adv->boost_info.boost_budget_cost = boost_info_bundle.boost_budget_cost();
                adv->boost_info.is_boost_budget = boost_info_bundle.is_boost_budget();
                adv->boost_info.is_boost_adv = boost_info_bundle.is_boost_adv();
                adv->boost_info.cpm_boost = boost_info_bundle.cpm_boost() / 10;
                adv->boost_info.boost_unit_score = boost_info_bundle.boost_unit_score();
                adv->boost_info.trade_boost_cpm_coef = boost_info_bundle.trade_boost_cpm_coef();
                adv->boost_exit_status = boost_info_bundle.boost_exit_status(); 
                CDEBUG_LOG("adv[%lu] boost_info[%s]", adv->idea_id, boost_info_bundle.ShortDebugString().c_str());
            }

            if (g_switches_on(receive_boost_info_as_a_whole)) {
                adv->boost_info_bundle.CopyFrom(item_info.boost_info_bundle());
            }
        }


        if (g_switches_on(bes_proxy_add_rta_obid)) {
            if (item_info.has_rta_bid_type()) {
                adv->rta_bid_type = item_info.rta_bid_type();
                CDEBUG_LOG("feedproxy adv[%lu] get rta_bid_type[%lu]", adv->user_id, adv->rta_bid_type);
                if (adv->rta_bid_type == RTA_BID) {
                    td.pv_has_rta_bid_type = true;
                }
            }
            if (item_info.has_ori_ocpc_bid()) {
                adv->ori_ocpc_bid = item_info.ori_ocpc_bid();
                CDEBUG_LOG("feedproxy adv[%lu] get ori_ocpc_bid[%lu]", adv->user_id, adv->ori_ocpc_bid);
            }
            if ((g_switches_on(enable_feed_rta_bid_type) || g_switches_on(support_rta_cpc_bid)) && item_info.has_ori_bid()) {
                adv->rta_origin_bid = item_info.ori_bid();
                CDEBUG_LOG("feedproxy adv[%lu] get ori_bid[%lu]", adv->user_id, adv->rta_origin_bid);
            }
            //设置cpc rta出价的最大值
            if (g_switches_on(bes_rta_bid_adv_adjust) && 
                    adv->rta_bid_type == RTA_BID && adv->bid_type == CPC_BID_TYPE) {
                if (BesRtaBidUseridDict::seek(adv->user_id, adv->bid_type) != NULL) {
                    td.pv_cpc_rta_bid = adv->bid > td.pv_cpc_rta_bid ? adv->bid : td.pv_cpc_rta_bid;
                    CDEBUG_LOG("set pv_cpc_rta_bid[%u] adv[%lu] bid_type[%u]", 
                            td.pv_cpc_rta_bid, adv->user_id, adv->bid_type);
                }
            }
        }
        
        if (g_switches_on(enable_custom_exp_id) && item_info.has_rta_custom_exp_id()) {
            adv->rta_custom_exp_id = item_info.rta_custom_exp_id();
            CDEBUG_LOG("proxy adv[%lu] get rta_custom_exp_id[%lu]", adv->user_id, adv->rta_custom_exp_id);
        }

        if (g_switches_on(url_wildcard_add_rta_cache_qid) && item_info.has_rta_cache_qid()) {
            adv->rta_cache_qid = item_info.rta_cache_qid();
            CDEBUG_LOG("proxy adv[%lu] get rta_cache_qid[%llu]", adv->user_id, adv->rta_cache_qid);
        }

        if (g_switches_on(ecom_prod_price_bid_ratio) && item_info.has_ecom_ads_price_bid_ratio()) {
            adv->ecom_ads_price_bid_ratio = item_info.ecom_ads_price_bid_ratio();
            CDEBUG_LOG("adv[%lu] got ecom_ads_price_bid_ratio[%f]", adv->idea_id, adv->ecom_ads_price_bid_ratio);
        }
        
        if (g_switches_on(parse_rta_status) && item_info.has_rta_status()) {
            adv->rta_status = item_info.rta_status();
            CDEBUG_LOG("adv[%lu] set rta_status[%u]", adv->idea_id, adv->rta_status);
            if (adv->rta_status > 0) {
                bsl::string rta_interact_info = "";
                // 是否命中redis返回
                int redis_res = adv->rta_status & (1 << 0);
                // 广告主返回投放状态
                int user_res = 0;
                user_res |= ((adv->rta_status & (1 << 1)) != 0) ? FEED_RTA_ALL : 0;
                user_res |= ((adv->rta_status & (1 << 2)) != 0) ? FEED_RTA_REJECT : 0;
                user_res |= ((adv->rta_status & (1 << 3)) != 0) ? FEED_RTA_PART : 0;
                // 广告主投放是否命中这个创意
                int part_res = ((adv->rta_status & (1 << 4)) != 0) ? 1 : 0;
                rta_interact_info.appendf("%d|%d|%d", redis_res, user_res, part_res);
                adv->rta_interact_info = rta_interact_info.c_str();
                CDEBUG_LOG("adv[%lu] set rta_interact_info[%s]", adv->idea_id, adv->rta_interact_info.c_str());
            }
        }
        if (g_switches_on(bes_update_rta_bid_rise) && item_info.has_rta_bid_rise()) {
            adv->rta_bid_rise = item_info.rta_bid_rise();
            CDEBUG_LOG("adv[%lu] get rta_bid_rise[%.3f]", adv->idea_id, adv->rta_bid_rise);
        }
        
        //设置app安装状态
        if (g_switches_on(set_bes_app_install) && td.aspreq_data.iad_ex_list.size() > 0) {
            const feed::feedas::new_dict::z::BesUseridAppbitDict::V* bes_userid_appbit_ptr;
            if ((bes_userid_appbit_ptr = BesUseridAppbitDict::seek(adv->user_id)) != NULL) {
                //读app安装位数
                uint32_t app_bit = bes_userid_appbit_ptr->app_bit();
                uint32_t iad_ex_idx = app_bit >> REALTIME_APP_IAD_ID_POS_SHIFT;
                CDEBUG_LOG("feedproxy adv[%lu] get app_bit[%u] iad_ex_idx[%u]", adv->user_id, app_bit, iad_ex_idx);
                //根据位数读嗅探列表获取安装状态
                if (iad_ex_idx < td.aspreq_data.iad_ex_list.size()) {
                    uint64_t iad_id = td.aspreq_data.iad_ex_list[iad_ex_idx];
                    uint32_t bit_idx = app_bit & REALTIME_APP_IAD_ID_POS_MASK;
                    uint64_t iad_id_match = iad_id & (((uint64_t) 1) << bit_idx);
                    adv->bes_app_install = iad_id_match > 0 ? 1 : 0;
                    CDEBUG_LOG("feedproxy adv[%lu] bit_idx[%u] iad_id_match[%lu] app_install[%u]", 
                            adv->user_id, bit_idx, iad_id_match, adv->bes_app_install);
                }
            }
        }  
        
        if (g_switches_on(video_sign_in_als) && item_info.has_video_sign()) {
            adv->video_sign = item_info.video_sign();
            CDEBUG_LOG("adv[%lu] use_video_sign[%u]", adv->idea_id, adv->video_sign);
        }

        for (uint32_t idx = 0; idx < item_info.comp_info_size(); ++idx) {
            const feed::ResCompInfo& compInfo = item_info.comp_info(idx);
            comp_info_t cinfo;
            cinfo.comp_json_id = compInfo.comp_json_id();
            cinfo.comp_mt_id = compInfo.comp_mt_id();
            adv->comp_info.push_back(cinfo);
            CDEBUG_LOG("adv[%lu] comp_json_id[%lu] comp_mt_id[%u]",
                    adv->idea_id, cinfo.comp_json_id, cinfo.comp_mt_id);
        }

        if (g_switches_on(get_budget_exp_framework_info_from_proxy)) {
            for (int i = 0; i < item_info.budget_exp_framework_info_size(); ++i) {
                const feed::BudgetExpFrameworkInfoItem& item = item_info.budget_exp_framework_info(i);
                if (item.has_budget_id() &&
                        item.has_budget_id_user_consume() && item.has_budget_id_plan_consume() &&
                        item.has_budget_id_user_budget() && item.has_budget_id_plan_budget() &&
                        item.has_budget_id_flow_ratio()) {
                    bes::proxy::BudgetExpFrameworkInfoItem bu_exp_item;
                    bu_exp_item.budget_id = item.budget_id();
                    bu_exp_item.budget_id_user_consume = item.budget_id_user_consume();
                    bu_exp_item.budget_id_plan_consume = item.budget_id_plan_consume();
                    bu_exp_item.budget_id_user_budget = item.budget_id_user_budget();
                    bu_exp_item.budget_id_plan_budget = item.budget_id_plan_budget();
                    bu_exp_item.budget_id_flow_ratio = item.budget_id_flow_ratio();
                    adv->budget_exp_framework_info.emplace_back(bu_exp_item);
                } else {
                    CWARNING_LOG("adv[%lu] budget_exp_framework_info has no info, skip", adv->idea_id);
                }
            }
            CDEBUG_LOG("adv user_id[%llu] plan_id[%llu] unit_id[%lu]: %s",
                    adv->user_id, adv->plan_id, adv->unit_id, adv->print_budget_exp_framework_info().c_str());
        }

        if (g_switches_on(as_use_autobid_field)) {
            if (item_info.has_auto_bid_upper_bound()) {
                adv->auto_bid_upper_bound = item_info.auto_bid_upper_bound();
                adv->orig_auto_bid_upper_bound = item_info.auto_bid_upper_bound();
            }
            if (item_info.has_auto_bid_lower_bound()) {
                adv->auto_bid_lower_bound = item_info.auto_bid_lower_bound();
                adv->orig_auto_bid_lower_bound = item_info.auto_bid_lower_bound();
            }
            if (item_info.has_auto_bid_max_charge()) {
                adv->auto_bid_max_charge = item_info.auto_bid_max_charge();
            }
            if (item_info.has_is_auto_bid()) {
                adv->is_auto_bid = item_info.is_auto_bid();
            }
            if (g_switches_on(use_deep_autobid_field)) {
                if (item_info.has_auto_bid_deep_upper_bound()) {
                    adv->auto_bid_deep_upper_bound = item_info.auto_bid_deep_upper_bound();
                    adv->orig_auto_bid_deep_upper_bound = item_info.auto_bid_deep_upper_bound();
                }
                if (item_info.has_auto_bid_deep_lower_bound()) {
                    adv->auto_bid_deep_lower_bound = item_info.auto_bid_deep_lower_bound();
                    adv->orig_auto_bid_deep_lower_bound = item_info.auto_bid_deep_lower_bound();
                }
                CDEBUG_LOG("adv[%lu] use autobid_field, deep_upper_bound[%u] deep_lower_bound[%u]",
                        adv->idea_id, adv->auto_bid_deep_upper_bound, adv->auto_bid_deep_lower_bound);
            }
            if (g_switches_on(besrta_add_autobid_field)) {
                if (item_info.has_is_auto_bid_manual()) {
                    adv->is_auto_bid_manual = item_info.is_auto_bid_manual();
                }
            }
            CDEBUG_LOG("adv[%lu] use autobid_field, upper_bound[%u] lower_bound[%u] max_charge[%u] is_auto_bid[%d]",
                    adv->idea_id, adv->auto_bid_upper_bound, adv->auto_bid_lower_bound,
                    adv->auto_bid_max_charge, adv->is_auto_bid);
        }

        if (g_switches_on(enable_crowd_bid_strategy)){
            CDEBUG_LOG("adv[%u] set crowd bid info.", adv->idea_id);
            set_crowd_bid_info(adv, intent_ctx, lookalike_crowds_ids_len_limit);
        }

        if (g_switches_on(ocpc_reshow_prepos) && td._need_reshow) {
            CDEBUG_LOG("adv[%u] run set need reshow", adv->user_id);
            set_need_reshow(q_ctx, adv);
        }

        if (g_switches_on(enable_realtime_cuid_sequence) && is_realtime_cuid_sequence) {
            auto it = td.realtime_subject_eshow_sequence_map.find(adv->subject);
            if (it != td.realtime_subject_eshow_sequence_map.end()) {
                adv->realtime_subject_eshow_sequence = it->second;
            }
            it = td.realtime_subject_click_sequence_map.find(adv->subject);
            if (it != td.realtime_subject_click_sequence_map.end()) {
                adv->realtime_subject_click_sequence = it->second;
            }
            if (adv->entity_item_list.size() > 0) {
                it = td.realtime_entity_eshow_sequence_map.find(adv->entity_item_list[0].entity_tag);
                if (it != td.realtime_entity_eshow_sequence_map.end()) {
                    adv->realtime_entity_eshow_sequence = it->second;
                }
                it = td.realtime_entity_click_sequence_map.find(adv->entity_item_list[0].entity_tag);
                if (it != td.realtime_entity_click_sequence_map.end()) {
                    adv->realtime_entity_click_sequence = it->second;
                }
            }
            it = td.realtime_brand_eshow_sequence_map.find(adv->brand);
            if (it != td.realtime_brand_eshow_sequence_map.end()) {
                adv->realtime_brand_eshow_sequence = it->second;
            }
            it = td.realtime_brand_click_sequence_map.find(adv->brand);
            if (it != td.realtime_brand_click_sequence_map.end()) {
                adv->realtime_brand_click_sequence = it->second;
            }
            CDEBUG_LOG("feedproxy sequential event realtime_subject_eshow_sequence[%u] realtime_subject_click_sequence[%u] realtime_entity_eshow_sequence[%u] realtime_entity_click_sequence[%u] realtime_brand_eshow_sequence[%u] realtime_brand_click_sequence[%u] for adv[%lu]", 
                adv->realtime_subject_eshow_sequence, adv->realtime_subject_click_sequence, adv->realtime_entity_eshow_sequence, adv->realtime_entity_click_sequence, adv->realtime_brand_eshow_sequence, adv->realtime_brand_click_sequence, adv->idea_id);
        }

       if (g_switches_on(enable_collaborate_recall_repeat_type)) {
            adv->collaborate_recall_repeat_type = item_info.collaborate_recall_repeat_type();
            CDEBUG_LOG("adv[%lu] user_id[%lu] hit collaborate_recall_repeat_type[%lu]",
                        adv->idea_id, adv->user_id, adv->collaborate_recall_repeat_type);
        }

        if (FLAGS_enable_geed && g_switches_on(enable_geed) && item_info.ad_type() == GD_PRODUCT_AD_TYPE) {
            snprintf(adv->mt_newstyle, sizeof(adv->mt_newstyle), "%s", item_info.mt_json().c_str());
            adv->gd_tpl_id = item_info.gd_tpl_id(); 
            adv->gd_ext_info = item_info.gd_ext_info();
            adv->gd_expend = item_info.gd_expend();
            adv->src_id = item_info.gd_src_id();
            adv->gd_speed = item_info.gd_speed();

            CDEBUG_LOG("geed adv[%lu] has src_id[%d]", adv->idea_id, adv->src_id);
            td.original_gd_advlist.insert_adv(adv);
            td.gd_res_adv_num++;
        } else {
            td.original_advlist.insert_adv(adv);    
        }
        RECORD_ADV_MONITOR(q_ctx, adv, ORI_NUM, 1);
        if (g_switches_on(trace_mri_with_tag_id)) {
            td.mri_adv_monitor.add_item(q_ctx, &MRI_ENTRY_NUM, tag_id_type::ADV_FILTER, adv);
        }
        if (g_switches_on(enable_bid_mri)) {
            td.mri_adv_monitor.add_item(q_ctx, &MRI_BID_ENTRY_NUM, tag_id_type::ADV_FILTER, adv, true);
        }
        td.proxy_res_adv_num++;

        if (g_switches_on(game_midpage_select_idea_srcid)) {
            if (general_trans_info.src_id_size() > 0) {
                adv->idea_src_id = general_trans_info.src_id(0);
                CDEBUG_LOG("game midpage select idea[%lu] has src_id[%d]", adv->idea_id, adv->idea_src_id);
            }
        }

        if (g_switches_on(global_bid_adjustment) && item_info.has_global_bid_adjustment()) {
            adv->global_bid_adjustment.CopyFrom(item_info.global_bid_adjustment());
            execute_global_bid_adjustment(q_ctx, adv);
        }
        if (g_switches_on(proxy_assistq_model) && td.is_need_proxy_assistq && item_info.has_assistq_info()) {
            adv->proxy_assistq_info = item_info.assistq_info();
            CDEBUG_LOG("adv[%lu] assistq info [%s]", adv->idea_id, adv->proxy_assistq_info.c_str());
        }

        if (g_switches_on(index_assistq_model)) {
            adv->index_assistq_info = item_info.index_assistq_info();
            CDEBUG_LOG("adv[%lu] index assistq [%s]", adv->idea_id, adv->index_assistq_info.c_str());
        }

        if (g_switches_on(receive_adv_inheritance_fields) || g_switches_on(enable_one_click_inherit) 
            || g_switches_on(enable_one_click_inherit_only_q)) {
            adv->is_being_inherited = item_info.is_being_inherited();
            adv->unit_ids_inherited_from = {item_info.unit_ids_inherited_from().begin(), item_info.unit_ids_inherited_from().end()};
            adv->inheritor_state = item_info.inheritor_state();
            CDEBUG_LOG("one_click_inherit idea_id[%lu] is being inherited [%d] inheritor state [%d]", adv->idea_id, 
                adv->is_being_inherited, adv->inheritor_state);
        }

        if (g_switches_on(enable_rta_idea_bid) && item_info.recv_bid()) {
            idea_bid_t idea_bid_value;
            idea_bid_value.ignore = item_info.ignore_bid();
            idea_bid_value.idea_bid = item_info.rta_idea_bid();
            rta_bid_map[item_info.idea_id()] = idea_bid_value;
        }

        // 针对暗投爆量的情况，进行暗投频控
        // feedproxy -> filter
        if (g_switches_on(antou_freq_control) 
                && is_src_in_config(PD()->global_params_conf->antou_freq_control_srcids(), src_id)) {

            uint32_t cmatch = td.aspreq_data.cmatch[0];
            {
                std::tuple<uint32_t, uint32_t, uint32_t, uint32_t, uint32_t> keys[] = {
                    {cmatch, adv->ad_lib_src, td.cvt_crowd, adv->user_id, 0},
                    {cmatch, adv->ad_lib_src, td.cvt_crowd, 0, adv->trans_type},
                    {cmatch, adv->ad_lib_src, 0, adv->user_id, 0},
                    {cmatch, adv->ad_lib_src, 0, 0, adv->trans_type},
                    {cmatch, adv->ad_lib_src, 0, 0, 0}
                };
                if (AntouFreqControlWithRedisNew::seek_any(keys, [&adv](const auto* item) {
                            adv->antou_freq_ttl = item->ttl();
                            adv->antou_freq_thr = item->value();
                            return true;
                        })) {
                    
                    if (adv->antou_freq_ttl > 0) {
                        bsl::string temp;
                        temp.appendf("%u_%u", cmatch, adv->user_id);
                        antou_freq_control_keys.emplace(std::make_pair(temp, adv), adv->antou_freq_ttl);
                        CDEBUG_LOG("adv[%u] antou freq control for cmatch[%u] f_type[%u] crowd_tag[%u]",
                            adv->user_id, cmatch, adv->ad_lib_src, td.cvt_crowd());
                    }
                }
            }
        }
    }
    //td.original_advlist.print_advlist("Pre-optimize");

END_PARSE_ADVS:
    if (g_switches_on(antou_freq_control)) {
        {
            iaa_fill_redis_key_v2(&td.antou_freq_redis, antou_freq_control_keys, 
                    &td.redis_antou_freq_response_new, AntouFreqOnRPCNew);
        }
    }

    if (g_switches_on(trace_mri_with_tag_id)) {
        td.mri_adv_monitor._original_advlist.clone(&td.original_advlist);
    }

    if (g_switches_on(enable_realtime_redis)) {
        if (td.mt_comp_redis.join()) {
            if (parse_mt_comp_response(q_ctx) < 0) {
                CWARNING_LOG("parse mt_comp_response failed");
            }
        }
    }

    // 闪投update_device, add by zhongxiaocheng
    if (FLAGS_enable_pa_pre_process && g_switches_on(enable_pa_pre_process)) {
        do {
            ExRtContext* ex_rt = &pa_pre_ctx->ex_rt;
            if (FLAGS_move_pa_bdrp_to_upin_phase && g_switches_on(move_pa_bdrp_to_upin_phase)) {
                ex_rt = &pa_bdrp_ctx->ex_rt;
            }
            std::unordered_map<uint32_t, const pa::pdr::interface::RecProdList*> cust_to_rec_prod_map;
            for (const auto& prod_list : feedproxy_response->share().rec_product_list()) {
                uint32_t cust_id = prod_list.cust_id();
                if (cust_id >= ex_rt->get_exrt_cust_num()) {
                    CWARNING_LOG("rta invalid cust_id[%u] from pamixer.", cust_id);
                    continue;
                }
                cust_to_rec_prod_map[cust_id] = &prod_list;
                if (com_log_enabled(COMLOG_DEBUG)) {
                    CDEBUG_LOG("pa_rec_prod_list: %s", prod_list.ShortDebugString().c_str());
                }
            }
            // 遍历所有RTA客户
            for (int cust_id = EXRT_CUST_NUM; cust_id < PD()->pa_ex_rt_conf->cust_conf_size(); ++cust_id) {
                ExRtSession* cust_sess = ex_rt->get_vir_session(cust_id);
                if (cust_sess == nullptr) {
                    CWARNING_LOG("cust_id[%lu] is illegal, ex_rt_session is nullptr", cust_id);
                    continue;
                }
                uint32_t is_ad_rta_cust = PD()->pa_ex_rt_conf->cust_conf(cust_id).is_ad_rta_cust();
                // need_rta_update判断缓存是否过期, need_ad_rta_update判断是否向客户发起RTA请求
                if (cust_sess->need_rta_update()) {
                    // 广告RTA客户只在有广告触发时请求客户
                    if (g_switches_on(enable_pa_ad_rta) && is_ad_rta_cust > 0) {
                        // enable_send_pa_ad_rta_to_jdproxy关闭的情况下，由pamixer发送rta请求到jdproxy
                        // add by zhongxiaocheng
                        if (cust_sess->need_ad_rta_update() && g_switches_on(enable_send_pa_ad_rta_to_jdproxy)) {
                            cust_sess->update_device();
                            CDEBUG_LOG("cust[%u] need update ad rta device.", cust_id);
                        }
                        continue;
                    }   

                    // 商品RTA只要设备号过期就请求客户
                    const auto iter = cust_to_rec_prod_map.find(cust_id);
                    if (iter != cust_to_rec_prod_map.end() && iter->second != nullptr) {
                        cust_sess->update_rta_device(*iter->second);
                        CDEBUG_LOG("cust[%u] need update rta device with rec prod.", cust_id);
                        continue;
                    }
                    cust_sess->update_device();
                    CDEBUG_LOG("cust[%u] need update rta device.", cust_id);
                }
            }
        } while(0);
    }

    if (feedproxy_response->has_share()) {
        if (feedproxy_response->share().has_interest_ids()) {
            snprintf(td.interest_ids, MAX_BC_DIRECTIONAL_INFO_LEN,
                "%s",feedproxy_response->share().interest_ids().c_str());
            CDEBUG_LOG("feed_proxy interest_ids[%s]", td.interest_ids);
        }

        if (feedproxy_response->share().has_user_profile_index()) {
            td.user_profile_index = feedproxy_response->share().user_profile_index();
            CDEBUG_LOG("td.user_profile_index is [%u]", td.user_profile_index);
        }

        for (int i = 0; i < feedproxy_response->share().term_list_size(); i++) {
            td._term_list.push_back(feedproxy_response->share().term_list(i));
        }
        CDEBUG_LOG("td._term_list size  is [%u]", td._term_list.size());
    }

    if (g_switches_on(print_mtq_in_asp)) {
        ubmonitor::monitor_record_general_value(q_ctx, adv_num_bs_mtq * 1.0, 
                "adv_num_by_bs_mtq", "program_idea");
    }

    if (feedproxy_response->has_shitu_info()) {
        const feed::feedproxy::ShituInfo& shitu_info = feedproxy_response->shitu_info();
        if (shitu_info.has_bs_tg1_res_num()) {
            td.bs_res_adv_num = shitu_info.bs_tg1_res_num();
        }
        if (shitu_info.has_bs_tg2_res_num()) {
            td.pabs_res_adv_num = shitu_info.bs_tg2_res_num();
        }
        if (shitu_info.has_pa_res_num()) {
            td.pamixer_res_adv_num = shitu_info.pa_res_num();
        }
        if (shitu_info.filter_info_size() > 0) {
            uint32_t filter_info_size = shitu_info.filter_info_size();
            for (uint32_t i = 0; i < filter_info_size; i++) {
                feed::feedproxy::AdvFilterInfo proxy_filter_info = shitu_info.filter_info(i);
                parse_adv_filter_info(q_ctx, i, proxy_filter_info);
            }
        }

        if (g_switches_on(print_richq_shitu_info) && shitu_info.has_richq_shitu_info()) {
            parse_richq_shitu_info(q_ctx, shitu_info.richq_shitu_info());
        }

        if (g_switches_on(enable_record_ue_filt_info)) {
            parse_ue_filt_info(td, shitu_info);
        }
    }

    if (g_switches_on(asplog_record_latency) && feedproxy_response->has_module_time()) {
        const feed::feedproxy::ModuleTime& module_time = feedproxy_response->module_time();

        td.elastic_manager.set_limit_time(ELASTIC_CONTROL_MODULE::BESBS_MODULE, module_time.besbs().limit());
        td.elastic_manager.set_latency(ELASTIC_CONTROL_MODULE::BESBS_MODULE, module_time.besbs().elapse());

        td.elastic_manager.set_limit_time(ELASTIC_CONTROL_MODULE::ADPLUS_MODULE, module_time.adplus().limit());
        td.elastic_manager.set_latency(ELASTIC_CONTROL_MODULE::ADPLUS_MODULE, module_time.adplus().elapse());

        td.elastic_manager.set_limit_time(ELASTIC_CONTROL_MODULE::FEEDPROXY_STRATEGY, module_time.strategy().limit());
        td.elastic_manager.set_latency(ELASTIC_CONTROL_MODULE::FEEDPROXY_STRATEGY, module_time.strategy().elapse());

        if (module_time.has_adv_server()) {
            td.elastic_manager.set_limit_time(
                    ELASTIC_CONTROL_MODULE::ADV_SERVER_MODULE, module_time.adv_server().limit());
            td.elastic_manager.set_latency(
                    ELASTIC_CONTROL_MODULE::ADV_SERVER_MODULE, module_time.adv_server().elapse());
        }
    }

    if (FLAGS_enable_geed && g_switches_on(enable_geed)) {
        td.original_gd_advlist.print_advlist("feedproxy gd advlist");
    }

    td.original_advlist.print_advlist("feedproxy advlist");

    if (g_switches_on(write_index_log)) {
        INDEX_LOG(TD(q_ctx), g_index_name(proxy_res_adv_num), td.proxy_res_adv_num);
    }

    return 0;
}

bool FeedProxyProcessModule::is_one_click_lift(im::remix::QueryContext* q_ctx, advt_data_t* adv) {
    ThreadData& td = TD(q_ctx);
    if (nullptr == adv) {
        return false;
    }
    adv->is_enter_one_click_lift = false;

    // skip non one click lift ads
    if (adv->lift_budget <= 0) {
        CDEBUG_LOG("one click lift plan:%lu lift_budget:%u skip.", adv->plan_id, adv->lift_budget);
        return false;
    }

    // one click lift is only valid for youxuan and danxuan
    if ((adv->ad_lib_src & BES_MINGSHI_DANXUAN == 0) && adv->ad_lib_src != 0) {
        CDEBUG_LOG("one click lift The current adv is not youxuan and danxuan, so one click lift cannot take effect "
        "user[%u] ideaid[%lu]  ad_lib_src[%u]", adv->user_id, adv->idea_id, adv->ad_lib_src);
        return false;
    }

    if (adv->bid_type == CPC_BID_TYPE) {
        CDEBUG_LOG("one click lift does not work for cpc ads"
        "user[%u] ideaid[%lu]", adv->user_id, adv->idea_id);
        return false;
    }

    struct tm _tm;
    time_t start_time = static_cast<time_t>(adv->lift_start_time);
    struct tm * lift_start_info = localtime_r(&start_time, &_tm);
    if (nullptr == lift_start_info) {
        return false;
    }
    uint32_t lift_start_day = lift_start_info->tm_wday; /* 0 represents Sunday */

    uint64_t now_time = td.feedas_cur_time;
    if (FLAGS_bda_test) {
        now_time = 1682913600;
        if (g_switches_on(one_click_lift_compatible_with_idea_approval)) {
            now_time = 1697015528; //2023-10-11 17:12:08
        }
    }
    struct tm _tmm;
    time_t timet_now = static_cast<time_t>(now_time);
    struct tm * now_timeinfo = localtime_r(&timet_now, &_tmm);
    if (now_timeinfo == nullptr) {
        return false;
    }
    uint32_t now_day = now_timeinfo->tm_wday;

    CDEBUG_LOG("one click lift plan:%lu now_time:%lu lift_start_time:%lu now_day:%u lift_start_day:%u", 
        adv->plan_id, now_time, adv->lift_start_time, now_day, lift_start_day);
    uint32_t one_click_lift_duration = PD()->global_params_conf->one_click_lift_duration();
    
    // When not the same day or more than 6 hours
    if (lift_start_day != now_day || (adv->lift_start_time + one_click_lift_duration < now_time)
        || now_time < adv->lift_start_time) {
        CDEBUG_LOG("one click lift plan:%lu now_time:%lu lift_start_time:%lu skip.", adv->plan_id,
                now_time, adv->lift_start_time);
        return false;
    }

    uint32_t lift_consume = 0;
    bool lift_budget_id_valid = false;
    uint32_t one_click_lift_budget_id = PD()->global_params_conf->one_click_lift_budget_id();
    for (const auto& adv_consume : adv->multi_id_consume_list) {
        if (adv_consume.budget_id == one_click_lift_budget_id) {
            lift_consume = adv_consume.plan_consume;
            lift_budget_id_valid = true;
            break;
        }
    }

    if (!lift_budget_id_valid) {
        CDEBUG_LOG("one click lift planid:%lu lift_budget_id_valid:%d", adv->plan_id, lift_budget_id_valid);
        return false;
    }

    // lift budget has been consumed
    if (lift_consume >= adv->lift_budget) {
        CDEBUG_LOG("one click lift plan:%lu lift_consume:%lu is greater than or equal to lift_budget:%lu", adv->plan_id, lift_consume, adv->lift_budget);
        return false;
    }

    adv->is_enter_one_click_lift = true;
    CDEBUG_LOG("one click lift plan:%lu is_enter_one_click_lift", adv->plan_id);
    return true;
}

char REALTIME_MT_COMP_PARAMS[] = "realtime_mt_comp_params";

#ifndef PRINT_MT_COMP_INFO
#define PRINT_MT_COMP_INFO(index) \
    CDEBUG_LOG("index[%u] timestamp[%u] eshow[%u] click[%u] bid[%llu] avg_bid[%.2f] ctr[%.2f] ctr_bias[%u]", \
            index, mt_comp_info[index].timestamp, \
            mt_comp_info[index].eshow, mt_comp_info[index].click, \
            mt_comp_info[index].bid, mt_comp_info[index].avg_bid, \
            mt_comp_info[index].ctr, mt_comp_info[index].ctr_bias)
#endif
int FeedProxyProcessModule::parse_mt_comp_response(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    const char* adclass = td.aspreq_data.chargelog[0].adclass;

    auto& mt_comp_info = td.realtime_mt_comp_meta;
    bool valid[MT_COMP_INDEX_CNT] = {false}; // 数据是否置信
    uint32_t fast_index = MT_COMP_REMOTE;

    uint32_t cur_time = static_cast<uint32_t>(time(nullptr));

    if (FLAGS_bda_test) {
        cur_time = PD()->global_params_conf->realtime_redis_virtual_time();
    }
    
    std::string redis_name = PD()->global_params_conf->realtime_control_redis_client_name();
    const RealtimeRedisMeta* log_conf = PD()->get_realtime_redis_conf(redis_name);

    CHECK_STAT(log_conf != nullptr, -1, "cannot find log_conf");
    uint32_t realtime_stream_delay_tolerant = log_conf->realtime_stream_delay_tolerant();
    uint32_t rts_stream_delay_tolerant = log_conf->rts_stream_delay_tolerant();

    if (mt_comp_info[MT_COMP_REMOTE].timestamp <= mt_comp_info[MT_COMP_LOCAL].timestamp) {
        // case1: 实时流延迟，当实时流慢于离线数据时，完全使用离线数据
        // 这里存在实时离线都有超长延迟的情况，这种情形下均采用相对较快的一条数据，不考虑时效性问题
        td.realtime_mt_comp_strategy_id = SINGLE_SOURCE_REMOTE_SLOW_THAN_LOCAL;
        fast_index = MT_COMP_LOCAL;
        CDEBUG_LOG("case1: time remote[%u] local[%u]", 
                    mt_comp_info[MT_COMP_REMOTE].timestamp, mt_comp_info[MT_COMP_LOCAL].timestamp);
    } else if (mt_comp_info[MT_COMP_REMOTE].timestamp + realtime_stream_delay_tolerant <= cur_time) {
        // case2: 实时流延迟，但快于离线，完全使用实时数据
        td.realtime_mt_comp_strategy_id = SINGLE_SOURCE_REMOTE_DELAY;
        CDEBUG_LOG("case2: time remote[%u] tolerant[%u] cur[%u]", 
                    mt_comp_info[MT_COMP_REMOTE].timestamp, realtime_stream_delay_tolerant, cur_time);
    } else if (mt_comp_info[MT_COMP_REMOTE].timestamp > mt_comp_info[MT_COMP_LOCAL].timestamp + rts_stream_delay_tolerant) {
        // case3: 离线流延迟，当实时流比离线数据快很多时，完全使用实时数据
        td.realtime_mt_comp_strategy_id = SINGLE_SOURCE_LOCAL_DELAY;
        CDEBUG_LOG("case3: time remote[%u] local[%u] tolerant[%u]", 
                    mt_comp_info[MT_COMP_REMOTE].timestamp, mt_comp_info[MT_COMP_LOCAL].timestamp, rts_stream_delay_tolerant);
    } else {
        // case4: 实时流早于离线流，且延迟均在可接受的延迟区间内
        uint32_t remote_day = (mt_comp_info[MT_COMP_REMOTE].timestamp + UTC_BJ_FIX) / ONE_DAY_SECONDS;
        uint32_t local_day = (mt_comp_info[MT_COMP_LOCAL].timestamp + UTC_BJ_FIX) / ONE_DAY_SECONDS;
        if (remote_day > local_day) {
            // case4.1 跨天的情况，完全使用实时数据
            td.realtime_mt_comp_strategy_id = SINGLE_SOURCE_DATE_DIFF;
            CDEBUG_LOG("case4.1: time remote[%u] local[%u]", remote_day, local_day);
        } else if (mt_comp_info[MT_COMP_REMOTE].eshow < mt_comp_info[MT_COMP_LOCAL].eshow 
                || mt_comp_info[MT_COMP_REMOTE].click < mt_comp_info[MT_COMP_LOCAL].click
                || mt_comp_info[MT_COMP_REMOTE].bid < mt_comp_info[MT_COMP_LOCAL].bid) {
            // case4.2 数据的序不符合预期，完全使用离线数据
            td.realtime_mt_comp_strategy_id = SINGLE_SOURCE_ERROR_RANK;
            fast_index = MT_COMP_LOCAL;
            CDEBUG_LOG("case4.2: check valid fail");
        } else {
            // case4.3 数据时序正确
            td.realtime_mt_comp_strategy_id = MULTI_SOURCE_NORMAL;
            CDEBUG_LOG("case4.3: double source strategy");
        }
    }

    if (td.realtime_mt_comp_strategy_id < SINGLE_SOURCE_BASE) {
        CDEBUG_LOG("exit strategy[%u]", td.realtime_mt_comp_strategy_id);
        return 0;
    }

    if (td.realtime_mt_comp_strategy_id >= MULTI_SOURCE_BASE) {
        mt_comp_info[MT_COMP_DELTA].eshow = mt_comp_info[MT_COMP_REMOTE].eshow - mt_comp_info[MT_COMP_LOCAL].eshow;
        mt_comp_info[MT_COMP_DELTA].click = mt_comp_info[MT_COMP_REMOTE].click - mt_comp_info[MT_COMP_LOCAL].click;
        mt_comp_info[MT_COMP_DELTA].bid = mt_comp_info[MT_COMP_REMOTE].bid - mt_comp_info[MT_COMP_LOCAL].bid;
    }

    uint32_t eshow_thr = log_conf->eshow_thr(); // 曝光置信门槛
    uint32_t click_thr = log_conf->click_thr(); // 点击置信门槛

    for (uint32_t i = 0; i < MT_COMP_INDEX_CNT; i++) {
        // 这里用大于，保证均大于0
        if (mt_comp_info[i].eshow > eshow_thr && mt_comp_info[i].click > click_thr) {
            valid[i] = true;
            mt_comp_info[i].calc_ctr(td.realtime_mt_comp_ectr);
            mt_comp_info[i].calc_bid();
        }
        PRINT_MT_COMP_INFO(i);
    }

    if (td.realtime_mt_comp_strategy_id < MULTI_SOURCE_BASE) {
        // 使用单一数据源，数据量级不置信时，直接return
        if (!valid[fast_index]) { 
            td.realtime_mt_comp_strategy_id = EXIT_BY_SINGLE_SOURCE_INVALID;
            CDEBUG_LOG("check fast data invalid");
        }
    } else {
        // case4.4 使用实时+离线两份数据源，如果有差分数据不置信，退化至单一数据源；如果均不置信，return
        if (!valid[MT_COMP_DELTA]) {
            if (valid[MT_COMP_REMOTE]) {
                td.realtime_mt_comp_strategy_id = SINGLE_SOURCE_FALLBACK_FROM_MULTI_SOURCE;
                CDEBUG_LOG("case4.4: invalid delta data, fallback");
            } else {
                td.realtime_mt_comp_strategy_id = EXIT_BY_MULTI_SOURCE_INVALID;
                return 0;
            }
        }
    }

    if (td.realtime_mt_comp_strategy_id < SINGLE_SOURCE_BASE) {
        CDEBUG_LOG("exit strategy[%u]", td.realtime_mt_comp_strategy_id);
        return 0;
    }

    std::tuple<const char*> keys[] = {
        {tu},
        {app_sid},
        {adclass},
        {"*"},
    };
    
    const feed::feedas::new_dict::z::RealtimeMtCompParams::V* params_ptr = nullptr; // 分段函数
    if (!RealtimeMtCompParams::seek_any(keys, [&params_ptr](const auto* item) {
                params_ptr = item;
                return true;
            })) {
        return 0;
    }

    uint32_t weight_left = 0; // 实时偏差分桶，用于确定bagging权重
    uint32_t day_func_left = 0; // 实时偏差分桶，用于确定cali系数
    uint32_t hour_func_left = 0; // 差分偏差分桶，用于确定cali系数

    double day_bid = mt_comp_info[fast_index].avg_bid;
    double hour_bid = mt_comp_info[MT_COMP_DELTA].avg_bid;
    double base_bid = day_bid;
    if (day_bid <= 0 || hour_bid < 0) {
        td.realtime_mt_comp_strategy_id = EXIT_BY_BID_INVALID;
        return 0;
    }

    double final_bid = 0;
    static constexpr uint32_t MAX_BUK_SIZE = 50;

    // 实时的偏差分桶
    BINARY_SEARCH_PROTOBUF(day_func_left, MAX_BUK_SIZE, 
            params_ptr->func_params, params_ptr->func_params_size(), bias_sup, mt_comp_info[fast_index].ctr_bias);

    if (day_func_left-- == 0) {
        td.realtime_mt_comp_strategy_id = EXIT_BY_DAY_RATIO_BUK_INVALID;
        return 0;
    }

    if (td.realtime_mt_comp_strategy_id < MULTI_SOURCE_BASE) {
        // 单一数据源: final_bid = day_ratio * day_avg_bid
        final_bid = params_ptr->func_params(day_func_left).ratio() * day_bid;
        CDEBUG_LOG("strategy[%u] day bid[%.2f] ratio[%.2f] -> final_bid[%.2f]",
                    td.realtime_mt_comp_strategy_id, day_bid, params_ptr->func_params(day_func_left).ratio(), final_bid);
    } else {
        // 多数据源时，以实时数据为基准进行调整
        base_bid = hour_bid;
        // 多数据源: final_bid = day_weight * day_ratio * day_avg_bid + hour_weight * hour_ratio * hour_avg_bid
        BINARY_SEARCH_PROTOBUF(weight_left, MAX_BUK_SIZE, 
                params_ptr->weight_params, params_ptr->weight_params_size(), bias_sup, mt_comp_info[fast_index].ctr_bias);
        BINARY_SEARCH_PROTOBUF(hour_func_left, MAX_BUK_SIZE, 
                params_ptr->func_params, params_ptr->func_params_size(), bias_sup, mt_comp_info[MT_COMP_DELTA].ctr_bias);

        if (hour_func_left-- == 0) {
            td.realtime_mt_comp_strategy_id = EXIT_BY_HOUR_RATIO_BUK_INVALID;
            return 0;
        }
        if (weight_left-- == 0) {
            td.realtime_mt_comp_strategy_id = EXIT_BY_WEIGHT_BUK_INVALID;
            return 0;
        }

        final_bid = 
                params_ptr->weight_params(weight_left).day_weight() * params_ptr->func_params(day_func_left).ratio() * day_bid + 
                params_ptr->weight_params(weight_left).hour_weight() * params_ptr->func_params(hour_func_left).ratio() * hour_bid;
        
        CDEBUG_LOG("strategy[%u] day bid[%.2f] weight[%.2f] ratio[%.2f] & "
                        " hour bid[%.2f] weight[%.2f] ratio[%.2f] -> final_bid[%.2f]",
                    td.realtime_mt_comp_strategy_id, 
                    day_bid, params_ptr->weight_params(weight_left).day_weight(), params_ptr->func_params(day_func_left).ratio(),
                    hour_bid, params_ptr->weight_params(weight_left).hour_weight(), params_ptr->func_params(hour_func_left).ratio(),
                    final_bid);
    }

    double max_bid = base_bid * params_ptr->ratio_max();
    double min_bid = base_bid * params_ptr->ratio_min();

    if (td.realtime_mt_comp_strategy_id < MULTI_SOURCE_BASE) {
        uint32_t double_stream_delay_tolerant = log_conf->double_stream_delay_tolerant();
        uint32_t fast_timestamp = mt_comp_info[fast_index].timestamp;
        if (fast_timestamp + double_stream_delay_tolerant <= cur_time) {
            /* 
            当离线流和实时流均发生延迟的时候，一方面，通过离线监控保证相关的报警，
            一方面，退化线上的探量策略，只允许生效打折策略，避免数据延迟导致媒体ctr过门槛后继续上探，
            这种属于极端情况，因而不设置突破逻辑
            */
            min_bid = base_bid;
        }
    }
    
    final_bid = std::min(std::max(final_bid, min_bid), max_bid);
    td.realtime_mt_comp_bid = std::ceil(final_bid);
    CDEBUG_LOG("final bid: %.2f", final_bid);

    CDEBUG_LOG("sbox end RESULT ");

    return 0;
}

int FeedProxyProcessModule::parse_pa_program_idea(const GeneralTransInfo& general_trans_info, advt_data_t *const p_adv) {
    if (p_adv == nullptr) {
        CWARNING_LOG("p_adv is null");
        return -1;
    }
    for (uint32_t idx = 0; 
         idx < general_trans_info.pa_general_trans_info().pa_program_info().element_items_size();
         idx++) {
        const feed::PaProgramElementResItem element = general_trans_info.pa_general_trans_info().
            pa_program_info().element_items(idx);
        feed::ProgramElementResItem program_info;
        program_info.set_element_id(element.element_id());
        program_info.set_element_sign(element.element_sign());
        program_info.set_etype(element.etype());
        for (uint32_t i = 0; i < element.content_size(); i++) {
            program_info.add_content(element.content(i));
        }
        for (uint32_t j = 0; j < element.pics_sign_size(); j++) {
            program_info.add_pics_sign(element.pics_sign(j));
        }
        for (uint32_t k = 0; k < element.pic_csid_size(); k++) {
            program_info.add_pic_csid(element.pic_csid(k));
        }

        p_adv->ori_pa_program_list.push_back(program_info);
    }
    CDEBUG_LOG("pa program idea element size:%d, idea_id:%lu", 
                     p_adv->ori_pa_program_list.size(), p_adv->idea_id);

    // pabs/pacombs 向 feedas 传递的 pa_program_meta 信息
    if (g_switches_on(pa_enable_program_idea_refactor)) {
        feed::PaProgramMeta pp_meta = general_trans_info.pa_general_trans_info().pa_program_meta();
        p_adv->pa_program_meta.comm_pa_program_picture_type = pp_meta.comm_pa_program_picture_type();
        p_adv->pa_program_meta.comm_all_merge_title_content = pp_meta.comm_all_merge_title_content();
        p_adv->pa_program_meta.prod_single_pic_content = pp_meta.prod_single_pic_content();
        p_adv->pa_program_meta.prod_large_pic_content = pp_meta.prod_large_pic_content();
        p_adv->pa_program_meta.prod_triple_pic_content = pp_meta.prod_triple_pic_content();
        p_adv->pa_program_meta.prod_video_h_content = pp_meta.prod_video_h_content();
        p_adv->pa_program_meta.prod_video_v_content = pp_meta.prod_video_v_content();
        // 构造标题替换信息
        const char* all_merge_content = pp_meta.comm_all_merge_title_content().c_str();
        if (pa_get_all_merge_title(
                    all_merge_content, p_adv->pa_program_meta.all_merge_title_content_map) != 0) {
            CWARNING_LOG("pa_get_all_merge_title failed");
            return -1;
        }
        CDEBUG_LOG("pa program meta pass succ for ideaid[%lu], pic_type[%lu], m_title[%s]",
                p_adv->idea_id, p_adv->pa_program_meta.comm_pa_program_picture_type,
                p_adv->pa_program_meta.comm_all_merge_title_content.c_str());
    }

    return 0;
}

inline int FeedProxyProcessModule::pa_get_all_merge_title(
        std::string const& content,
        std::unordered_map<uint64_t, std::string>& all_merge_title_content_map) {
    if (content == "") {
        return 0;
    }
    // 解析 replace_content_sign::content##replace_content_sign::content 字符串
    // 1.先用 ## 分割成一个个 replace_content_sign::content
    // 2.再用 :: 分割每一个 replace_content_sign::content，构成 <replace_content_sign, content>
    // 3.将<replace_content_sign, content> 存入all_merge_title_content_map 中
    // 注意，这里replace_content_sign, content 是成对出现的
    // 此外 分隔符 ## 以及 :: 都是和 IdeaPortalUDF.h 里一致的
    const char* content_sep = "##";
    const char* content_info_sep = "::";
    try {
        std::vector<std::string> all_merge_title_info_list;
        multichar_split(content, content_sep, &all_merge_title_info_list);
        for (int i = 0; i < all_merge_title_info_list.size(); ++i) {
            std::vector<std::string> title_info;
            multichar_split(all_merge_title_info_list[i], content_info_sep, &title_info);
            if (title_info.size() != 2) {
                //格式不匹配，跳过
                continue;
            }
            uint64_t replace_content_sign = boost::lexical_cast<uint64_t>(title_info[0]);
            all_merge_title_content_map.insert(std::make_pair(replace_content_sign, title_info[1]));
            CDEBUG_LOG("insert title_map, key[%llu], value[%s]", replace_content_sign, title_info[1].c_str());
        }
    } catch (std::exception& exp) {
        CFATAL_LOG("parse_element_merge_title exception[%s] been caught", exp.what());
        return -1;
    } catch (...) {
        CFATAL_LOG("parse_element_merge_title unknown exception");
        return -1;
    }
    return 0;
}

int FeedProxyProcessModule::parse_pa_info(
        im::remix::QueryContext* q_ctx,
        const feed::feedproxy::PaStoreResInfo& pastore_info, advt_data_t *const p_adv) {
    if (p_adv == NULL) {
        CFATAL_LOG("pastore_info or p_adv is NULL!");
        return -1;
    }

    p_adv->trigger_channel = pastore_info.trigger_channel();
    p_adv->pricing_model = pastore_info.pricing_model();
    p_adv->is_feedas_ocpc = pastore_info.is_feedas_ocpc();
    p_adv->is_conf_ocpc = pastore_info.is_conf_ocpc();

    const feed::feedproxy::PaIdeaResInfo& pa_idea_info = pastore_info.pa_idea_info();
    const feed::feedproxy::PaBsResInfo& pa_bs_info = pastore_info.pa_bs_info();

    // parse pa_idea_info
    if (pa_idea_info.product_info_size() != p_adv->product_list.size()) {
        CWARNING_LOG("mismatch product info size[%d] and product list size[%d]",
                pa_idea_info.product_info_size(), p_adv->product_list.size());
        return -1;
    }
    p_adv->pa_idea_info.product_info.resize(pa_idea_info.product_info_size());
    for (uint32_t pidx; pidx < pa_idea_info.product_info_size()
            && pidx < p_adv->pa_idea_info.product_info.size(); ++pidx) {
        pa_product_info_t& product = p_adv->pa_idea_info.product_info[pidx];
        product.third_category_sign = 
            pa_idea_info.product_info(pidx).third_category_sign();
    }

    p_adv->pa_idea_info.min_product_num = pa_idea_info.min_product_num();
    p_adv->pa_idea_info.max_product_num = pa_idea_info.max_product_num();
    p_adv->pa_idea_info.alter_image = pa_idea_info.alter_image();

    if (g_switches_on(pa_enable_huitu_index_list)) {
        size_t huitu_index_list_size = pa_idea_info.huitu_index_list_size();
        p_adv->pa_idea_info.huitu_index_list.resize(huitu_index_list_size);
        for (uint32_t huitu_idx = 0;huitu_idx < huitu_index_list_size; ++huitu_idx) {
            const feed::HuituIndex& huitu_index = pa_idea_info.huitu_index_list(huitu_idx);
            pa_huitu_index_t& adv_huitu_index = p_adv->pa_idea_info.huitu_index_list[huitu_idx];
            if (parse_pa_huitu_index(huitu_index, adv_huitu_index) != 0) {
                CWARNING_LOG("failed to parse huitu index, huitu_index_idx[%d]", huitu_idx);
                continue;
            }
        }
    }

    if (g_switches_on(pa_enable_huitu_ic_tpl_refactor)) {
        // 查询本地词表, 插入抠图慧图模板
        if (0 != append_huitu_ic_tpl(q_ctx, p_adv)) {
            CWARNING_LOG("append_huitu_ic_tpl failed, ideaid[%llu]", p_adv->idea_id);
            return -1;
        }
    } else {
        // BS 实际没有传递慧图抠图模板, 所以以下逻辑实际无效果
        size_t huitu_ic_tpl_list_size = pa_idea_info.huitu_ic_tpl_list_size();
        p_adv->pa_idea_info.huitu_ic_tpl_list.resize(huitu_ic_tpl_list_size);
        for (uint32_t huitu_idx = 0;
                huitu_idx < huitu_ic_tpl_list_size; ++huitu_idx) {
            const feed::HuituIndex& huitu_ic_tpl =
                pa_idea_info.huitu_ic_tpl_list(huitu_idx);
            pa_huitu_index_t& adv_huitu_ic_tpl =
                p_adv->pa_idea_info.huitu_ic_tpl_list[huitu_idx];

            if (parse_pa_huitu_index(huitu_ic_tpl, adv_huitu_ic_tpl) != 0) {
                CWARNING_LOG("failed to parse huitu index, huitu_index_idx[%d]", huitu_idx);
                continue;
            }
        }
    }

    if (pa_idea_info.has_final_huitu_index()) {
        parse_pa_huitu_index(pa_idea_info.final_huitu_index(), 
                p_adv->pa_idea_info.final_huitu_index);
    }

    p_adv->pa_idea_info.image_type = pa_idea_info.image_type();
    if (pa_idea_info.has_zhitou_url()) {
        p_adv->pa_idea_info.zhitou_url = pa_idea_info.zhitou_url();
    }

    parse_pa_image_pkg(pa_idea_info.final_image_pkg(),
            p_adv->pa_idea_info.final_image_pkg);

    p_adv->pa_idea_info.is_sec_kill = pa_idea_info.is_sec_kill();

    p_adv->pa_idea_info.prog_convert_mt_id = 
        pa_idea_info.prog_convert_mt_id();
    p_adv->pa_idea_info.prog_convert_ori_mt_id = 
        pa_idea_info.prog_convert_ori_mt_id();
    p_adv->pa_idea_info.storelive_convert_mt_id =
        pa_idea_info.storelive_convert_mt_id();

    // parse pa_bs_info
    p_adv->pa_bs_info.trigger_feature = pa_bs_info.trigger_feature();
    p_adv->pa_bs_info.use_dync_title = pa_bs_info.use_dync_title();
    p_adv->pa_bs_info.rewrite_type = pa_bs_info.rewrite_type();
    p_adv->pa_bs_info.rewrite_value = pa_bs_info.rewrite_value();
    
    p_adv->pa_bs_info.extend_fields = pa_bs_info.extend_fields();

    p_adv->pa_bs_info.is_vvth_v2_adv = pa_bs_info.is_vvth_v2_adv();

    return 0;
}

int FeedProxyProcessModule::parse_pa_info(
        im::remix::QueryContext* q_ctx,
        const bes::proxy::AdvData* adv_item, advt_data_t *const p_adv) {
    if (p_adv == NULL) {
        CFATAL_LOG("pastore_info or p_adv is NULL!");
        return -1;
    }

    p_adv->trigger_channel = adv_item->trigger_channel;
    p_adv->pricing_model = adv_item->pricing_model;
    //p_adv->is_feedas_ocpc = adv_item->is_feedas_ocpc;
    //p_adv->is_conf_ocpc = adv_item->is_conf_ocpc;

    p_adv->pa_idea_info.product_info.resize(adv_item->rank_product_info_list.size());
    for (auto &product : adv_item->rank_product_info_list) {
        pa_product_info_t pa_product_info;
        pa_product_info.third_category_sign = product.pds_product.third_category_sign();
        p_adv->pa_idea_info.product_info.emplace_back(pa_product_info);
    }

    // parse pa_idea_info
    if (p_adv->pa_idea_info.product_info.size() != p_adv->product_list.size()) {
        CWARNING_LOG("mismatch product info size[%d] and product list size[%d]",
                p_adv->pa_idea_info.product_info.size(), p_adv->product_list.size());
        return -1;
    }

    p_adv->pa_idea_info.min_product_num = adv_item->idea_min_product_num;
    p_adv->pa_idea_info.max_product_num = adv_item->idea_max_product_num;

    if (g_switches_on(pa_enable_huitu_index_list) && g_besproxy_switches_on(pa_trans_huitu_index)) {
        size_t huitu_index_list_size = adv_item->huitu_index_list.size();
        p_adv->pa_idea_info.huitu_index_list.resize(huitu_index_list_size);
        for (uint32_t huitu_idx = 0;huitu_idx < huitu_index_list_size; ++huitu_idx) {
            if (parse_pa_huitu_index(adv_item->huitu_index_list[huitu_idx], p_adv->pa_idea_info.huitu_index_list[huitu_idx]) != 0) {
                CWARNING_LOG("failed to parse huitu index, huitu_index_idx[%d]", huitu_idx);
                continue;
            }
        }
    }

    if (g_switches_on(pa_enable_huitu_ic_tpl_refactor)) {
        // 查询本地词表, 插入抠图慧图模板
        if (0 != append_huitu_ic_tpl(q_ctx, p_adv)) {
            CWARNING_LOG("append_huitu_ic_tpl failed, ideaid[%llu]", p_adv->idea_id);
            return -1;
        }
    } else {
        // BS 实际没有传递慧图抠图模板, 所以以下逻辑实际无效果
        size_t huitu_ic_tpl_list_size = adv_item->huitu_ic_tpl_list.size();
        p_adv->pa_idea_info.huitu_ic_tpl_list.resize(huitu_ic_tpl_list_size);
        for (uint32_t huitu_idx = 0; huitu_idx < huitu_ic_tpl_list_size; ++huitu_idx) {
            if (parse_pa_huitu_index(adv_item->huitu_ic_tpl_list[huitu_idx],
                                     p_adv->pa_idea_info.huitu_ic_tpl_list[huitu_idx]) != 0) {
                CWARNING_LOG("failed to parse huitu index, huitu_index_idx[%d]", huitu_idx);
                continue;
            }
        }
    }

    parse_pa_huitu_index(adv_item->final_huitu_index, 
            p_adv->pa_idea_info.final_huitu_index);

    p_adv->pa_idea_info.image_type = adv_item->image_type;
    ///p_adv->pa_idea_info.zhitou_url = adv_item->zhitou_url; //bs 侧未填充

    parse_pa_image_pkg(adv_item->final_image_pkg, p_adv->pa_idea_info.final_image_pkg);

    p_adv->pa_idea_info.is_sec_kill = adv_item->is_sec_kill;

    p_adv->pa_idea_info.prog_convert_mt_id = adv_item->prog_convert_mt_id;
    p_adv->pa_idea_info.prog_convert_ori_mt_id = adv_item->prog_convert_ori_mt_id;
    p_adv->pa_idea_info.storelive_convert_mt_id = adv_item->storelive_convert_mt_id;

    // parse pa_bs_info
    p_adv->pa_bs_info.trigger_feature.Swap(&adv_item->trigger_feature);
    p_adv->pa_bs_info.use_dync_title = adv_item->use_dync_title;
    p_adv->pa_bs_info.rewrite_type = adv_item->rewrite_type;
    p_adv->pa_bs_info.rewrite_value = adv_item->rewrite_value;
    p_adv->pa_bs_info.extend_fields = adv_item->extend_fields;
    p_adv->pa_bs_info.is_vvth_v2_adv = adv_item->is_vvth_v2_adv;

    return 0;
}

int FeedProxyProcessModule::append_huitu_ic_tpl(im::remix::QueryContext* q_ctx, advt_data_t *p_adv) {
    // 查询本地词表, 插入抠图慧图模板

    // 只针对单品大图MT类 生效
    if (!(p_adv->pa_mt_id == MT_1_1_LARGE
                || p_adv->pa_mt_id == MT_1_1_IOS_DOWNLOAD
                || p_adv->pa_mt_id == MT_1_1_LARGE_ANDROID_DOWNLOAD)) {
        CDEBUG_LOG("idea[%llu] is NOT large_pic_mt, skip append_huitu_ic_tpl", p_adv->idea_id);
        return 0;
    }

    uint32_t dict_version = PD()->pa_prod_opt_info_conf->huitu_ic_tpl_dict_version();
    const feed::feedas::new_dict::z::PaHuituIcTplDict::V* res_ptr = NULL;
    if ((res_ptr = PaHuituIcTplDict::seek(dict_version, p_adv->idea_id)) == NULL) {
        CDEBUG_LOG("idea[%llu] do not have huitu_ic_tpls", p_adv->idea_id);
        return 0;
    }

    size_t tpl_size = res_ptr->huitu_ic_tpls_size();
    p_adv->pa_idea_info.huitu_ic_tpl_list.resize(tpl_size);
    // 来自词表的慧图抠图模板, 固定huitu_list为1
    static const int DICT_HUITU_LIST_SIZE = 1;
    //
    for (uint32_t huitu_idx = 0; huitu_idx < tpl_size ; ++huitu_idx) {

        const feed::feedas::new_dict::z::HuituIcTpl& dict_huitu_ic_tpl = res_ptr->huitu_ic_tpls(huitu_idx);
        pa_huitu_index_t& adv_huitu_ic_tpl = p_adv->pa_idea_info.huitu_ic_tpl_list[huitu_idx];

        adv_huitu_ic_tpl.huitu_id = dict_huitu_ic_tpl.huitu_id();
        adv_huitu_ic_tpl.huitu_version = dict_huitu_ic_tpl.huitu_version();

        CDEBUG_LOG("idea[%llu] append huitu_ic_tpl, huitu_id[%llu], huitu_version[%llu]",
                p_adv->idea_id, adv_huitu_ic_tpl.huitu_id, adv_huitu_ic_tpl.huitu_version);

        adv_huitu_ic_tpl.huitu_list.resize(DICT_HUITU_LIST_SIZE);
        pa_huitu_t& adv_huitu = adv_huitu_ic_tpl.huitu_list[0];
        adv_huitu_ic_tpl.selected_huitu = 0;

        adv_huitu.product_count = dict_huitu_ic_tpl.product_count();
        adv_huitu.requirement = dict_huitu_ic_tpl.requirement().c_str();

        size_t img_url_size = dict_huitu_ic_tpl.img_urls_size();
        adv_huitu.img_url_vec.resize(img_url_size);
        for (uint32_t img_url_idx = 0; img_url_idx < img_url_size; ++img_url_idx) {
            adv_huitu.img_url_vec[img_url_idx].type = feed::IdeaFieldType::IMAGE;
            STRING_POOL_RETURN(q_ctx, p_img_key, SMALL_STR_LEN, "%s_%d", IDEA_IMAGE_KEY, img_url_idx + 1);
            adv_huitu.img_url_vec[img_url_idx].key = p_img_key;
            adv_huitu.img_url_vec[img_url_idx].value = dict_huitu_ic_tpl.img_urls(img_url_idx).c_str();

            CDEBUG_LOG("idea[%llu] append huitu_ic_tpl key[%s], img_url[%s]",
                    p_adv->idea_id, p_img_key, adv_huitu.img_url_vec[img_url_idx].value.c_str());
        }

    }
    return 0;
}


int FeedProxyProcessModule::parse_store_info(
        const feed::feedproxy::PaStoreResInfo& pastore_info, advt_data_t *const p_adv) {
    if (p_adv == NULL) {
        CFATAL_LOG("pastore_info or p_adv is NULL!");
        return -1;
    }

    const feed::feedproxy::StoreIdeaResInfo& store_idea_info = pastore_info.store_idea_info();
    size_t store_size = store_idea_info.store_info_size();
    p_adv->store_idea_info.store_info.reserve(store_size);
    p_adv->product_list.clear();
    for (const auto & info : store_idea_info.store_info()) {
        p_adv->product_list.emplace_back(info.store_id());
        p_adv->store_page_list.emplace_back(info.page_id());
        p_adv->store_idea_info.store_info.emplace_back(info);
    }

    return 0;
}

int FeedProxyProcessModule::parse_store_info(
        const bes::proxy::AdvData* adv_item, advt_data_t *const p_adv) {

    if (p_adv == NULL) {
        CFATAL_LOG("pastore_info or p_adv is NULL!");
        return -1;
    }

    p_adv->store_idea_info.store_info.reserve(adv_item->stores.size());
    p_adv->product_list.clear();
    for (const auto & info : adv_item->stores) {
        p_adv->product_list.emplace_back(info.store_id());
        p_adv->store_page_list.emplace_back(info.page_id());
        p_adv->store_idea_info.store_info.emplace_back(info);
    }

    return 0;
}

int FeedProxyProcessModule::parse_pa_huitu_index(
        const feed::HuituIndex& trans_huitu_index, 
        pa_huitu_index_t& adv_huitu_index) {
    adv_huitu_index.is_valid = trans_huitu_index.is_valid();
    adv_huitu_index.huitu_id = trans_huitu_index.huitu_id();
    adv_huitu_index.huitu_version = trans_huitu_index.huitu_version();
    adv_huitu_index.schema_id = trans_huitu_index.schema_id();
    adv_huitu_index.group_id = trans_huitu_index.group_id();
    adv_huitu_index.weight = trans_huitu_index.weight();
    adv_huitu_index.height = trans_huitu_index.height();
    adv_huitu_index.width = trans_huitu_index.width();
    adv_huitu_index.mt_list.resize(trans_huitu_index.mt_list_size());
    for (uint32_t mt_list_idx = 0; 
            mt_list_idx < trans_huitu_index.mt_list_size(); ++mt_list_idx) {
        adv_huitu_index.mt_list[mt_list_idx] = trans_huitu_index.mt_list(mt_list_idx);
    }
    adv_huitu_index.aspect_ratio_normalization = trans_huitu_index.aspect_ratio_normalization();

    adv_huitu_index.huitu_list.resize(trans_huitu_index.huitu_list_size());
    for (uint32_t huitu_lst_idx = 0; 
            huitu_lst_idx < trans_huitu_index.huitu_list_size(); ++huitu_lst_idx) {
        const feed::Huitu& trans_huitu = 
            trans_huitu_index.huitu_list(huitu_lst_idx);
        pa_huitu_t& adv_huitu = adv_huitu_index.huitu_list[huitu_lst_idx];
        if (parse_pa_huitu(trans_huitu, adv_huitu) != 0) {
            CWARNING_LOG("failed to parse huitu, huitu_list_idx[%d]", huitu_lst_idx);
            continue;
        }
    }
    
    adv_huitu_index.selected_huitu = trans_huitu_index.selected_huitu();

    return 0;
}

int FeedProxyProcessModule::parse_pa_huitu(
        const feed::Huitu& trans_huitu, pa_huitu_t& adv_huitu) {
    adv_huitu.trade_id = trans_huitu.trade_id();
    adv_huitu.group_id = trans_huitu.group_id();
    adv_huitu.product_count = trans_huitu.product_count();

    adv_huitu.config_index = trans_huitu.config_index();
    adv_huitu.img_url_vec.resize(trans_huitu.img_url_vec_size());
    for (uint32_t img_url_idx = 0; 
        img_url_idx < trans_huitu.img_url_vec_size(); ++img_url_idx) {
        adv_huitu.img_url_vec[img_url_idx].type = 
            trans_huitu.img_url_vec(img_url_idx).type();
        adv_huitu.img_url_vec[img_url_idx].key = 
            trans_huitu.img_url_vec(img_url_idx).key();
        adv_huitu.img_url_vec[img_url_idx].value = 
            trans_huitu.img_url_vec(img_url_idx).value();
    }

    adv_huitu.requirement = trans_huitu.requirement();
    adv_huitu.extend_fields = trans_huitu.extend_fields();

    adv_huitu.schema_list.resize(trans_huitu.schema_list_size());
    for (uint32_t schema_idx = 0; schema_idx < trans_huitu.schema_list_size(); ++schema_idx) {
        const feed::HuituSchema& trans_schema = 
            trans_huitu.schema_list(schema_idx);
        pa_schema_t& adv_schema = adv_huitu.schema_list[schema_idx];
        adv_schema.schema_id = trans_schema.schema_id();
        adv_schema.sub_schema_list.resize(trans_schema.sub_schema_list_size());
        for (uint32_t sub_schema_idx = 0; 
                sub_schema_idx < trans_schema.sub_schema_list_size(); ++sub_schema_idx) {
            adv_schema.sub_schema_list[sub_schema_idx].huitu_id = 
                trans_schema.sub_schema_list(sub_schema_idx).huitu_id();
            adv_schema.sub_schema_list[sub_schema_idx].huitu_version = 
                trans_schema.sub_schema_list(sub_schema_idx).huitu_version();
            adv_schema.sub_schema_list[sub_schema_idx].weight = 
                trans_schema.sub_schema_list(sub_schema_idx).weight();
            adv_schema.sub_schema_list[sub_schema_idx].width = 
                trans_schema.sub_schema_list(sub_schema_idx).width();
            adv_schema.sub_schema_list[sub_schema_idx].height = 
                trans_schema.sub_schema_list(sub_schema_idx).height();
        }
    }

    adv_huitu.mt_list.resize(trans_huitu.mt_list_size());
    for (uint32_t mt_idx = 0; mt_idx < trans_huitu.mt_list_size(); ++mt_idx) {
        adv_huitu.mt_list[mt_idx] = trans_huitu.mt_list(mt_idx);
    }

    return 0;
}

int FeedProxyProcessModule::parse_pa_image_pkg(
        const feed::ImagePkg& trans_image_pkg, 
        pa_image_pkg_t& adv_image_pkg) {
    adv_image_pkg.sign = trans_image_pkg.sign();
    adv_image_pkg.weight = trans_image_pkg.weight();

    adv_image_pkg.img_list.resize(trans_image_pkg.img_list_size());
    for (uint32_t img_idx = 0; img_idx < trans_image_pkg.img_list_size(); ++img_idx) {
        pa_idea_field_t& adv_idea_field = adv_image_pkg.img_list[img_idx];
        const feed::IdeaField& trans_idea_field = 
            trans_image_pkg.img_list(img_idx);
        adv_idea_field.type = trans_idea_field.type();
        adv_idea_field.key = trans_idea_field.key();
        adv_idea_field.value = trans_idea_field.value();
    }

    return 0;
}

void FeedProxyProcessModule::parse_ue_filt_info(ThreadData& td,  
        const feed::feedproxy::ShituInfo& shitu_info) {
    CDEBUG_LOG("Parsing FeedProxyResponse-ShituInfo-UeFiltInfo...");
    if (shitu_info.has_ue_filt_info()) {
        const feed::feedproxy::UeFiltInfo& ue_filt_info = shitu_info.ue_filt_info();
        CDEBUG_LOG("ue_filt_info get [%s]", ue_filt_info.ShortDebugString().c_str());
        for (size_t i = 0; i < ue_filt_info.ue_entity_filt_list_size(); ++i) {
            td.ue_filt_entity_list.emplace_back(ue_filt_info.ue_entity_filt_list(i));
        }
        for (size_t i = 0; i < ue_filt_info.ue_trade_filt_list_size(); ++i) {
            td.ue_filt_trade_list.emplace_back(ue_filt_info.ue_trade_filt_list(i));
        }
        CDEBUG_LOG("after parsing ue_filt_info [%lu|%lu|%u|%u]", 
                td.ue_filt_entity_list.size(),
                td.ue_filt_trade_list.size(),
                ue_filt_info.ue_entity_filt_list_size(),
                ue_filt_info.ue_trade_filt_list_size());
    }
    
}

void FeedProxyProcessModule::parse_richq_shitu_info(im::remix::QueryContext* q_ctx, feed::feedproxy::RichqShituInfo richq_shitu_info) {
    CDEBUG_LOG("parse richq_shitu_info");
    ThreadData& td = TD(q_ctx);

    if (richq_shitu_info.union_set_ave_cpm_size() > 0
        && richq_shitu_info.union_set_cpm_var_size() > 0
        && richq_shitu_info.union_set_trade1_size() > 0
        && richq_shitu_info.union_set_size_size() > 0
        && richq_shitu_info.random_action_idx_size() > 0) {

        for (uint32_t i = 0; i < richq_shitu_info.union_set_ave_cpm_size()
                          && i < richq_shitu_info.union_set_cpm_var_size()
                          && i < richq_shitu_info.union_set_trade1_size() 
                          && i < richq_shitu_info.union_set_size_size()
                          && i < richq_shitu_info.random_action_idx_size(); ++i) {

            td.union_set_ave_cpm.push_back(richq_shitu_info.union_set_ave_cpm(i));
            td.union_set_cpm_var.push_back(richq_shitu_info.union_set_cpm_var(i));
            td.union_set_trade1.push_back(richq_shitu_info.union_set_trade1(i));
            td.union_set_size.push_back(richq_shitu_info.union_set_size(i));
            td.random_action_idx.push_back(richq_shitu_info.random_action_idx(i));

            CDEBUG_LOG("ave_cpm[%lu] cpm_var[%lu] trade1[%u] set_size[%u] random_action_idx[%u]",
                             richq_shitu_info.union_set_ave_cpm(i), richq_shitu_info.union_set_cpm_var(i),
                             richq_shitu_info.union_set_trade1(i), richq_shitu_info.union_set_size(i),
                             richq_shitu_info.random_action_idx(i));
        }
    }
    
    if (richq_shitu_info.has_advlist_ave_cpm()) {
        td.advlist_ave_cpm = richq_shitu_info.advlist_ave_cpm();
        CDEBUG_LOG("advlist_ave_cpm[%lu]", td.advlist_ave_cpm);
    }


    if (richq_shitu_info.has_advlist_cpm_var()) {
        td.advlist_cpm_var = richq_shitu_info.advlist_cpm_var();
        CDEBUG_LOG("advlist_cpm_var[%lu]", td.advlist_cpm_var);
    }

    if (richq_shitu_info.has_advlist_size()) {
        td.advlist_size = richq_shitu_info.advlist_size();
        CDEBUG_LOG("advlist_size[%u]", td.advlist_size);
    }
}
void FeedProxyProcessModule::parse_adv_filter_info(QueryContext* q_ctx, uint32_t match_type, feed::feedproxy::AdvFilterInfo proxy_filter_info) {
    ThreadData& td = TD(q_ctx);
    for (uint32_t i = 0; i < ADV_FILTER_COUNT; i++) {
        CDEBUG_LOG("before set match_type[%u][%u] filter_monitor num is [%u]",
                  match_type, i, td.adv_filter_monitor[match_type][i]);
    }
    SET_ADV_FILTER_NUM(ORI_NUM);
    SET_ADV_FILTER_NUM(OCPC_ANN_WHITE_LIST_DEL_NUM);
    SET_ADV_FILTER_NUM(OCPC_PLUS_RELEVANCE_DEL_NUM);
    SET_ADV_FILTER_NUM(SHOW_WINFO_FLT_NUM);
    SET_ADV_FILTER_NUM(UPIN_WINFO_FLT_NUM);
    SET_ADV_FILTER_NUM(SHOW_USER_FLT_NUM);
    SET_ADV_FILTER_NUM(UPIN_USER_FLT_NUM);
    SET_ADV_FILTER_NUM(SHOW_IDEA_FLT_NUM);
    SET_ADV_FILTER_NUM(UPIN_IDEA_FLT_NUM);
    SET_ADV_FILTER_NUM(UPIN_PLAN_FLT_NUM);
    SET_ADV_FILTER_NUM(SHOW_FDMC_FLT_NUM);
    SET_ADV_FILTER_NUM(UPIN_FDMCID_FLT_NUM);
    SET_ADV_FILTER_NUM(UPIN_TITLE_FLT_NUM);
    SET_ADV_FILTER_NUM(UPIN_SUBJECT_FLT_NUM);
    SET_ADV_FILTER_NUM(UPIN_BRAND_FLT_NUM);
    SET_ADV_FILTER_NUM(SHOW_TRADE2_FLT_NUM);
    SET_ADV_FILTER_NUM(UPIN_TRADE2_FLT_NUM);
    SET_ADV_FILTER_NUM(UPIN_MT_FLT_NUM);
    SET_ADV_FILTER_NUM(MATCHTYPE_SAME_USER_IDEA_LIMIT_FLT_NUM);
    SET_ADV_FILTER_NUM(TOTAL_SAME_USER_IDEA_LIMIT_FLT_NUM);
    SET_ADV_FILTER_NUM(OCPC_IDEA_MOVE_NUM);
    SET_ADV_FILTER_NUM(OCPC_IDEA_LIMIT_FLT_NUM);
    SET_ADV_FILTER_NUM(EXPLORE_IDEA_MOVE_NUM);
    SET_ADV_FILTER_NUM(EXPLOIT_IDEA_MOVE_NUM);
    SET_ADV_FILTER_NUM(EXPLORE_IDEA_LIMIT_FLT_NUM);
    SET_ADV_FILTER_NUM(EXPLOIT_IDEA_LIMIT_FLT_NUM);
    SET_ADV_FILTER_NUM(MATCHTYPE_IDEA_LIMIT_FLT_NUM);
    SET_ADV_FILTER_NUM(DISLIKE_USERID_FLT_NUM);
    SET_ADV_FILTER_NUM(DISLIKE_TRADE2_FLT_NUM);
    SET_ADV_FILTER_NUM(DISLIKE_FLT_NUM);
    SET_ADV_FILTER_NUM(XBOX_IDEA_FLT_NUM);
    SET_ADV_FILTER_NUM(INSTALLED_APP_FLT_NUM);
    SET_ADV_FILTER_NUM(PROCESS_MT_3_TO_1_FLT_NUM);
    SET_ADV_FILTER_NUM(ADVQ_THRD_FLT_NUM);
    SET_ADV_FILTER_NUM(RICHQ_IDEAID_FLT_NUM);
    SET_ADV_FILTER_NUM(RICHQ_TITLE_FLT_NUM);
    SET_ADV_FILTER_NUM(RICHQ_TRADEID_FLT_NUM);
    SET_ADV_FILTER_NUM(RICHQ_BRAND_FLT_NUM);
    SET_ADV_FILTER_NUM(RICHQ_PICSIGN_FLT_NUM);
    SET_ADV_FILTER_NUM(RICHQ_USERID_FLT_NUM);
    SET_ADV_FILTER_NUM(RICHQ_SUBJECT_FLT_NUM);
    SET_ADV_FILTER_NUM(RICHQ_FLT_NUM);
    SET_ADV_FILTER_NUM(BS_TRUNCATE_NUM);
    SET_ADV_FILTER_NUM(TOTAL_IDEA_LIMIT_FLT_NUM);
    SET_ADV_FILTER_NUM(ADV_REAMIN_NUM);
    for (uint32_t i = 0; i < ADV_FILTER_COUNT; i++) {
        CDEBUG_LOG("after set match_type[%u][%u] filter_monitor num is [%u]",
            match_type, i, td.adv_filter_monitor[match_type][i]);
    }
}
int FeedProxyProcessModule::expect_run_time() {
    uint32_t feedproxy_expect_run_time = PD()->global_params_conf->feedproxy_expect_run_time();
    CDEBUG_LOG("get feedproxy expect_run_time: %u ms", feedproxy_expect_run_time);
    if (feedproxy_expect_run_time > 0) {
        CDEBUG_LOG("return feedproxy expect_run_time[%u] by setting", feedproxy_expect_run_time);
        return feedproxy_expect_run_time;
    } else {
        CDEBUG_LOG("return feedproxy expect_run_time by transport get_read_timeout");
        return PbrpcBaseModule::expect_run_time();
    }
}
//重写create_rpc_channel以支持实验平台
im::remix::remix_ret_t FeedProxyProcessModule::create_rpc_channel(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {

    im::remix::PbrpcModQueryContext* module_ctx = this->get_self_context(q_ctx);

    const char* service_name = _service_name;
    im::gst::GSTransport* module_transport =
        im::remix::RemixTransport::instance().get_transport(service_name);
    if (module_transport == NULL) {
        CFATAL_LOG("transport[%s] not exist", service_name);
        return im::remix::REMIX_ERROR;
    }

    if (FLAGS_besas_enable_main_sf) {
        module_ctx->_rpc_channel = new im::rpc::GSTRpcChannel(module_transport, im::GlobalMempool::instance());
    } else {
        module_ctx->_rpc_channel = new im::rpc::GSTRpcChannel(module_transport, q_ctx->get_mem_pool());
    }
    if (module_ctx->_rpc_channel == NULL) {
        CFATAL_LOG("_rpc_channel[%s] not exist", service_name);
        return im::remix::REMIX_ERROR;
    }
    const char* plat_tag = PD()->process_data_conf->feedbs_platform_tag().c_str();
    int create_result = -1;
    char condition[NORMAL_BUFFER_LEN];

    auto *exp_route_info_tag = g_switches_on(fix_ovlexp_route_to_bsproxy) ? "bsproxy" : "feedas2feed_proxy";
    CDEBUG_LOG("get exp route info tag[%s]", exp_route_info_tag);

    // 1. try to fetch specified platform
    if (g_switches_on(ovlexp_priority)) {
        const char* ovlexp_route = get_exp_route(TD(q_ctx).ovlexp_info, exp_route_info_tag);
        if (ovlexp_route != NULL) {
            snprintf(condition, sizeof(condition), "%s:%s", plat_tag, ovlexp_route);
            // 把旧代码包起来，调整一下顺序
            if (!g_switches_on(feedas_add_timeout)) {
                create_result = module_ctx->_rpc_channel->create_channel(condition);
            } else {
                uint32_t feedproxy_read_timeout = TD(q_ctx).aspreq_data.feedproxy_read_timeout;
                if (feedproxy_read_timeout > 0) {
                    create_result = module_ctx->_rpc_channel->create_channel(condition, feedproxy_read_timeout);
                    CDEBUG_LOG("Feedproxy handler set read timeout: %u ms", feedproxy_read_timeout);
                } else {
                    create_result = module_ctx->_rpc_channel->create_channel(condition);
                }
            }
        }
    }

    const char* exp_route = get_exp_route(TD(q_ctx).lvlexp_info, exp_route_info_tag);
    if (create_result != 0 && exp_route != NULL) {
        snprintf(condition, sizeof(condition), "%s:%s",
                plat_tag, exp_route);
        // 把旧代码包起来，调整一下顺序
        if (!g_switches_on(feedas_add_timeout)) {
            create_result = module_ctx->_rpc_channel->create_channel(condition);
        } else {
            uint32_t feedproxy_read_timeout = TD(q_ctx).aspreq_data.feedproxy_read_timeout;
            if (feedproxy_read_timeout > 0) {
                create_result = module_ctx->_rpc_channel->create_channel(condition, feedproxy_read_timeout);
                CDEBUG_LOG("Feedproxy handler set read timeout: %u ms", feedproxy_read_timeout);
            } else {
                create_result = module_ctx->_rpc_channel->create_channel(condition);
            }
        }
    }
    else if (g_switches_on(xexp_route_info_fix) && !g_switches_on(ovlexp_priority)) {
        const char* ovlexp_route = get_exp_route(TD(q_ctx).ovlexp_info, exp_route_info_tag);
        if (ovlexp_route != NULL) {
            snprintf(condition, sizeof(condition), "%s:%s",
                    plat_tag, ovlexp_route);
            // 把旧代码包起来，调整一下顺序
            if (!g_switches_on(feedas_add_timeout)) {
                create_result = module_ctx->_rpc_channel->create_channel(condition);
            } else {
                uint32_t feedproxy_read_timeout = TD(q_ctx).aspreq_data.feedproxy_read_timeout;
                if (feedproxy_read_timeout > 0) {
                    create_result = module_ctx->_rpc_channel->create_channel(condition, feedproxy_read_timeout);
                    CDEBUG_LOG("Feedproxy handler set read timeout: %u ms", feedproxy_read_timeout);
                } else {
                    create_result = module_ctx->_rpc_channel->create_channel(condition);
                }
            }
        }
    }

    // 2. try to fetch default ps-platform
    if (create_result != 0) {
        if (FLAGS_feedproxy_exp_platform_on) {
            snprintf(condition, sizeof(condition), "%s:%s",
                    plat_tag, FLAGS_feedproxy_exp_platform.c_str());
        } else {
            snprintf(condition, sizeof(condition), "%s:%s",
                    plat_tag, "n");
        }
        // 把旧代码包起来，调整一下顺序
        if (!g_switches_on(feedas_add_timeout)) {
            create_result = module_ctx->_rpc_channel->create_channel(condition);
        } else {
            uint32_t feedproxy_read_timeout = TD(q_ctx).aspreq_data.feedproxy_read_timeout;
            if (feedproxy_read_timeout > 0) {
                create_result = module_ctx->_rpc_channel->create_channel(condition, feedproxy_read_timeout);
                CDEBUG_LOG("Feedproxy handler set read timeout: %u ms", feedproxy_read_timeout);
            } else {
                create_result = module_ctx->_rpc_channel->create_channel(condition);
            }
        }
    }

    if (FLAGS_besas_trochi_framework && g_switches_on(trochi_framework)
            && TD(q_ctx).trochi_index_conf && TD(q_ctx).trochi_index_conf->downstream_param().besproxy_tmo()) {

        uint32_t limit_time = TD(q_ctx).trochi_index_conf->downstream_param().besproxy_tmo();
        im::gst::GSHandler* handler = module_ctx->_rpc_channel->get_handler();
        CHECK_FATAL_RETURN_REMIX(handler != NULL);
        handler->set_read_tmo_ms(limit_time);
        handler->set_hedge_tmo_ms(limit_time);
        CDEBUG_LOG("trochi[%u] set besproxy timeout[%u]",
                TD(q_ctx).aspreq_data.bes_stra.trochi_index, limit_time);

    } else {

    if (g_switches_on(elastic_framework) && TD(q_ctx).elastic_manager.elastic_id()) {
        uint32_t limit_time = TD(q_ctx).elastic_manager.calc_limit_time( ELASTIC_CONTROL_MODULE::FEEDPROXY_MODULE);
        CDEBUG_LOG("elastic[%u] get feedproxy timeout[%u]", TD(q_ctx).elastic_manager.elastic_id(), limit_time);

        if (limit_time && g_switches_on(elastic_framework_use_feedproxy_timeout)) {
            im::gst::GSHandler* handler = module_ctx->_rpc_channel->get_handler();
            CHECK_FATAL_RETURN_REMIX(handler != NULL);
            handler->set_read_tmo_ms(limit_time);
            if (g_switches_on(fixed_elastic_hedge)) {
                handler->set_hedge_tmo_ms(limit_time);
            }
            CDEBUG_LOG("elastic[%u] set feedproxy timeout[%u]", TD(q_ctx).elastic_manager.elastic_id(), limit_time);
        }
    }

    }

    CDEBUG_LOG("target-feedproxy platform is [%s]", condition);
    return create_result == 0 ?
        im::remix::REMIX_GO_ON : im::remix::REMIX_ERROR;
}

int FeedProxyProcessModule::initialize_service(const im::remix::RemixConfUnit* module_conf_unit) {
    return PbrpcBaseModule::initialize_service(module_conf_unit);
}

int FeedProxyProcessModule::enable_transport() {
    return PbrpcBaseModule::enable_transport();
}

im::remix::remix_ret_t FeedProxyProcessModule::record_debugpf_info(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    UNUSED(env);
    const ThreadData &td = TD(q_ctx);
    const aspreq_data_t& aspreq = td.aspreq_data;
    //返回广告条数
    D_BRIEF_APPEND("/" MOD_NAME, "%lu", td, proxy_res_adv_num);

    //user_profile 信息打印
    uint32_t debug_age_id = td.new_age_id > 0 ? td.new_age_id : td.age_id;

    if (g_switches_on(uas_info_update)) {
        debug_age_id = td.new_age_v2_id > 0 ? td.new_age_v2_id : td.age_v2_id;
    }
    D_BRIEF("/user_profile/age", "%u", debug_age_id);
    D_BRIEF("/user_profile/pid", "%d", aspreq.region_idx[0]);
    D_BRIEF("/user_profile/cid", "%d", aspreq.region_idx[1]);
    D_BRIEF("/user_profile/nettype", "%u", aspreq.nettype);
    D_BRIEF("/user_profile/os_id", "%u", aspreq.os_id);
    
    KaiwuProcessQueryCtx* kaiwu_ctx =
        dynamic_cast<KaiwuProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
    UmsProcessQueryCtx* ums_ctx = dynamic_cast<UmsProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UmsProcessModule));
    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (intent_ctx == NULL) {
        CFATAL_LOG("intent ctx is null");
        return REMIX_ERROR;
    }
    if (upin_ctx) {
        const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
        D_BRIEF("/user_profile/gender_id", "%u", wise_dt_attr_info.gender_id);
        D_BRIEF("/user_profile/educational_level_id", "%lu", wise_dt_attr_info.educational_level_id);
        D_BRIEF("/user_profile/stage_id", "%lu", wise_dt_attr_info.stage_id);
        //长期query profile
        D_BRIEF("/user_profile/query_profile", "%s", 
                upin_ctx->get_wise_dt_attr_info().query_profile);

        //打印自建兴趣相关信息
        std::vector<haokan_interest_t>& feed_interest_vec = upin_ctx->get_feed_interest_feature();
        im::debugpf::debug_array_t interest_arr = D_ARRAY();
        for (uint32_t idx = 0; idx < feed_interest_vec.size(); idx++) {
            im::debugpf::debug_object_t obj(interest_arr);
            obj.put("id", feed_interest_vec[idx].id);
            obj.put("weight", feed_interest_vec[idx].weight);
            obj.close();
        }
        interest_arr.close();
        D_BRIEF("/user_profile/feed_interest_feature", interest_arr); //collect information

        //打印upin兴趣点
        //dt_interest_vector
        im::debugpf::debug_array_t upin_interest_arr = D_ARRAY();
        for (int i = 0; i < wise_dt_attr_info.dt_interest_vector.size(); ++i ) {
            im::debugpf::debug_object_t obj(upin_interest_arr);
            obj.put("id", wise_dt_attr_info.dt_interest_vector[i].id);
            obj.put("weight", wise_dt_attr_info.dt_interest_vector[i].weight);
            obj.close();
        }
        upin_interest_arr.close();
        D_BRIEF("/user_profile/upin_interest", upin_interest_arr);

    }
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        //打印开物兴趣点
        const kaiwu_attr_t& kaiwu_attr = intent_ctx->_kaiwu_attr;
        im::debugpf::debug_array_t kaiwu_interest = D_ARRAY();
        for (int i = 0; i < kaiwu_attr.kaiwu_interest_list.size(); ++i) {
            im::debugpf::debug_object_t obj(kaiwu_interest);
            obj.put("id", kaiwu_attr.kaiwu_interest_list[i].id);
            obj.put("weight", kaiwu_attr.kaiwu_interest_list[i].weight);
            obj.close();
        }
        kaiwu_interest.close();
        D_BRIEF("/user_profile/kaiwu_interest_list", kaiwu_interest); //collect information
    } else {
        if (kaiwu_ctx) {
            //打印开物兴趣点
            const kaiwu_attr_t& kaiwu_attr = kaiwu_ctx->get_kaiwu_attr_t();
            im::debugpf::debug_array_t kaiwu_interest = D_ARRAY();
            for (int i = 0; i < kaiwu_attr.kaiwu_interest_list.size(); ++i) {
                im::debugpf::debug_object_t obj(kaiwu_interest);
                obj.put("id", kaiwu_attr.kaiwu_interest_list[i].id);
                obj.put("weight", kaiwu_attr.kaiwu_interest_list[i].weight);
                obj.close();
            }
            kaiwu_interest.close();
            D_BRIEF("/user_profile/kaiwu_interest_list", kaiwu_interest); //collect information
        }
    }

    if (ums_ctx) {
        //记录用户attention信息
        const ums_attr_t& ums_attr = ums_ctx->get_ums_attr_t();
        int size = ums_attr.ums_attention_short_attentions_list.size();
        im::debugpf::debug_array_t ums_att_arr = D_ARRAY();
        for (int i = 0; i < size; i++) {
            if (ums_attr.ums_attention_short_attentions_list[i].term[0] != '\0') {
                ums_att_arr.append(ums_attr.ums_attention_short_attentions_list[i].term);
            }
        }
        ums_att_arr.close();
        D_BRIEF("/user_profile/ums_attention_short_attentions_list", ums_att_arr);
        
        //记录用户视频attention信息
        int video_size = ums_attr.ums_attention_video_list.size();
        im::debugpf::debug_array_t video_att_arr = D_ARRAY();
        for (int i = 0; i < video_size; i++) {
            if (ums_attr.ums_attention_video_list[i].term[0] != '\0') {
                video_att_arr.append(ums_attr.ums_attention_video_list[i].term);
            }
        }
        video_att_arr.close();
        D_BRIEF("/user_profile/ums_attention_video_list", video_att_arr);
    }
    return im::remix::REMIX_GO_ON;
}

void FeedProxyProcessModule::set_feedproxy_ovlexp(im::rpc::GSTRpcController* cntl,
                im::remix::QueryContext* q_ctx) {
    control_header::ovlexp_t * ovlexp_info = TD(q_ctx).ovlexp_info;
    if (ovlexp_info != NULL && cntl != NULL) {
        size_t actual_size = ovlexp_info->save(TD(q_ctx).feedproxy_ovlexp_buff,
                        sizeof(TD(q_ctx).feedproxy_ovlexp_buff));
        cntl->set_ovlexp_binary((void*)(TD(q_ctx).feedproxy_ovlexp_buff), actual_size);
        if (ovlexp_info->module_params_size() > 0) {
            if (ovlexp_info->module_params(0).params_size() > 0) {
                CDEBUG_LOG("ovlexp params[0]: name[%s], value[%s], feedproxy_ovlexp[%s]",
                                ovlexp_info->module_params(0).params(0).name(),
                                ovlexp_info->module_params(0).params(0).value(),
                                TD(q_ctx).feedproxy_ovlexp_buff);
            }
        }
    } else {
        CDEBUG_LOG("set feedproxy request ovlexp_info is null");
    }
}

bool FeedProxyProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    if (!FLAGS_enable_feedproxy ||
            !g_switches_on(feedproxy_switch)) {
        CDEBUG_LOG("feedproxy switch is off feedproxy moudle is ignore");
        return true;
    }

    if (g_switches_on(tu_ignore_feedas_module)) {
        if (TD(q_ctx).aspreq_data.bes_stra.ignore_feedas_module & TU_IGNORE_FEEDPROXY) {
            CDEBUG_LOG("ignore_feedas_module is [%u], ignore feedproxy module",
                    TD(q_ctx).aspreq_data.bes_stra.ignore_feedas_module);
            return true;
        }
    }

    CDEBUG_LOG("feedproxy is go on");
    return false;
}

const GlobalMatchTypeParams* FeedProxyProcessModule::get_globalparams_by_match_type(
        const GlobalSrcIdConf* params,
        const uint32_t match_type) {
    for (int i = 0; i < params->match_type_params_size(); ++i) {
        if (params->match_type_params(i).match_type() ==  match_type) {
            return &(params->match_type_params(i));
        }
    }

    return NULL;
}

// 在走litegoldengate模块时，把upin_query_profile中的query放进query_list
void FeedProxyProcessModule::add_query_profile_to_query_list(
        const std::string& query_profile_str,
        std::vector<IntentInfoAs>& query_list) {
    std::vector<std::string> tmp_query_list;
    int err = 0;
    err = str_to_str_array(query_profile_str, ' ', tmp_query_list);
    if (err == -1) {
        CDEBUG_LOG("str_to_str_array failed");
        return;
    }
    for (int i = 0; i < tmp_query_list.size(); i++) {
        IntentInfoAs intent_info;
        const char* query = tmp_query_list[i].c_str();
        if (query == NULL) {
            CWARNING_LOG("query is NULL");
            return;
        }
        uint32_t sign_tmp[2];
        creat_sign_fs64((char*)query, strlen(query), &sign_tmp[0], &sign_tmp[1]);
        uint64_t sign = ((uint64_t)sign_tmp[0] << 32) | sign_tmp[1];

        intent_info.query_sign = sign;
        intent_info.query = query;
        // 金门中upin_profile_query插件配置的参数
        intent_info.branch = 3;
        intent_info.rank = 7;
        query_list.push_back(intent_info);
        intent_info.print();
    }   
}


void FeedProxyProcessModule::add_query_profile_to_query_list_and_queryprofile_list(
        const std::string& query_profile_str,
        std::vector<IntentInfoAs>& query_list,
        std::vector<IntentInfoAs>& queryprofile_list) {
    std::vector<std::string> tmp_query_list;
    int err = 0;
    err = str_to_str_array(query_profile_str, ' ', tmp_query_list);
    if (err == -1) {
        CDEBUG_LOG("str_to_str_array failed");
        return;
    }
    for (int i = 0; i < tmp_query_list.size(); i++) {
        IntentInfoAs intent_info;
        const char* query = tmp_query_list[i].c_str();
        if (query == NULL) {
            CWARNING_LOG("query is NULL");
            return;
        }
        uint32_t sign_tmp[2];
        creat_sign_fs64((char*)query, strlen(query), &sign_tmp[0], &sign_tmp[1]);
        uint64_t sign = ((uint64_t)sign_tmp[0] << 32) | sign_tmp[1];

        intent_info.query_sign = sign;
        intent_info.query = query;
        // 金门中upin_profile_query插件配置的参数
        intent_info.branch = 3;
        intent_info.rank = 7;
        query_list.emplace_back(intent_info);
        queryprofile_list.emplace_back(intent_info);
        intent_info.print();
    }   
}

void FeedProxyProcessModule::add_query_profile_to_query_list_and_queryprofile_list_with_branchid_process(
        const std::string& query_profile_str,
        std::vector<IntentInfoAs>& query_list,
        std::vector<IntentInfoAs>& queryprofile_list,
        bsl::hashmap<std::string, cs_intent_query_info_t>& idx_process_query_list) {
    std::vector<std::string> tmp_query_list;
    int err = 0;
    err = str_to_str_array(query_profile_str, ' ', tmp_query_list);
    if (err == -1) {
        CDEBUG_LOG("str_to_str_array failed");
        return;
    }
    
    CDEBUG_LOG("before adding queryprofile bidword, size of idx_process_query_list is [%u]", idx_process_query_list.size());
    for (int i = 0; i < tmp_query_list.size(); i++) {
        IntentInfoAs intent_info;
        cs_intent_query_info_t intent_query;
        const char* query = tmp_query_list[i].c_str();
        if (query == NULL) {
            CWARNING_LOG("query is NULL");
            return;
        }
        uint32_t sign_tmp[2];
        creat_sign_fs64((char*)query, strlen(query), &sign_tmp[0], &sign_tmp[1]);
        uint64_t sign = ((uint64_t)sign_tmp[0] << 32) | sign_tmp[1];

        intent_info.query_sign = sign;
        intent_info.query = query;
        // 金门中upin_profile_query插件配置的参数
        intent_info.branch = 3;
        intent_info.rank = 7;
        query_list.emplace_back(intent_info);
        queryprofile_list.emplace_back(intent_info);
        intent_info.print();


        // add intent bidword into idx_process_query_list
        intent_query.query = tmp_query_list[i].c_str();
        intent_query.branch = intent_info.branch;
        intent_query.product_id = PRODUCT_ID_FEED_ALL; 
        CDEBUG_LOG("add queryprofile [%s], branchid [%u] into idx_process_query_list", intent_query.query.c_str(), intent_query.branch);
        idx_process_query_list.set(intent_query.query.c_str(), intent_query);
    }   

    CDEBUG_LOG("after adding queryprofile bidword, size of idx_process_query_list is [%u]", idx_process_query_list.size());
    
}

void FeedProxyProcessModule::merge_intent_bidword_and_goldengate_bidword(
    std::vector<IntentInfoAs>& query_list,
    std::vector<UserIntentRewriteItem>& intent_bidword_list,
    uint32_t num_of_intent_bidword,
    uint32_t num_of_goldengate_bidword) {
    
    CDEBUG_LOG("num_of_intent_bidword_threshold [%u], num_of_goldengate_bidword_threshold [%u]", num_of_intent_bidword, num_of_goldengate_bidword);

    uint32_t count_of_intent_bidword = 0;
    for (const auto& intent_bidword : intent_bidword_list) {
        IntentInfoAs intent_info;
        const char* query = intent_bidword.rewrite_intent.c_str();
        if (query == NULL) {
            CWARNING_LOG("query is NULL");
            continue;
        }
        uint32_t sign_tmp[2];
        creat_sign_fs64((char*)query, strlen(query), &sign_tmp[0], &sign_tmp[1]);
        uint64_t sign = ((uint64_t)sign_tmp[0] << 32) | sign_tmp[1];

        intent_info.query_sign = sign;
        intent_info.query = query;
        intent_info.branch = intent_bidword.branch;
        intent_info.rank = intent_bidword.rank;
        query_list.emplace(query_list.begin()+count_of_intent_bidword, intent_info);
        count_of_intent_bidword += 1;
        if (count_of_intent_bidword >= num_of_intent_bidword) {
            break;
        }
    }

    CDEBUG_LOG("intent_bidword size [%u]", count_of_intent_bidword);

    for (int i = 0; i < count_of_intent_bidword; i++) {
        IntentInfoAs intent = query_list[i]; 
        CDEBUG_LOG("number [%u], bidword [%s], branch [%u]", i, intent.query.c_str(), intent.branch);

    }

    uint32_t size_of_query_list = query_list.size();
    uint32_t num_of_bidwords = count_of_intent_bidword + num_of_goldengate_bidword;

    CDEBUG_LOG("number of bidwords [%u], size of query list [%u]", num_of_bidwords, size_of_query_list);
    if (num_of_bidwords >= size_of_query_list) {
        return;
    }
    for (std::vector<IntentInfoAs>::iterator iter = 
         query_list.begin() + num_of_bidwords;
            iter != query_list.end();) {
        iter = query_list.erase(iter);
    }

    CDEBUG_LOG("delete, number of bidwords [%u], size of query list [%u]", num_of_bidwords, query_list.size());
}

void FeedProxyProcessModule::merge_intent_bidword_and_goldengate_bidword_with_branchid_process(
    std::vector<IntentInfoAs>& query_list,
    std::vector<UserIntentRewriteItem>& intent_bidword_list,
    uint32_t num_of_intent_bidword,
    uint32_t num_of_goldengate_bidword,
    bsl::hashmap<std::string, cs_intent_query_info_t>& idx_process_query_list) {
    
    CDEBUG_LOG("num_of_intent_bidword_threshold [%u], num_of_goldengate_bidword_threshold [%u]", num_of_intent_bidword, num_of_goldengate_bidword);

    CDEBUG_LOG("before adding intent bidword, size of idx_process_query_list is [%u]", idx_process_query_list.size());
    uint32_t count_of_intent_bidword = 0;
    for (const auto& intent_bidword : intent_bidword_list) {
        IntentInfoAs intent_info;
        cs_intent_query_info_t intent_query;
        const char* query = intent_bidword.rewrite_intent.c_str();
        if (query == NULL) {
            CWARNING_LOG("query is NULL");
            continue;
        }
        uint32_t sign_tmp[2];
        creat_sign_fs64((char*)query, strlen(query), &sign_tmp[0], &sign_tmp[1]);
        uint64_t sign = ((uint64_t)sign_tmp[0] << 32) | sign_tmp[1];

        intent_info.query_sign = sign;
        intent_info.query = query;
        intent_info.branch = intent_bidword.branch;
        intent_info.rank = intent_bidword.rank;
        query_list.emplace(query_list.begin()+count_of_intent_bidword, intent_info);
        
        // add intent bidword into idx_process_query_list
        intent_query.query = intent_bidword.rewrite_intent.c_str();
        intent_query.branch = intent_bidword.branch;
        intent_query.product_id = PRODUCT_ID_FEED_ALL; 
        CDEBUG_LOG("add intentbidword [%s], branchid [%u] into idx_process_query_list", intent_query.query.c_str(), intent_query.branch);
        idx_process_query_list.set(intent_query.query.c_str(), intent_query);

        count_of_intent_bidword += 1;
        if (count_of_intent_bidword >= num_of_intent_bidword) {
            break;
        }
    }
    CDEBUG_LOG("after adding intent bidword, size of idx_process_query_list is [%u]", idx_process_query_list.size());

    CDEBUG_LOG("intent_bidword size [%u]", count_of_intent_bidword);

    uint32_t size_of_query_list = query_list.size();
    uint32_t num_of_bidwords = count_of_intent_bidword + num_of_goldengate_bidword;

    CDEBUG_LOG("number of bidwords [%u], size of query list [%u]", num_of_bidwords, size_of_query_list);
    if (num_of_bidwords >= size_of_query_list) {
        return;
    }
    query_list.resize(num_of_bidwords);

    CDEBUG_LOG("delete, number of bidwords [%u], size of query list [%u]", num_of_bidwords, query_list.size());
}


uint32_t FeedProxyProcessModule::add_bidword_into_query_list(
    std::vector<IntentInfoAs>& query_list,
    std::vector<UserIntentRewriteItem>& intent_bidword_list,
    uint32_t count_of_intent_bidword,
    uint32_t num_of_intent_bidword,
    bsl::hashmap<std::string, cs_intent_query_info_t>& idx_process_query_list) {
    for (const auto& intent_bidword : intent_bidword_list) {

        if (count_of_intent_bidword >= num_of_intent_bidword) {
            break;
        }

        IntentInfoAs intent_info;
        cs_intent_query_info_t intent_query;
        const char* query = intent_bidword.rewrite_intent.c_str();
        if (query == NULL) {
            CWARNING_LOG("query is NULL");
            continue;
        }
        uint32_t sign_tmp[2];
        creat_sign_fs64((char*)query, strlen(query), &sign_tmp[0], &sign_tmp[1]);
        uint64_t sign = ((uint64_t)sign_tmp[0] << 32) | sign_tmp[1];

        intent_info.query_sign = sign;
        intent_info.query = query;
        intent_info.branch = intent_bidword.branch;
        intent_info.rank = intent_bidword.rank;
        query_list.emplace(query_list.begin()+count_of_intent_bidword, intent_info);
        
        // add intent bidword into idx_process_query_list
        intent_query.query = intent_bidword.rewrite_intent.c_str();
        intent_query.branch = intent_bidword.branch;
        intent_query.product_id = PRODUCT_ID_FEED_ALL; 
        CDEBUG_LOG("add intentbidword [%s], branchid [%u] into idx_process_query_list", intent_query.query.c_str(), intent_query.branch);
        idx_process_query_list.set(intent_query.query.c_str(), intent_query);

        count_of_intent_bidword += 1;

    }
    return count_of_intent_bidword;

}

void FeedProxyProcessModule::merge_intent_bidword_of_query_and_title_to_goldengate_bidword_with_branchid_process(
    std::vector<IntentInfoAs>& query_list,
    std::vector<UserIntentRewriteItem>& intent_query_bidword_list,
    std::vector<UserIntentRewriteItem>& intent_title_bidword_list,
    uint32_t num_of_intent_query_bidword,
    uint32_t num_of_intent_title_bidword,
    uint32_t num_of_goldengate_bidword,
    bsl::hashmap<std::string, cs_intent_query_info_t>& idx_process_query_list) {
    
    CDEBUG_LOG("num_of_intent_query_bidword_threshold [%u], num_of_intent_title_bidword_threshold [%u], num_of_goldengate_bidword_threshold [%u]", num_of_intent_query_bidword, num_of_intent_title_bidword, num_of_goldengate_bidword);

    CDEBUG_LOG("before adding intent query bidword, size of query_list [%u], size of idx_process_query_list is [%u]", query_list.size(), idx_process_query_list.size());
   
    uint32_t cur_num_of_intent_bidword = add_bidword_into_query_list(query_list, intent_query_bidword_list, 0, num_of_intent_query_bidword, idx_process_query_list);
    CDEBUG_LOG("after adding intent query bidword, size of query_list [%u], size of idx_process_query_list is [%u]", query_list.size(), idx_process_query_list.size());

    CDEBUG_LOG("intent query bidword size [%u]", cur_num_of_intent_bidword);

    if (g_switches_on(title_bidword_front_of_goldengate_bidword)) {
        cur_num_of_intent_bidword = add_bidword_into_query_list(query_list, intent_title_bidword_list, cur_num_of_intent_bidword, cur_num_of_intent_bidword+num_of_intent_title_bidword, idx_process_query_list);

        CDEBUG_LOG("insert title bidword, intent query bidword size [%u]", cur_num_of_intent_bidword);

        uint32_t size_of_query_list = query_list.size();
        uint32_t num_of_bidwords = num_of_intent_query_bidword + num_of_intent_title_bidword + num_of_goldengate_bidword;

        CDEBUG_LOG("number of bidwords [%u], size of query list [%u]", num_of_bidwords, size_of_query_list);
        if (num_of_bidwords >= size_of_query_list) {
            return;
        }
        query_list.resize(num_of_bidwords);

        CDEBUG_LOG("delete, number of bidwords [%u], size of query list [%u]", num_of_bidwords, query_list.size());
    } else {
        uint32_t size_of_query_list = query_list.size();
        uint32_t num_of_bidwords = num_of_intent_query_bidword + num_of_goldengate_bidword;
        CDEBUG_LOG("title_bidword_not_front_of_goldengate_bidword, number of bidwords [%u], size of query list [%u]", num_of_bidwords, size_of_query_list);
        if (num_of_bidwords < size_of_query_list) {
            query_list.resize(num_of_bidwords);
            cur_num_of_intent_bidword = num_of_bidwords;
            CDEBUG_LOG("title_bidword_not_front_of_goldengate_bidword, delete, number of bidwords [%u], size of query list [%u]", cur_num_of_intent_bidword, query_list.size());
        } else {
            cur_num_of_intent_bidword = size_of_query_list;
        }
        CDEBUG_LOG("title_bidword_not_front_of_goldengate_bidword, cur_num_of_intent_bidword [%u]", cur_num_of_intent_bidword);
        cur_num_of_intent_bidword = add_bidword_into_query_list(query_list, intent_title_bidword_list, cur_num_of_intent_bidword, cur_num_of_intent_bidword+num_of_intent_title_bidword, idx_process_query_list);
        CDEBUG_LOG("insert title bidword, number of bidwords [%u], size of query list [%u]", cur_num_of_intent_bidword, query_list.size());
    }

}

void FeedProxyProcessModule::add_one_bidword(
    const char* query,
    int branch,
    int rank,
    bsl::hashmap<std::string, cs_intent_query_info_t>& idx_process_query_list,
    std::vector<IntentInfoAs>& cpm_query_list
) {
    IntentInfoAs intent_info;
    cs_intent_query_info_t intent_query;
    if (query == NULL) {
        CWARNING_LOG("query is NULL");
        return;
    }
    uint32_t sign_tmp[2];
    creat_sign_fs64((char*)query, strlen(query), &sign_tmp[0], &sign_tmp[1]);
    uint64_t sign = ((uint64_t)sign_tmp[0] << 32) | sign_tmp[1];

    intent_info.query_sign = sign;
    intent_info.query = query;
    intent_info.branch = branch;
    intent_info.rank = rank;
    cpm_query_list.emplace_back(intent_info);
    
    // add intent bidword into idx_process_query_list
    intent_query.query = query;
    intent_query.branch = branch;
    intent_query.product_id = PRODUCT_ID_FEED_ALL; 
    CDEBUG_LOG("add one bidword [%s], branchid [%u] into idx_process_query_list", intent_query.query.c_str(), intent_query.branch);
    idx_process_query_list.set(intent_query.query.c_str(), intent_query);
}

void FeedProxyProcessModule::cpm_merge_bidword_with_branchid_process(
    std::vector<IntentInfoAs>& query_list,
    std::vector<UserIntentRewriteItem>& intent_query_bidword_list,
    std::vector<UserIntentRewriteItem>& intent_title_bidword_list,
    bsl::hashmap<std::string, cs_intent_query_info_t>& idx_process_query_list,
    std::vector<IntentInfoAs>& cpm_query_list
) {
    
    std::sort(query_list.begin(), query_list.end(), bidword_compare_for_goldengate);
    std::sort(intent_query_bidword_list.begin(), intent_query_bidword_list.end(), bidword_compare_for_intentservice);
    std::sort(intent_title_bidword_list.begin(), intent_title_bidword_list.end(), bidword_compare_for_intentservice);

    std::vector<UserIntentRewriteItem>::iterator query_iter = intent_query_bidword_list.begin();
    std::vector<UserIntentRewriteItem>::iterator title_iter = intent_title_bidword_list.begin();
    std::vector<IntentInfoAs>::iterator g_iter = query_list.begin();

    int iter_idx = 0;
    int bidword_size = query_list.size() + intent_query_bidword_list.size() + intent_title_bidword_list.size();
    
    CDEBUG_LOG("before cpm_sort, cpm_query_list size [%u]", cpm_query_list.size());
    for (; (query_iter != intent_query_bidword_list.end() 
            || title_iter != intent_title_bidword_list.end() 
            || g_iter != query_list.end()) && iter_idx < bidword_size; iter_idx++) {
        if (iter_idx > 1000) {
            break;
        }
        if (query_iter == intent_query_bidword_list.end()) {
            if (title_iter == intent_title_bidword_list.end()) {
                add_one_bidword(g_iter->query.c_str(), g_iter->branch, g_iter->rank, idx_process_query_list, cpm_query_list);             
                ++g_iter;
            } else if (g_iter == query_list.end()) {
                add_one_bidword(title_iter->rewrite_intent.c_str(), title_iter->branch, title_iter->rank, idx_process_query_list, cpm_query_list);             
                ++title_iter;
            } else {
                float title_bidword_cpm = title_iter->predict_cpm;
                float g_bidword_cpm = g_iter->score;


                if (title_bidword_cpm >= g_bidword_cpm) {
                    add_one_bidword(title_iter->rewrite_intent.c_str(), title_iter->branch, title_iter->rank, idx_process_query_list, cpm_query_list);             
                    ++title_iter;
                } else {
                    add_one_bidword(g_iter->query.c_str(), g_iter->branch, g_iter->rank, idx_process_query_list, cpm_query_list);             
                    ++g_iter;
                }
            }
        } else if (title_iter == intent_title_bidword_list.end()) {
            if (query_iter == intent_query_bidword_list.end()) {
                add_one_bidword(g_iter->query.c_str(), g_iter->branch, g_iter->rank, idx_process_query_list, cpm_query_list);             
                ++g_iter;
                
            } else if (g_iter == query_list.end()) {

                add_one_bidword(query_iter->rewrite_intent.c_str(), query_iter->branch, query_iter->rank, idx_process_query_list, cpm_query_list);             
                ++query_iter;

            } else {

                float query_bidword_cpm = query_iter->predict_cpm;
                float g_bidword_cpm = g_iter->score;


                if (query_bidword_cpm >= g_bidword_cpm) {

                    add_one_bidword(query_iter->rewrite_intent.c_str(), query_iter->branch, query_iter->rank, idx_process_query_list, cpm_query_list);             
                    ++query_iter;

                } else {
                    add_one_bidword(g_iter->query.c_str(), g_iter->branch, g_iter->rank, idx_process_query_list, cpm_query_list);             
                    ++g_iter;
                }
            }
        } else if (g_iter == query_list.end()) {
            if (title_iter == intent_title_bidword_list.end()) {

                add_one_bidword(query_iter->rewrite_intent.c_str(), query_iter->branch, query_iter->rank, idx_process_query_list, cpm_query_list);             
                ++query_iter;
                
            } else if (query_iter == intent_query_bidword_list.end()) {
 

                add_one_bidword(title_iter->rewrite_intent.c_str(), title_iter->branch, title_iter->rank, idx_process_query_list, cpm_query_list);             
                ++title_iter;

            } else {
                float query_bidword_cpm = query_iter->predict_cpm;
                float title_bidword_cpm = title_iter->predict_cpm;
                if (query_bidword_cpm >= title_bidword_cpm) {

                    add_one_bidword(query_iter->rewrite_intent.c_str(), query_iter->branch, query_iter->rank, idx_process_query_list, cpm_query_list);             
                    ++query_iter;

                } else {

                    add_one_bidword(title_iter->rewrite_intent.c_str(), title_iter->branch, title_iter->rank, idx_process_query_list, cpm_query_list);             
                    ++title_iter;
                }
            }
        } else {
            float query_bidword_cpm = query_iter->predict_cpm;
            float title_bidword_cpm = title_iter->predict_cpm;
            float g_bidword_cpm = g_iter->score;

            if (query_bidword_cpm >= title_bidword_cpm && query_bidword_cpm >= g_bidword_cpm) {

                add_one_bidword(query_iter->rewrite_intent.c_str(), query_iter->branch, query_iter->rank, idx_process_query_list, cpm_query_list);             
                ++query_iter;

            } else if (title_bidword_cpm >= query_bidword_cpm && title_bidword_cpm >= g_bidword_cpm) {

                add_one_bidword(title_iter->rewrite_intent.c_str(), title_iter->branch, title_iter->rank, idx_process_query_list, cpm_query_list);             
                ++title_iter;

            } else {

                add_one_bidword(g_iter->query.c_str(), g_iter->branch, g_iter->rank, idx_process_query_list, cpm_query_list);             
                ++g_iter;
            }

        }

    }

    CDEBUG_LOG("after cpm_sort, cpm_query_list size [%u]", cpm_query_list.size());
}

std::vector<IntentInfoAs> FeedProxyProcessModule::intent_trigger_select_key(
        std::vector<IntentInfoAs>& input_key_list,
        const uint32_t src_id, const uint32_t match_type) {

    // 返回用于feedbs拉取winfo的key列表
    std::vector<IntentInfoAs> seek_key_list;
    seek_key_list.clear();

    uint32_t select_key_limit = 0;
    uint32_t select_top_num = 0;
    uint32_t random_type = 0;

    // parse conf params
    const GlobalSrcIdConf* global_src_conf = PD()->get_global_params_src_conf(src_id);
    if (global_src_conf) {
        const GlobalMatchTypeParams* matchtype_params
            = get_globalparams_by_match_type(global_src_conf, match_type);
        if (matchtype_params != NULL) {
            select_key_limit = matchtype_params->select_key_limit();
            select_top_num = matchtype_params->select_top_num();
            random_type = matchtype_params->random_type();
        } else {
            return input_key_list;
        }
    } else {
        return input_key_list;
    }

    CDEBUG_LOG("intent_select: match_type[%u] key_limit[%u] top_num[%u] random_type[%u]",
            match_type, select_key_limit, select_top_num, random_type);

    // exploit: select_top_num
    const uint32_t input_key_list_size = input_key_list.size();
    if (select_key_limit > input_key_list_size) {
        select_key_limit = input_key_list_size;
    }
    if (select_top_num > select_key_limit) {
        select_top_num = select_key_limit;
    }
    const uint32_t select_random_num = select_key_limit - select_top_num;

    std::vector<IntentInfoAs> random_seek_input_key_list;
    random_seek_input_key_list.clear();

    for (uint32_t i = 0; i < input_key_list_size; i++) {
        IntentInfoAs cur_key = input_key_list[i];
        if (i < select_top_num) {
            seek_key_list.push_back(cur_key);
            CDEBUG_LOG("select_top: cur_key[%lu] query[%s] score[%f]",
                    cur_key.query_sign, cur_key.query.c_str(), cur_key.score);
        } else {
            random_seek_input_key_list.push_back(cur_key);
        }
    }

    std::vector<IntentInfoAs> random_seek_key_list =
        keylist_random_select(random_seek_input_key_list, select_random_num, random_type);

    // merge
    seek_key_list.insert(seek_key_list.end(),
            random_seek_key_list.begin(), random_seek_key_list.end());

    return seek_key_list;
}

std::vector<IntentInfoAs> FeedProxyProcessModule::keylist_random_select(
        std::vector<IntentInfoAs>& input_key_list,
        const uint32_t key_select_num, const uint32_t random_type) {

    // 返回按score随机输出key_list
    std::vector<IntentInfoAs> random_seek_key_list;

    // 检查输入是否合法
    if (input_key_list.size() == 0) {
        CDEBUG_LOG("input_key_list is empty");
        return random_seek_key_list;
    } else if (key_select_num == 0) {
        CDEBUG_LOG("key_num for winfo_seek is set zero");
        return random_seek_key_list;
    } else if (input_key_list.size() < key_select_num) {
        CDEBUG_LOG("input_key_list.size()[%u] less than key_select_num[%u], so return input",
                input_key_list.size(), key_select_num);
        return input_key_list;
    }

    float total_select_score = 0.0;
    for (uint32_t i = 0; i < input_key_list.size(); ++i) {
        // set select_score
        if (random_type == SCORE_RANDOM) {
            input_key_list[i].select_score = input_key_list[i].score;
        } else if (random_type == INTENTQ_RANDOM) {
            input_key_list[i].select_score = input_key_list[i].intent_q;
        } else if (random_type == RSQ_RANDOM) {
            input_key_list[i].select_score = input_key_list[i].rsq;
        } else if (random_type == PVR_RANDOM) {
            input_key_list[i].select_score = input_key_list[i].pvr;
        } else {
            input_key_list[i].select_score = input_key_list[i].score;
        }
        //sum score
        total_select_score += input_key_list[i].select_score;
    }

    CDEBUG_LOG("keylist_random: input_key_num[%u], total_select_score[%f]",
            input_key_list.size(), total_select_score);

    float random_up = total_select_score;
    for (uint32_t i = 0; (i < key_select_num) && (abs(random_up) > 1e-6); ++i) {
        // 设置随机种子（按时间）
        srand(time(0));
        float rand_num = random_up * (std::rand() / (float) (RAND_MAX));
        if (g_switches_on(bda_test_with_no_random)) {
            rand_num = input_key_list[0].select_score;
            CDEBUG_LOG("bda_test, rand_num[%f], i_Value[%u]", rand_num, i);
        }
        CDEBUG_LOG("score_random, random_up[%f], rand_num[%f], i_value[%u]",
                random_up, rand_num, i);
        // 遍历 input_list中尚未选中的key
        for (uint32_t j = 0; j < input_key_list.size() - i; j++) {
            if (rand_num <= input_key_list[j].select_score) {
                random_up = random_up - input_key_list[j].select_score;
                // 满足条件 交换 符合要求的key依次放入末端
                IntentInfoAs ex_key = input_key_list[j];
                input_key_list[j] = input_key_list[input_key_list.size() - i - 1];
                input_key_list[input_key_list.size() - i - 1] = ex_key;
                CDEBUG_LOG("rand_up[%f], j[%u], rand_num[%f], cur_key[%lu] cur_score[%f]",
                        random_up, j, rand_num,
                        input_key_list[j].query_sign,
                        input_key_list[j].select_score);
                break;
            }
            CDEBUG_LOG("rand_num[%f], cur_q[%f], j_value[%u]",
                    rand_num, input_key_list[j].select_score, j);
            rand_num = rand_num - input_key_list[j].select_score;
        }
        // 选取Key
        if ((input_key_list.size() >= i + 1) && (i >= 0)) {
            IntentInfoAs select_key = input_key_list[input_key_list.size() - i - 1];
            random_seek_key_list.push_back(select_key);
        }
    }
    return random_seek_key_list;
}

bool FeedProxyProcessModule::merge_lookalike_by_kw_otpa(
        const std::vector<kaiwu::kaiwu4nad::UserProfile>& kw_lookalike_crowds,
        feed::feedproxy::FeedInfo* feed_info)
{
    CDEBUG_LOG("start to merge lookalike info");
    int kw_lookalike_crowds_size = kw_lookalike_crowds.size();
    int lal_crowd_num = 0;
    int kw_crowd_idx = 0;
    const static int MAX_CROWD_NUM = 10000;
    while (lal_crowd_num < MAX_CROWD_NUM) {
        // add one lal item from kw
        while (kw_crowd_idx < kw_lookalike_crowds_size) {
            const kaiwu::kaiwu4nad::UserProfile& kw_lookalike_item =
                kw_lookalike_crowds[kw_crowd_idx];
            uint64_t tag_id = kw_lookalike_item.tag_id();
            feed::LooklikeInfo * feed_looklike_item =
                feed_info->add_looklike_crowds();
            if (feed_looklike_item == NULL) {
                break;
            }
            feed_looklike_item->set_id(tag_id);
            feed_looklike_item->set_source(OtpaSourceType(USER_UPLOAD_KAIWU_ONLY));
            CDEBUG_LOG("feedbs_req insert lookalike info idx[%d], id=[%lu], source=[%u]",
                    lal_crowd_num,
                    feed_looklike_item->id(),
                    feed_looklike_item->source());
            lal_crowd_num++;
            kw_crowd_idx++;
            break;
        }
        if (kw_crowd_idx >= kw_lookalike_crowds_size) {
            break;
        }
    }
    return true;
}

bool FeedProxyProcessModule::merge_lookalike_by_kw_otpa_new(
        im::remix::QueryContext* q_ctx,
        const std::vector<kaiwu::kaiwu4nad::UserProfile>& kw_lookalike_crowds,
        feed::feedproxy::FeedInfo* feed_info)
{
    CDEBUG_LOG("merge_lookalike_by_kw_otpa_new: start to merge lookalike info");
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    int kw_lookalike_crowds_size = kw_lookalike_crowds.size();

    std::set<uint64_t> kw_otpa_intersect_set;
    if (g_switches_on(enable_yifang_crowdid_from_xbox) && td.yifang_crowdid_list.size() > 0){
        CDEBUG_LOG("start get yifang crowdid from xbox");
        for (int i = 0; i < td.yifang_crowdid_list.size(); i++){
            feed::LooklikeInfo * feedbs_looklike_item =
                feed_info->add_looklike_crowds();
            if (feedbs_looklike_item == NULL) {
                break;
            }
            feedbs_looklike_item->set_id(td.yifang_crowdid_list[i]);
            feedbs_looklike_item->set_source(OtpaSourceType(USER_UPLOAD_KAIWU_FEEDS));
            
            kw_otpa_intersect_set.insert(td.yifang_crowdid_list[i]);
            CDEBUG_LOG("kw_otpa_intersect_set insert yifang crowdid from xbox [%lu]", td.yifang_crowdid_list[i]);
        }
    }

    // insert all intersection first
    int lal_crowd_num = 0;
    int kw_crowd_idx = 0;
    const static int MAX_CROWD_NUM = 10000;
    while (lal_crowd_num < MAX_CROWD_NUM) {
        // add one lal item from kw
        while (kw_crowd_idx < kw_lookalike_crowds_size) {
            const kaiwu::kaiwu4nad::UserProfile& kw_lookalike_item =
                kw_lookalike_crowds[kw_crowd_idx];
            uint64_t tag_id = kw_lookalike_item.tag_id();
            if (kw_otpa_intersect_set.find(tag_id)
                    != kw_otpa_intersect_set.end()) {
                CDEBUG_LOG("otpa has same id[%lu] with otpa", tag_id);
                kw_crowd_idx++;
                continue;
            }
            feed::LooklikeInfo * feed_looklike_item =
                feed_info->add_looklike_crowds();
            if (feed_looklike_item == NULL) {
                break;
            }
            feed_looklike_item->set_id(tag_id);
            feed_looklike_item->set_source(OtpaSourceType(USER_UPLOAD_KAIWU_ONLY));
            CDEBUG_LOG("feedbs_req insert lookalike info idx[%d], id=[%lu], source=[%u]",
                    lal_crowd_num,
                    feed_looklike_item->id(),
                    feed_looklike_item->source());
            lal_crowd_num++;
            kw_crowd_idx++;
            break;
        }
        if (kw_crowd_idx >= kw_lookalike_crowds_size) {
            break;
        }
    }
    return true;
}

///////////////pamixer///////////////////
void FeedProxyProcessModule::add_kt_feature(QueryContext* q_context,
    feed::feedproxy::PamixerInfo* pamixer_info) {
    uint64_t sign;
    uint32_t sign1;
    uint32_t sign2;
    ThreadData& td = TD(q_context);
    const aspreq_data_t& aspreq = td.aspreq_data;

    // query
    pa::dsp::interface::KtFeature* item = pamixer_info->add_keyword_list();
    if (!item) {
        CFATAL_LOG("item is null");
        return;
    }
    pa::dsp::interface::Feature* fea = item->mutable_feature();
    if (!fea) {
        CFATAL_LOG("fea is null");
        return;
    }
    item->set_type(pa::dsp::interface::FEEDAS_KEYWORD);
    fea->set_content(aspreq.original_query);
    creat_sign_fs64(
        const_cast<char*>(aspreq.original_query), fea->content().size(), &sign1, &sign2);
    sign = ((static_cast<uint64_t>(sign1)) << 32) + sign2;
    fea->set_sign(sign);
    return;
}

void FeedProxyProcessModule::add_ad_filter(
    im::remix::QueryContext* q_context, feed::feedproxy::PamixerInfo* pamixer_info) {
    // 下发数据，闪投有自己的策略做展现控制
    // 下发所有用户点了不喜欢的idea_id，包括闪投和FeedBs的
    const aspreq_data_t& aspreq_data = TD(q_context).aspreq_data;
    ReqProcessQueryCtx* req_process_q_ctx =
        dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_context, ReqProcessModule));
    if (req_process_q_ctx && !aspreq_data.user_dislike_ad.empty()) {
        bsl::ResourcePool* p_resource_pool = req_process_q_ctx->get_p_resource_pool();
        try {
            bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
            bsl::var::IVar& ivar = jd.deserialize(aspreq_data.user_dislike_ad.c_str());
            if (ivar.is_null() || ivar["ad"].is_null()) {
                CWARNING_LOG("process user_dislike_ad json[%s] fail for null json or null ad",
                        aspreq_data.user_dislike_ad.c_str());
            } else {
                bsl::var::IVar& ad_ivar = ivar["ad"];
                for (uint32_t ad_index = 0; ad_index < ad_ivar.size(); ++ad_index) {
                    bsl::var::IVar& ad = ad_ivar[ad_index];
                    if (ad["idid"].is_null() || ad["uid"].is_null()) {
                        CDEBUG_LOG("No idid or uid found in json[%s]", aspreq_data.user_dislike_ad.c_str());
                        continue;
                    }
                    pa::dsp::interface::AdFilter_UserDislikeFilter* user_dislike_filter
                        = pamixer_info->mutable_ad_filter()->mutable_user_dislike_filter();
                    pa::dsp::interface::AdFilter_UserDislikeFilter_UserDislikeData* data
                        = user_dislike_filter->add_user_dislike_list();
                    data->set_idea_id(ad["idid"].to_uint64());
                    data->set_user_id(ad["uid"].to_uint64());
                    CDEBUG_LOG("send user dislike idea %llu, user %llu",
                        (unsigned long long)data->idea_id(), (unsigned long long)data->user_id());
                }
            }
        }  catch (const bsl::Exception& cre) {
            CWARNING_LOG("except:%s", cre.what());
            CWARNING_LOG("except:%s", cre.stack());
        } catch (...) {
            CWARNING_LOG("process user_dislike_ad json[%s] fail for sth except happened",
                aspreq_data.user_dislike_ad.c_str());
        }
    }
}

void FeedProxyProcessModule::add_shown_adinfo(
    im::remix::QueryContext* q_context, feed::feedproxy::PamixerInfo* pamixer_info) {
    CHECK_NULL_VOID(q_context && pamixer_info);
    pa::dsp::interface::AdFilter_ShownAdFilter* shown_ad_filter
        = pamixer_info->mutable_ad_filter()->mutable_shown_ad_filter();
    CHECK_NULL_VOID(shown_ad_filter);
    ReqProcessQueryCtx* req_q_ctx =
        dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_context, ReqProcessModule));
    if (req_q_ctx == NULL) {
        CFATAL_LOG("req_q_ctx is null");
        return;
    }
    std::vector<ShownAdInfo>& asp_list = req_q_ctx->get_shown_adinfo_list();
    for (std::vector<ShownAdInfo>::iterator it = asp_list.begin();
                it != asp_list.end(); it++) {
        pa::dsp::interface::AdFilter_ShownAdFilter_ShownAd* ad
            = shown_ad_filter->add_aspreq_showninfo_list();
        set_shown_adinfo(ad, *it);
    }

    if (TD(q_context).is_uc_freq_succ) {
        UserCenterProcessQueryCtx* uc_ctx =
            dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_context, UserCenterProcessModule));
        if (uc_ctx == NULL) {
            CFATAL_LOG("upin_q_ctx or uc_ctx is null");
            return;
        }
        std::vector<ShownAdInfo>& upin_list = uc_ctx->get_shown_adinfo_list();
        for (std::vector<ShownAdInfo>::iterator it = upin_list.begin();
                    it != upin_list.end(); it++) {
            pa::dsp::interface::AdFilter_ShownAdFilter_ShownAd* ad
                = shown_ad_filter->add_upin_asplog_list();
            set_shown_adinfo(ad, *it);
        }
    }
}

void FeedProxyProcessModule::set_shown_adinfo(
    pa::dsp::interface::AdFilter_ShownAdFilter_ShownAd* ad, ShownAdInfo& adinfo) {
    if (adinfo.user_id != 0) {
        ad->set_user_id(adinfo.user_id);
    }
    if (adinfo.plan_id != 0) {
        ad->set_plan_id(adinfo.plan_id);
    }
    if (adinfo.winfo_id != 0) {
        ad->set_winfo_id(adinfo.winfo_id);
    }
    if (adinfo.idea_id != 0) {
        ad->set_idea_id(adinfo.idea_id);
    }
    for (size_t i = 0; i < adinfo.product_list.size(); i++) {
        ad->add_product_id(adinfo.product_list[i]);
    }
    if (adinfo.time != 0) {
        ad->set_time(adinfo.time);
    }
    if (g_switches_on(enable_pat_clk_product)) {
        ad->set_is_click(adinfo.is_click);
        CDEBUG_LOG("pamixer add shown_adinfo: user[%lu], winfo[%lu], idea[%lu],\
            product_list[%lu], time[%u], is_click[%d], plan[%lu]", adinfo.user_id, adinfo.winfo_id,
            adinfo.idea_id, adinfo.product_list.size(), adinfo.time, adinfo.is_click, adinfo.plan_id);
    }
    CDEBUG_LOG("pamixer add shown_adinfo: user[%lu], plan[%lu], winfo[%lu], idea[%lu],\
        product_list[%lu], time[%u]", adinfo.user_id, adinfo.plan_id, adinfo.winfo_id,
        adinfo.idea_id, adinfo.product_list.size(), adinfo.time);
}

#define SET_ATTR_IF_EXISTS(A, B, attr)                      \
   do {                                                     \
        if (A->has_##attr()) {                              \
            B->set_##attr(A->attr());                       \
        }                                                   \
   } while (0)

#define SET_ATTR_IF_EXISTS_WITH_CAST(A, B, attr, type)      \
   do {                                                     \
        if (A->has_##attr()) {                              \
            B->set_##attr(static_cast<type>(A->attr()));    \
        }                                                   \
   } while (0)

static void copy_openid_property(
    const uap::proto::dmp::UserFeature::UserProfile::ProfileTag::OpenidProperty* src,
    pa::dsp::interface::OpenidProperty* dst) {
    SET_ATTR_IF_EXISTS(src, dst, has_good);
    for (int idx = 0; idx < src->pa_property_list_size(); ++idx) {
        pa::dsp::interface::OpenidProperty::PaProperty* property_dst =
            dst->add_pa_property_list();
        if (property_dst == NULL) {
            break;
        }
        const uap::proto::dmp::UserFeature::UserProfile::ProfileTag::OpenidProperty::PaProperty* property_src =
            &src->pa_property_list(idx);
        if (property_src == NULL) {
            break;
        }
        SET_ATTR_IF_EXISTS(property_src, property_dst, timestamp);
        SET_ATTR_IF_EXISTS(property_src, property_dst, good_id);
        SET_ATTR_IF_EXISTS(property_src, property_dst, brand_id);
        SET_ATTR_IF_EXISTS(property_src, property_dst, city_id);
        SET_ATTR_IF_EXISTS(property_src, property_dst, region_id);
        SET_ATTR_IF_EXISTS(property_src, property_dst, category_id);
        SET_ATTR_IF_EXISTS(property_src, property_dst, user_class);
        SET_ATTR_IF_EXISTS(property_src, property_dst, bhv_type);
        SET_ATTR_IF_EXISTS(property_src, property_dst, good_weight);
        SET_ATTR_IF_EXISTS(property_src, property_dst, price);
        SET_ATTR_IF_EXISTS(property_src, property_dst, depart_id);
        SET_ATTR_IF_EXISTS(property_src, property_dst, dest_id);
        SET_ATTR_IF_EXISTS(property_src, property_dst, url);
        SET_ATTR_IF_EXISTS_WITH_CAST(property_src, property_dst, trade_id,
             pa::dsp::interface::OpenidProperty_PaProperty_TradeID);
    }

}

static void copy_user_profile(
    const kaiwu::kaiwu4nad::UserProfile* src, pa::dsp::interface::UserProfile* dst) {

    SET_ATTR_IF_EXISTS(src, dst, tag_id);
    SET_ATTR_IF_EXISTS(src, dst, weight);
    SET_ATTR_IF_EXISTS_WITH_CAST(src, dst, source,
            pa::dsp::interface::UserProfile_OpenIDSource);
    SET_ATTR_IF_EXISTS_WITH_CAST(src, dst, id_product_type,
            pa::dsp::interface::UserProfile_IDProductType);
    SET_ATTR_IF_EXISTS(src, dst, timestamp);
    // add property_openid
    if (src->has_openid_property()) {
        pa::dsp::interface::OpenidProperty* openid_property = dst->mutable_openid_property();
        copy_openid_property(&(src->openid_property()), openid_property);
    }
    if (g_switches_on(pa_rules_words_from_kaiwu4nad) && (src->rule_ei_id_size() > 0)) {
        for (size_t idx = 0; idx < src->rule_ei_id_size(); ++idx) {
            dst->add_rule_word_sign(src->rule_ei_id(idx));
        }
        CDEBUG_LOG("kaiwu tag rules size = [%d]", dst->rule_word_sign_size());
    }
}

static void copy_ei_query(
    const kaiwu::kaiwu4nad::EIQueryItem* src, pa::dsp::interface::EIQueryItem* dst) {
    SET_ATTR_IF_EXISTS(src, dst, ei_id);
    SET_ATTR_IF_EXISTS(src, dst, query);
    SET_ATTR_IF_EXISTS(src, dst, query_sign);
    SET_ATTR_IF_EXISTS(src, dst, behavior_type);
    SET_ATTR_IF_EXISTS(src, dst, weight);
    SET_ATTR_IF_EXISTS(src, dst, partial_match_score);
    SET_ATTR_IF_EXISTS(src, dst, behavior_source);
    SET_ATTR_IF_EXISTS(src, dst, timestamp);
    SET_ATTR_IF_EXISTS(src, dst, property_weight_sum);
}

static void copy_user_query(const kaiwu::kaiwu4nad::QueryItem* src, pa::dsp::interface::QueryItem* dst) {
    SET_ATTR_IF_EXISTS(src, dst, timestamp);
    SET_ATTR_IF_EXISTS(src, dst, query);
}

#undef SET_ATTR_IF_EXISTS
#undef SET_ATTR_IF_EXISTS_WITH_CAST

void FeedProxyProcessModule::add_kaiwu_features(
    im::remix::QueryContext* q_context, feed::feedproxy::PamixerInfo* pamixer_info) {
    CHECK_NULL_VOID(q_context && pamixer_info);
    KaiwuProcessQueryCtx* kaiwu_ctx =
        dynamic_cast<KaiwuProcessQueryCtx*>(GET_MODULE_CONTEXT(q_context, KaiwuProcessModule));
    if (kaiwu_ctx == NULL) {
        return;
    }
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_context, IntentServiceProcessModule));
    if (intent_ctx == NULL) {
        CFATAL_LOG("intent ctx is null");
        return;
    }
    ThreadData& td = TD(q_context);
    // kaiwu_rt_tags
    for (std::vector<kaiwu::kaiwu4nad::UserProfile>::const_iterator
        it = kaiwu_ctx->_pa_rt_tags.begin(); it != kaiwu_ctx->_pa_rt_tags.end(); ++it) {
        pa::dsp::interface::UserProfile* profile = pamixer_info->add_kaiwu_rt_tags();
        copy_user_profile(&(*it), profile);
    }
    CDEBUG_LOG("kaiwu_rt_tags size [%d]", pamixer_info->kaiwu_rt_tags_size());

    // kaiwu_it_tags
    for (std::vector<kaiwu::kaiwu4nad::UserProfile>::const_iterator
        it = kaiwu_ctx->_pa_it_tags.begin(); it != kaiwu_ctx->_pa_it_tags.end(); ++it) {
        pa::dsp::interface::UserProfile* profile = pamixer_info->add_kaiwu_it_tags();
        copy_user_profile(&(*it), profile);
    }
    CDEBUG_LOG("kaiwu_it_tags size [%d]", pamixer_info->kaiwu_it_tags_size());

    // kaiwu_lookalike_crowds
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        if (g_switches_on(looklike_black_srcids_on)) {
            const std::string& lk_blk_srcids = PD()->global_params_conf->looklike_black_srcids();
            int src_id = TD(q_context).aspreq_data.src_id[0];
            if (!is_src_in_config(lk_blk_srcids, src_id)){
                CDEBUG_LOG("src_id[%d] not in looklike_black_srcids", src_id);
                for (std::vector<kaiwu::kaiwu4nad::UserProfile>::const_iterator
                    it = intent_ctx->_looklike_crowds.begin(); it != intent_ctx->_looklike_crowds.end(); ++it) {
                    pa::dsp::interface::UserProfile* profile = pamixer_info->add_kaiwu_lookalike_crowds();
                    copy_user_profile(&(*it), profile);
                }
            }
            CDEBUG_LOG("kaiwu_lookalike_crowds size [%d]", pamixer_info->kaiwu_lookalike_crowds_size());
        } else {
            for (std::vector<kaiwu::kaiwu4nad::UserProfile>::const_iterator
                it = intent_ctx->_looklike_crowds.begin(); it != intent_ctx->_looklike_crowds.end(); ++it) {
                pa::dsp::interface::UserProfile* profile = pamixer_info->add_kaiwu_lookalike_crowds();
                copy_user_profile(&(*it), profile);
            }
            CDEBUG_LOG("kaiwu_lookalike_crowds size [%d]", pamixer_info->kaiwu_lookalike_crowds_size());
        }

        // kaiwu_kt_list
        for (std::vector<kaiwu::kaiwu4nad::EIQueryItem>::const_iterator
            it = intent_ctx->_pa_kt_list.begin(); it != intent_ctx->_pa_kt_list.end(); ++it) {
            pa::dsp::interface::EIQueryItem* item = pamixer_info->add_kaiwu_kt_list();
            copy_ei_query(&(*it), item);
        }
        CDEBUG_LOG("kaiwu_kt_list size [%d]", pamixer_info->kaiwu_kt_list_size());

        // pa_user_profile
        if (g_switches_on(pa_openid_property_from_kaiwu4nad)) {
            for (std::vector<kaiwu::kaiwu4nad::UserProfile>::const_iterator
                it = intent_ctx->_pa_user_profile.begin(); it != intent_ctx->_pa_user_profile.end(); ++it) {
                pa::dsp::interface::UserProfile* profile = pamixer_info->add_pa_user_profile();
                copy_user_profile(&(*it), profile);
            }
            CDEBUG_LOG("kaiwu_pa_user_profile_list size [%d]", pamixer_info->pa_user_profile_size());
        }
        // push pa_user_query to wise query
        if (g_switches_on(pa_add_kaiwu_query)) {
            for (std::vector<kaiwu::kaiwu4nad::QueryItem>::const_iterator
                it = intent_ctx->_pa_user_query.begin(); it != intent_ctx->_pa_user_query.end(); ++it) {
                pa::dsp::interface::QueryItem* query_item = pamixer_info->add_wise_query();
                copy_user_query(&(*it), query_item);
            }
            CDEBUG_LOG("kaiwu_pa_user_query size [%d]", pamixer_info->wise_query_size());
        }
    } else {
        if (g_switches_on(looklike_black_srcids_on)) {
            const std::string& lk_blk_srcids = PD()->global_params_conf->looklike_black_srcids();
            int src_id = TD(q_context).aspreq_data.src_id[0];
            if (!is_src_in_config(lk_blk_srcids, src_id)){
                CDEBUG_LOG("src_id[%d] not in looklike_black_srcids", src_id);
                for (std::vector<kaiwu::kaiwu4nad::UserProfile>::const_iterator
                    it = kaiwu_ctx->_looklike_crowds.begin(); it != kaiwu_ctx->_looklike_crowds.end(); ++it) {
                    pa::dsp::interface::UserProfile* profile = pamixer_info->add_kaiwu_lookalike_crowds();
                    copy_user_profile(&(*it), profile);
                }
            }
            CDEBUG_LOG("kaiwu_lookalike_crowds size [%d]", pamixer_info->kaiwu_lookalike_crowds_size());
        } else {
            for (std::vector<kaiwu::kaiwu4nad::UserProfile>::const_iterator
                it = kaiwu_ctx->_looklike_crowds.begin(); it != kaiwu_ctx->_looklike_crowds.end(); ++it) {
                pa::dsp::interface::UserProfile* profile = pamixer_info->add_kaiwu_lookalike_crowds();
                copy_user_profile(&(*it), profile);
            }
            CDEBUG_LOG("kaiwu_lookalike_crowds size [%d]", pamixer_info->kaiwu_lookalike_crowds_size());
        }

        // kaiwu_kt_list
        for (std::vector<kaiwu::kaiwu4nad::EIQueryItem>::const_iterator
            it = kaiwu_ctx->_pa_kt_list.begin(); it != kaiwu_ctx->_pa_kt_list.end(); ++it) {
            pa::dsp::interface::EIQueryItem* item = pamixer_info->add_kaiwu_kt_list();
            copy_ei_query(&(*it), item);
        }
        CDEBUG_LOG("kaiwu_kt_list size [%d]", pamixer_info->kaiwu_kt_list_size());

        // pa_user_profile
        if (g_switches_on(pa_openid_property_from_kaiwu4nad)) {
            for (std::vector<kaiwu::kaiwu4nad::UserProfile>::const_iterator
                it = kaiwu_ctx->_pa_user_profile.begin(); it != kaiwu_ctx->_pa_user_profile.end(); ++it) {
                pa::dsp::interface::UserProfile* profile = pamixer_info->add_pa_user_profile();
                copy_user_profile(&(*it), profile);
            }
            CDEBUG_LOG("kaiwu_pa_user_profile_list size [%d]", pamixer_info->pa_user_profile_size());
        }
        // push pa_pc_query to pc query, pc_wise_query to wise_query
        if (g_switches_on(pa_add_kaiwu_query)) {
            for (std::vector<kaiwu::kaiwu4nad::QueryItem>::const_iterator 
                it = kaiwu_ctx->_pa_pc_query.begin(); it != kaiwu_ctx->_pa_pc_query.end(); ++it) {
                pa::dsp::interface::QueryItem* query_item = pamixer_info->add_pc_query();
                copy_user_query(&(*it), query_item);
            }
            for (std::vector<kaiwu::kaiwu4nad::QueryItem>::const_iterator
                it = kaiwu_ctx->_pa_wise_query.begin(); it != kaiwu_ctx->_pa_wise_query.end(); ++it) {
                pa::dsp::interface::QueryItem* query_item = pamixer_info->add_wise_query();
                copy_user_query(&(*it), query_item);
            }
            CDEBUG_LOG("kaiwu_pa_user_query size [%d][%d]", 
                    pamixer_info->pc_query_size(), pamixer_info->wise_query_size());
        }
    }
}

void FeedProxyProcessModule::add_intent_keywords(im::remix::QueryContext* q_context,
        feed::feedproxy::PamixerInfo* pamixer_info) {

    if (q_context == NULL || pamixer_info == NULL) {
        CWARNING_LOG("use null pointer: q_context or pamixer_info");
        return;
    }
    ThreadData& td = TD(q_context);
    std::vector<intent_package_info_t>::const_iterator it = td.intent_info_list.begin();
    for (; it != td.intent_info_list.end(); it++) {
        pa::dsp::interface::IntentPackageInfo* intent_info =
                pamixer_info->add_intent_keywords_info_list();
        intent_info->set_package_name_sign(it->package_name_sign);
        intent_info->set_query(it->query);
        intent_info->set_type(it->type);
        intent_info->set_rank(it->rank);
        intent_info->set_weight(it->weight);
        CDEBUG_LOG("pa: intent keyword add sign[%lu], query[%s] tyep[%u] rank[%u] weight[%f]",
                intent_info->package_name_sign(),
                intent_info->query().c_str(),
                intent_info->type(),
                intent_info->rank(),
                intent_info->weight());
    }

   CDEBUG_LOG("add total %u intent keyword info into pamixer_info",
                       pamixer_info->intent_keywords_info_list_size());
    return;
}

void FeedProxyProcessModule::add_as_intent_keywords(im::remix::QueryContext* q_context,
        feed::feedproxy::PamixerInfo* pamixer_info) {

    if (q_context == NULL || pamixer_info == NULL) {
        CWARNING_LOG("use null pointer: q_context or pamixer_info");
        return;
    }
    ThreadData& td = TD(q_context);
    std::vector<IntentInfoAs>::const_iterator it = td.intent_keyword_list.begin();
    for (; it != td.intent_keyword_list.end(); it++) {
        pa::dsp::interface::IntentPackageInfo* intent_info =
                pamixer_info->add_intent_keywords_info_list();
        intent_info->set_package_name_sign(it->query_sign);
        intent_info->set_query(it->query);
        intent_info->set_type(it->branch);
        intent_info->set_rank(it->rank);
        intent_info->set_weight(1.0);
        CDEBUG_LOG("pa: intent keyword add sign[%lu], query[%s] type[%u] rank[%u] weight[%f]",
                intent_info->package_name_sign(),
                intent_info->query().c_str(),
                intent_info->type(),
                intent_info->rank(),
                intent_info->weight());
    }
    CDEBUG_LOG("add total %u intent keyword info into pamixer_info",
            pamixer_info->intent_keywords_info_list_size());

    return;
}

void FeedProxyProcessModule::add_search_keyword(im::remix::QueryContext* q_context,
        feed::feedproxy::PamixerInfo* pamixer_info) {

    if (q_context == NULL || pamixer_info == NULL) {
        CWARNING_LOG("use null pointer: q_context or pamixer_info");
        return;
    }
    ThreadData& td = TD(q_context);
    std::vector<IntentInfoAs>::const_iterator it = td.search_keyword_list.begin();
    for (; it != td.search_keyword_list.end(); it++) {
        pa::dsp::interface::IntentInfo* intent_info = pamixer_info->add_search_keyword_list();
        intent_info->set_query_sign(it->query_sign);
        intent_info->set_query(it->query);
        intent_info->set_branch(it->branch);
        intent_info->set_time_type(it->time_type);
        intent_info->set_rank(it->rank);
        intent_info->set_score(it->score);
        intent_info->set_intent_q(it->intent_q);
        intent_info->set_intent_level(it->intent_level);
        intent_info->set_pvr(it->pvr);
        intent_info->set_rsq(it->rsq);
        CDEBUG_LOG("pa: search keyword list add sign[%llu] query[%s] branch[%u] time_type[%u]",
            intent_info->query_sign(), intent_info->query().c_str(), intent_info->branch(), intent_info->time_type());
    }
    CDEBUG_LOG("add total %u seach keyword list", pamixer_info->search_keyword_list_size());
}

/**
 * upin 兴趣特征
 * */
void FeedProxyProcessModule::add_upin_interest(im::remix::QueryContext* q_context,
        feed::feedproxy::PamixerInfo* pamixer_info) {
    CHECK_NULL_VOID(pamixer_info && q_context);
    UpinProcessQueryCtx* upin_ctx = dynamic_cast<UpinProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_context, UpinProcessModule));
    if (upin_ctx == NULL) {
        return;
    }
    ThreadData& td = TD(q_context);
    // id 去重的set
    std::set<uint64_t> interest_dedup_set;
    const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
    // request 加入厄里斯兴趣
    for (uint32_t idx = 0; idx < wise_dt_attr_info.dt_interest_vector.size(); idx++) {
        uint64_t interest_id = wise_dt_attr_info.dt_interest_vector[idx].id;
        uint32_t interest_q = DEFAULT_INTEREST_Q;
        uint32_t i_weight = 0;
        i_weight = wise_dt_attr_info.dt_interest_vector[idx].weight;
        // 跳过重复id
        if (interest_dedup_set.find(interest_id) != interest_dedup_set.end()) {
            CDEBUG_LOG("upin interest_id:[%lu] already exists, dedup", interest_id);
            continue;
        }
        pa::dsp::interface::InterestInfo* interest_info = pamixer_info->add_ori_interests();
        if (interest_info == NULL) {
            break;
        }
        interest_info->set_id(interest_id);
        interest_info->set_weight(i_weight);
        CDEBUG_LOG("upin set interest_id[%lu], weight[%u]", interest_id, i_weight);
        interest_info->set_source(pa::dsp::interface::UPIN_INTEREST);
        CDEBUG_LOG("upin set interest_id[%lu], source[%u]",
                interest_id, interest_info->source());
        interest_dedup_set.insert(interest_id);
        CDEBUG_LOG("interest_dedup_set insert interest_id:[%lu]", interest_id);
        CDEBUG_LOG("no ratio interest id=%lu", interest_id);
    }
}

// 为PDSQ获取所需用户特征
int FeedProxyProcessModule::get_gs_wise_session_seq(im::remix::QueryContext *q_ctx,
        char* session_buf, int buf_len) {
    CHECK_WARNING_RETURN(q_ctx && session_buf);

    CDEBUG_LOG("Click info:buf_len=%d,ss_buf=%s", buf_len, session_buf);
    snprintf(session_buf, buf_len, "%s", "session_first");

    char en_seq[SESS_SEQBUF_SIZE] = { 0 };
    if (ctrstat_encode(en_seq, SESS_SEQBUF_SIZE, session_buf) == NULL) {
        CWARNING_LOG("encode gs_wise_session_seq failed");
        return -1;
    }

    snprintf(session_buf, SESS_SEQBUF_SIZE, "%s", en_seq);
    CDEBUG_LOG("get gs_wise_session_seq %s.", session_buf);
    return 0;
}

// 为PDSQ获取所需用户特征
int FeedProxyProcessModule::get_gs_wise_term_list(im::remix::QueryContext *q_ctx,
        char* session_buf, int buf_len, int need_num) {
    snprintf(session_buf, buf_len, "%s", "session_first");
    return 0;
}

bool FeedProxyProcessModule::is_legal_uas_edu(const uint64_t uas_edu) {
    if (uas_edu == UAS_EDU_GAOZHONG ||
        uas_edu == UAS_EDU_DAZHUAN ||
        uas_edu == UAS_EDU_DAXUE) {
        return true;
    }
    return false;
}

uint32_t FeedProxyProcessModule::get_kaiwu_edu_from_uas(const uint64_t uas_edu) {
    if (uas_edu == UAS_EDU_GAOZHONG) {
        return KAIWU_EDU_PROF_GAOZHONG;
    } else if (uas_edu == UAS_EDU_DAZHUAN) {
        return KAIWU_EDU_PROF_DAZHUAN;
    } else if (uas_edu == UAS_EDU_DAXUE) {
        return KAIWU_EDU_PROF_DAXUE;
    }
    return 0;
}

// 得到追打时间计算所用的指数 https://ku.baidu-int.com/d/889yvadMX1vyum
int FeedProxyProcessModule::entity_explore_num(uint32_t eshows, uint32_t explore_base_num, uint32_t explore_min_num, uint32_t explore_max_times) {
    uint32_t low_bound = 0;
    uint32_t high_bound = explore_base_num;
    for (int i = 0; i < explore_max_times; ++i) {
        if (low_bound <= eshows && eshows < high_bound) {
            return i;
        } else {
            low_bound = high_bound;
            high_bound += std::max(explore_min_num, explore_base_num / (i + 2));
        }
    }
    return explore_max_times;
}

// 计算追打时间 https://ku.baidu-int.com/d/889yvadMX1vyum
int FeedProxyProcessModule::get_entity_dedup_time_interval(uint32_t eshows, uint32_t explore_base_num, uint32_t explore_min_num,
        uint32_t explore_max_times, uint64_t max_exit_interval, uint64_t base_exit_interval) {
    int explore_num = entity_explore_num(eshows, explore_base_num, explore_min_num, explore_max_times);
    if (explore_num < 1) {
        return 0;
    }
    uint64_t time_interval = base_exit_interval;
    for (uint32_t i = 0; (i < explore_num - 1) && (time_interval < max_exit_interval); ++i) {
        time_interval *= 2;
    }
    return std::min(time_interval, max_exit_interval);
}

void FeedProxyProcessModule::parse_user_short_term_entity_to_exit(im::remix::QueryContext* q_ctx, ThreadData& td,
        const std::string& entity, uint64_t entity_sign, uint64_t last_eshow_time, uint32_t eshows) {
    CHECK_NULL_VOID(q_ctx);

    uint32_t explore_min_num = PD()->global_params_conf->entity_explore_min_num();
    uint32_t explore_base_num = PD()->global_params_conf->entity_explore_base_num();
    uint32_t explore_max_times = PD()->global_params_conf->entity_explore_max_times();
    uint64_t max_exit_interval = PD()->global_params_conf->entity_exit_max_time();
    uint64_t base_exit_interval = PD()->global_params_conf->entity_exit_base_time();

    // entity thr from xbox
    if (td.ue_entity_threshold_map.find(entity) != td.ue_entity_threshold_map.end()) {
        explore_base_num = td.ue_entity_threshold_map[entity];
        CDEBUG_LOG("find ue_entity_threshold_map entity[%s]:threshold[%d]", entity.c_str(), explore_base_num);
    }
    if (g_switches_on(enable_ue_threshold_monitor_zhuida)) {
        CDEBUG_LOG("add explore_base_num monitor: [%u]", explore_base_num);
        ubmonitor::monitor_record_general_value(q_ctx, explore_base_num * 1.0, "entity_explore_base_num", "user_experience");
    }

    td.entity_sign_eshow_times[entity_sign] = eshows;
    CDEBUG_LOG("put entity[%s] entity_sign[%lu]:eshows[%u] into entity_sign_eshow_times", entity.c_str(), entity_sign, eshows);
    uint64_t time_interval_entity = get_entity_dedup_time_interval(eshows, explore_base_num, explore_min_num,
                                                                   explore_max_times, max_exit_interval, base_exit_interval);
    uint64_t cur_time = td.feedas_cur_time;
    if (FLAGS_bda_test) {
        cur_time = 1556007566;
        CDEBUG_LOG("bda nodiff cur_time[%lu] for zhuida move down", cur_time);
    }
    if (cur_time < (last_eshow_time + time_interval_entity)) {
        CDEBUG_LOG("time compare: cur_time < last_eshow_time + time_interval_entity, entity[%s], entity_sign[%lu]",
                entity.c_str(), entity_sign);
        auto& filter_tags = td.ue_related_filt_info_table[ENTITY_EXPLORE_AND_EXIT_TYPE];
        filter_tags.emplace_back(std::to_string(entity_sign));
        td._zhuida_state_map[entity] = last_eshow_time + time_interval_entity;
    }
}

// ref: http://agroup.baidu.com/feedueg/md/article/4066846
void FeedProxyProcessModule::merge_personal_diversity_info(ThreadData& td, feed::feedproxy::CommonInfo& common_info,
        UserCenterProcessQueryCtx& uc_ctx) {

    if (g_switches_on(ue_related_filter)) {
        const std::string& novel_ue_independent_srcids = PD()->global_params_conf->novel_ue_independent_srcids();
        uint32_t src_id = td.aspreq_data.src_id[0];
        std::set<std::string> white_search_entity_tags;
        uint64_t cur_time = td.feedas_cur_time;
        uint64_t search_entity_interval_time = PD()->global_params_conf->search_entity_interval_time();
        uint64_t ad_entity_click_interval_time = PD()->global_params_conf->ad_entity_click_interval_time();
        float ad_entity_show_num_thr = static_cast<float>(PD()->global_params_conf->ad_entity_show_num_thr());
        float ad_entity_ctr_filter_thr = PD()->global_params_conf->ad_entity_ctr_filter_thr();
        for (int i = 0; i < td.user_intention_query_list.size(); i++) {
            const UserIntentionItem& cur_item = td.user_intention_query_list[i];
            uint64_t click_time = static_cast<uint64_t>(cur_item.click_timestamp);
            if (cur_time - click_time <= search_entity_interval_time && !FLAGS_bda_test) {
                white_search_entity_tags.insert(cur_item.entity);
                CDEBUG_LOG("add white search entity tag[%s]",
                           cur_item.entity.c_str());
            } else {
                CDEBUG_LOG("search entity tag[%s] not in search_entity_interval_time",
                           cur_item.entity.c_str());
            }
        }
        for (int i = 0; i < td.user_intention_ad_list.size(); i++) {
            const UserIntentionItem& cur_item = td.user_intention_ad_list[i];
            uint64_t click_timestamp = cur_item.click_timestamp;
            if (cur_time - click_timestamp <= ad_entity_click_interval_time && !FLAGS_bda_test) {
                CDEBUG_LOG("ad entity tag[%s] clicke time interval is less then thr skip zhuida",
                        cur_item.entity.c_str());
                continue;
            }
            float show = cur_item.show;
            float click = cur_item.click;
            if (show < 1) {
                CDEBUG_LOG("ad entity[%s] show[%f] less then 1", cur_item.entity.c_str(), show);
                continue;
            }
            float entity_ctr = click / show;
            if (show >= ad_entity_show_num_thr && entity_ctr <= ad_entity_ctr_filter_thr
                && white_search_entity_tags.find(cur_item.entity) == white_search_entity_tags.end()) {
                if (td.ue_related_filt_info_table.find(ENTITY_EXPLORE_AND_EXIT_TYPE) == td.ue_related_filt_info_table.end()) {
                    std::vector<std::string> filter_tags;
                    td.ue_related_filt_info_table[ENTITY_EXPLORE_AND_EXIT_TYPE] = filter_tags;
                }
                uint64_t entity_sign = get_creat_sign64(cur_item.entity.c_str());
                td.ue_related_filt_info_table[ENTITY_EXPLORE_AND_EXIT_TYPE].push_back(std::to_string(entity_sign));
                CDEBUG_LOG("usercenter entity filter add entity type[%u] entity [%s] entity_sign [%lu]",
                        ENTITY_EXPLORE_AND_EXIT_TYPE, cur_item.entity.c_str(), entity_sign);
            } else {
                CDEBUG_LOG("usercenter entity[%s] show[%f] click[%f] no need filter",
                        cur_item.entity.c_str(), show, click);
            }
        }
    }

    if (g_switches_on(ue_related_filter)) {
        const std::string& novel_ue_independent_srcids = PD()->global_params_conf->novel_ue_independent_srcids();
        uint32_t src_id = td.aspreq_data.src_id[0];
        uint64_t baping_entity_num = PD()->global_params_conf->baping_entity_num();
        uint64_t baping_entity_delete_th = PD()->global_params_conf->baping_entity_delete_th();
        std::vector<EntityEshowClickItem>& upin_entity_eshow_click_vec = uc_ctx.get_upin_entity_eshow_click_vec();
        sort(upin_entity_eshow_click_vec.begin(), upin_entity_eshow_click_vec.end(), entity_show_time_compare);
        std::map<std::string, uint32_t> entity_show_count;
        int count = 0;
        for (std::vector<EntityEshowClickItem>::iterator it = upin_entity_eshow_click_vec.begin();
            it != upin_entity_eshow_click_vec.end() && count < baping_entity_num; it++, count++) {
            std::string entity = it->entity;
            if (entity_show_count.find(entity) == entity_show_count.end()) {
                CDEBUG_LOG("add entity[%s]", entity.c_str());
                entity_show_count[entity] = 0;
            }
            entity_show_count[entity] += 1;
            CDEBUG_LOG("entity[%s] count[%u]", entity.c_str(), entity_show_count[entity]);
        }
        for (std::map<std::string, uint32_t>::iterator it = entity_show_count.begin();
             it != entity_show_count.end(); it++) {
            std::string entity = it->first;
            uint32_t entity_count = it->second;
            uint64_t entity_sign = get_creat_sign64(entity.c_str());
            if (entity_count >= baping_entity_delete_th) {
                td.ue_related_filt_info_table[ENTITY_EXPLORE_AND_EXIT_TYPE].push_back(std::to_string(entity_sign));
                CDEBUG_LOG("usercenter entity filter add entity type[%u] entity [%s] entity_sign [%lu] entity_count[%u]",
                        ENTITY_EXPLORE_AND_EXIT_TYPE, entity.c_str(), entity_sign, entity_count);
            } else {
                CDEBUG_LOG("no need entity filter entity type[%u] entity [%s] entity_sign [%lu] entity_count[%u]",
                        ENTITY_EXPLORE_AND_EXIT_TYPE, entity.c_str(), entity_sign, entity_count);
            }
        }
    }

    if (g_switches_on(ue_related_filter) && g_switches_on(usercenter_longterm_zhuida)) {
        const std::string& novel_ue_independent_srcids = PD()->global_params_conf->novel_ue_independent_srcids();
        uint32_t src_id = td.aspreq_data.src_id[0];
        std::unordered_set<std::string> search_entity_whitelist;
        uint64_t cur_time = td.feedas_cur_time;
        uint64_t search_entity_interval_time = PD()->global_params_conf->search_entity_interval_time();
        uint32_t longterm_zhuida_show_on_click_thr = PD()->global_params_conf->longterm_zhuida_show_on_click_thr();
        uint64_t click_entity_interval_time = PD()->global_params_conf->click_entity_interval_time();
        float longterm_zhuida_explore_prob = PD()->global_params_conf->longterm_zhuida_explore_prob();
        std::srand(cur_time);
        for (const UserIntentionItem& cur_item : td.user_intention_query_list) {
            if (cur_time - cur_item.click_timestamp <= search_entity_interval_time) {
                search_entity_whitelist.insert(cur_item.entity);
                CDEBUG_LOG("add search entity[%s] to the whitelist", cur_item.entity.c_str());
            }
        }
        for (const UserIntentionItem& cur_item : td.user_intention_ad_list) {
            bool to_delete = false;
            const float& show_on_click = cur_item.show_on_click;
            const uint32_t& click_timestamp = cur_item.click_timestamp;
            const uint32_t& show_timestamp = cur_item.show_timestamp;
            double prob = std::rand() / (double)RAND_MAX;
            to_delete = show_on_click >= longterm_zhuida_show_on_click_thr &&
                        show_timestamp >= click_timestamp && prob >= longterm_zhuida_explore_prob &&
                        show_timestamp - click_timestamp >= click_entity_interval_time &&
                        search_entity_whitelist.find(cur_item.entity) == search_entity_whitelist.end();
            if (to_delete) {
                if (td.ue_related_filt_info_table.find(ENTITY_EXPLORE_AND_EXIT_TYPE) ==
                    td.ue_related_filt_info_table.end()) {
                    std::vector<std::string> filter_tags;
                    td.ue_related_filt_info_table[ENTITY_EXPLORE_AND_EXIT_TYPE] = filter_tags;
                }
                uint64_t entity_sign = get_creat_sign64(cur_item.entity.c_str());
                td.ue_related_filt_info_table[ENTITY_EXPLORE_AND_EXIT_TYPE].push_back(std::to_string(entity_sign));
                CDEBUG_LOG("usercenter entity filter added entity type[%u] entity [%s] entity_sign [%lu]",
                       ENTITY_EXPLORE_AND_EXIT_TYPE, cur_item.entity.c_str(), entity_sign);
            }
        }
    }

    // ue related filter info to proxy  
    if (g_switches_on(ue_related_filter)) {
        std::map<uint32_t, std::vector<std::string> >& ue_related_filt_info_table =
            td.ue_related_filt_info_table;
        for (std::map<uint32_t, std::vector<std::string> >::iterator it = td.ue_related_filt_info_table.begin();
                it != td.ue_related_filt_info_table.end(); it++) {
            feed::feedproxy::UeRelatedInfo *ue_related_info = common_info.add_ue_related_info();
            uint32_t type = it->first;
            std::vector<std::string>& tags = it->second;
            ue_related_info->set_type(type);
            CDEBUG_LOG("add feedproxy_ue_related_info type[%u]", type);
            for (std::vector<std::string>::iterator tag_iter = tags.begin(); tag_iter != tags.end(); tag_iter++) {
                ue_related_info->add_tags(*tag_iter);
                CDEBUG_LOG("add feedproxy_ue_related_info tag[%s]", (*tag_iter).c_str());
            }
        }
    }
}

void FeedProxyProcessModule::execute_global_bid_adjustment(im::remix::QueryContext* q_ctx, advt_data_t* adv) {
    // 由于bs和as预估q不一致，可能需要抹掉bs的全局调价。根据feedindex传下来的as全局调价系数重新调价。
    // 注：如果bs调价系数为0，as调价系数不为0，则as调价不生效，即当前策略不支持仅在as调价。

#define EXECUTE_GLOBAL_BID_ADJUSTMENT_FOR_BID_NAME(bid_name) \
    do { \
        if (adv->global_bid_adjustment.advertiser_ori_bid().bid_name()) { \
            adv->bid_name = adv->global_bid_adjustment.advertiser_ori_bid().bid_name() * global_bid_ratio_as; \
        } \
    } while(0)

    CHECK_NULL_VOID(adv);
    const auto& global_bid_ratio_as = adv->global_bid_adjustment.as_ratio().global_bid_ratio();
    if (std::fabs(global_bid_ratio_as - DEFAULT_GLOBAL_BID_RATIO) > EPS) {
        CDEBUG_LOG("adv[%lu] before global_bid_adjustment at as: "
                "ocpc_bid[%u], deep_ocpc_bid[%u], auto_bid_upper_bound[%u], auto_bid_deep_upper_bound[%u]",
                adv->idea_id,
                adv->ocpc_bid, adv->deep_ocpc_bid, adv->auto_bid_upper_bound, adv->auto_bid_deep_upper_bound);

        EXECUTE_GLOBAL_BID_ADJUSTMENT_FOR_BID_NAME(ocpc_bid);
        EXECUTE_GLOBAL_BID_ADJUSTMENT_FOR_BID_NAME(deep_ocpc_bid);
        EXECUTE_GLOBAL_BID_ADJUSTMENT_FOR_BID_NAME(auto_bid_upper_bound);
        EXECUTE_GLOBAL_BID_ADJUSTMENT_FOR_BID_NAME(auto_bid_deep_upper_bound);

        CDEBUG_LOG("adv[%lu] after global_bid_adjustment at as with global_bid_ratio_as[%f]: "
                "ocpc_bid[%u], deep_ocpc_bid[%u], auto_bid_upper_bound[%u], auto_bid_deep_upper_bound[%u]",
                adv->idea_id, global_bid_ratio_as,
                adv->ocpc_bid, adv->deep_ocpc_bid, adv->auto_bid_upper_bound, adv->auto_bid_deep_upper_bound);

        adv->global_bid_adjustment.set_is_adjusted_at_as(true);
        ++TD(q_ctx).global_bid_adjustment_num;
    }
}

im::remix::remix_ret_t FeedProxyProcessModule::send_request(im::remix::QueryContext *q_ctx) {   
    im::remix::PbrpcModQueryContext* module_ctx =
        dynamic_cast<im::remix::PbrpcModQueryContext*>(this->get_self_context(q_ctx));
    if (module_ctx == NULL) {
        return im::remix::REMIX_ERROR; 
    }

    auto& td = TD(q_ctx);
    if (FLAGS_enable_besproxy_nanoservice && g_switches_on(enable_besproxy_nanoservice) 
            && (td.aspreq_data.qid_64 % uint64_t(1000)) < PD()->global_params_conf->enable_bsproxy_nanoservice_ratio()) {
        CDEBUG_LOG("send request td:%p:%p size[%lu] ctx:%p td:%p AsyncContext:%p env:%p", 
                &((dynamic_cast<DataManagerQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, DataManagerModule)))->_thread_data), 
                &td, module_ctx->_rpc_talk_ctx_vec.size(), 
                q_ctx, &td, td.besproxy_nanosvr_qctx.context(), td.besproxy_nanosvr_qctx.env()); 

        if (FLAGS_enable_sonar_trace && g_switches_on(enable_sonar_trace) && td.sonar_mgr) {
            td.sonar_mgr->client_begin(q_ctx, "besproxy");
            td.proxy_sonar_handler->enable(td.sonar_mgr->tracer_id());
            CDEBUG_LOG("setup sonar handler");
            setup_sonar_handler(td.besproxy_nanosvr_qctx.context(), td.proxy_sonar_handler);
        }

        td.besproxy_completion = bes::proxy::AServerNanoServiceManager::search<bes::proxy::BesProxyDescriptor>(
            module_ctx->_rpc_talk_ctx_vec[0].m_cntl, 
            dynamic_cast<feed::feedproxy::FeedProxyRequest*>(module_ctx->_rpc_talk_ctx_vec[0].m_request),
            dynamic_cast<feed::feedproxy::FeedProxyResponse*>(module_ctx->_rpc_talk_ctx_vec[0].m_response),
            NULL, &td.besproxy_nanosvr_qctx, q_ctx, &td);
        
        if (FLAGS_enable_sonar_trace && g_switches_on(enable_sonar_trace) && td.sonar_mgr) {
            td.sonar_mgr->client_end(q_ctx, "besproxy", get_self_context(q_ctx)->_proxy_ip, 0);
        }
        return im::remix::REMIX_GO_ON;
    }

    feed::feedproxy::FeedProxyService_Stub service_stub(module_ctx->_rpc_channel); 
    WRITE_LOG(UL_LOG_DEBUG, "send request size[%lu]", module_ctx->_rpc_talk_ctx_vec.size()); 
    if (FLAGS_enable_sonar_trace && g_switches_on(enable_sonar_trace) && td.sonar_mgr) {
        CDEBUG_LOG("setup sonar handler");
        td.sonar_mgr->client_begin(q_ctx, "besproxy");
    }
    for (size_t idx = 0; idx < module_ctx->_rpc_talk_ctx_vec.size(); idx++) { 
        service_stub.FeedProxyRpc(module_ctx->_rpc_talk_ctx_vec[idx].m_cntl, 
                dynamic_cast<feed::feedproxy::FeedProxyRequest*>(module_ctx->_rpc_talk_ctx_vec[idx].m_request), 
                dynamic_cast<feed::feedproxy::FeedProxyResponse*>(module_ctx->_rpc_talk_ctx_vec[idx].m_response), NULL);   
    }   
    if (FLAGS_enable_sonar_trace && g_switches_on(enable_sonar_trace) && td.sonar_mgr) {
        td.sonar_mgr->client_end(q_ctx, "besproxy", get_self_context(q_ctx)->_proxy_ip, 0);
    }
    return im::remix::REMIX_GO_ON; 
}

} // namespace feedas
} // namespace feed
#undef MOD_NAME
