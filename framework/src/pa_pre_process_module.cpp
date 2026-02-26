#include "pa_pre_process_module.h"
#include "pa_bdrp_process_module.h"
#include "remix_transport.h"
#include "feedas_thread_data.h"
#include "data_manager_module.h"
#include "req_process_module.h"
#include "kaiwu_process_module.h"
#include "intentservice_process_module.h"
#include "feedas_ubmonitor.h"
#include "feedas_gflags.h"
#include "feedas_defines.h"
#include "feedas_debugpf_api.h"
#include "pb_to_json.h"
#include "feedas_fengsui.h"
#include "pa_bdrp_device_updater.h"
#include "feed_traffic.pb.h"
#include "cmatch_utility.h"
#include <xbuiltin/DictV2.h>
#include "scope_guard.h"
#include <base/strings/string_number_conversions.h>
#include <base/strings/string_util.h>
#include <base/string_splitter.h>
#include <openssl/bio.h>
#include <openssl/buffer.h>

namespace feed {
namespace feedas {

#define MOD_NAME "PaPreProcessModule"

// device_id_encrypt_type 0:不加密, 1:SHA1(暂不处理), 2:md5
const static std::string md5_encrypted_device = "2";
char JD_FLOW_TYPE_DICT[] = "jdproxy_flowtype_dict";
char PA_DMPID_MAP[] = "pa_dmpid_map";

MODULE_REGISTER(PaPreProcessModule);

using im::remix::remix_ret_t;
using im::remix::REMIX_GO_ON;
using im::remix::REMIX_ERROR;
using im::remix::Environment;

void add_user_intention_to_pat_request(const std::vector<UserIntentionItem>& user_intention_list, 
    im::feedpat::interface::AsTransData* trans_data, const std::string& type_info){
    for (size_t i = 0; i < user_intention_list.size(); i++) {
        const std::string& entity = user_intention_list[i].entity;
        im::feedpat::interface::UserIntentionType type;
        type  = static_cast<im::feedpat::interface::UserIntentionType>(user_intention_list[i].type);
        // int type = user_intention_list[i].type;
        float click = user_intention_list[i].click;
        float show = user_intention_list[i].show;
        float conv = user_intention_list[i].conv;
        uint32_t click_timestamp = user_intention_list[i].click_timestamp;
        uint32_t show_timestamp = user_intention_list[i].show_timestamp;
        float score = user_intention_list[i].score; 
        auto* user_intention_item = trans_data->add_user_intention_list(); 
        if (NULL == user_intention_item) {
            CDEBUG_LOG("add user_intention_item failed!");
            continue;
        }
        user_intention_item->set_entity(entity.c_str());
        // user_intention_item->set_type(static_cast<im::feedpat::interface::UserIntentionType>(type));
        user_intention_item->set_type(type);
        user_intention_item->set_click(click);
        user_intention_item->set_show(show);
        user_intention_item->set_conv(conv);
        user_intention_item->set_click_timestamp(click_timestamp);
        user_intention_item->set_show_timestamp(show_timestamp);
        user_intention_item->set_score(score);
        CDEBUG_LOG("add %s entity [%s] to feedpat request", type_info.c_str(), entity.c_str());
    }
    CDEBUG_LOG("add %s num [%u] to feedpat request", type_info.c_str(), (uint32_t)user_intention_list.size());
    return;
}

void PaRequestCtx::clear() {
    is_valid_pa_flow = false;
    is_valid_store_flow = false;
    src_id = 0;
    cmatch_id = 0;
    ad_type = static_cast<pa::dsp::interface::AdType>(0);
    external_flow_type = 0;
    flow_type = 0;
    app_type = 0;

    curr_time_hour = 0;
    curr_timestamp = 0;

    enable_pds_random_comp = false;
    enable_content_product_filter = false;

    enable_inner_matchtype_set.clear();
}

void PaPreProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    notice_log.appendf("pa_pre_process=(%u|%u|%u|%u",
            (uint32_t)ex_rt.get_exrt_resp().jdrt_status,
            (uint32_t)ex_rt.get_exrt_resp().jdm_status,
            (uint32_t)ex_rt.get_exrt_resp().bdrp_1688_status,
            (uint32_t)pdsq_user_vector.size());
    // 前面添加新字段
    notice_log.appendf(") ");

    return;
}

// 添加监控项
void PaPreProcessQueryCtx::record_monitor_items(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    FEEDAS_ADD_MONITOR(ubmonitor::PA_PRE_PROCESS_TIME, _mod_query_time.usec_elapsed());
    
    if (FLAGS_enable_pa_parse_feature && g_switches_on(enable_pa_parse_feature)) {
        int src_id = TD(q_ctx).aspreq_data.src_id[0];
        ubmonitor::add_monitor_item(rt_feas_map.size(), 
                "%s.%s.HHTAGSsrcid.%d", MOD_NAME, ubmonitor::PA_PAT_RT_FEA_NUM, src_id);
    }
    return;
}

int PaPreProcessQueryCtx::clear() {
    im::remix::ModBaseQueryContext::clear();
    
    if (FLAGS_enable_pa_pre_process) {
        pa_adslot_item = nullptr;
        store_adslot_item = nullptr;

        ex_rt.reset();
        normalized_device_id.clear();
        md5_device_id.clear();
        base64_device_id.clear();

        predictor_guard.reset();
        is_request_pdsuserq = true;
        pdsq_user_vector.clear();
    }
   
    if (FLAGS_enable_pa_parse_feature) {
        request_ctx.clear();
        keyword_feature_list.clear();
        epvr_keyword_feature_list.clear();
        intent_package_list.clear();
        intent_keyword_list.clear();
        search_keyword_list.clear();
        ori_interests_list.clear();
        it_feature_list.clear();
        eris_it_list.clear();
        rt_feature_list.clear();
        crowd_feature_list.clear();

        tag_source_map.clear();
        crowd_tag_time_weight_map.clear();
        goodid_tagids_map.clear();

        rt_feas_map.clear();

        dedup_rt_ids.clear();
        rt_tag_idx_map.clear();
        black_rt_tag.clear();

        rt_tag_chans.reset();
    }
    
    return 0;
}

void PaPreProcessQueryCtx::get_curr_time() {
   time_t rawtime;
   request_ctx.curr_timestamp = (uint32_t)::time(&rawtime);

    tm* p = NULL;
    p = gmtime(&rawtime);

    if (p == NULL) {
        CFATAL_LOG("failed in get time");
        return;
    }
    
    request_ctx.curr_time_hour = p->tm_hour;
    CDEBUG_LOG("get time as %lu, time hour as %u", 
            request_ctx.curr_timestamp, request_ctx.curr_time_hour);

     // cts 测试时，开关打开，时间被定义成固定值
     // 2017/9/20/0:0:0
    if (FLAGS_bda_test) {
        request_ctx.curr_timestamp = 1505836800;
        request_ctx.curr_time_hour = 20;
    }

    return;
}

void PaPreProcessQueryCtx::insert_rt_feature(pa::dsp::interface::Feature* feature) {
    if (feature == NULL) {
        return;
    }
    if (feature->id() == 0) {
        CDEBUG_LOG("filter a rt feature, tagid is %lu", feature->id());
        return;
    }
    
    auto it = rt_tag_idx_map.find(feature->id());
    if (it != rt_tag_idx_map.end()) {
        size_t idx = it->second;
        if (rt_feature_list[idx]->timestamp() < feature->timestamp()) {
            // 已有的特征时间戳比当前的更老，替换特征
            CDEBUG_LOG("replace tag[%llu,%zd] by timestamp [%llu=>%llu]",
                    feature->id(), idx, rt_feature_list[idx]->timestamp(), feature->timestamp());
            rt_feature_list[idx]->set_timestamp(feature->timestamp());
        }
        if (rt_feature_list[idx]->bhv_type().size() == 0 
                && feature->bhv_type().size() != 0) {
            for (auto& bhv_type : feature->bhv_type()) {
                rt_feature_list[idx]->add_bhv_type(bhv_type);
                CDEBUG_LOG("call back rt bhv[%llu]", bhv_type);
            }
        }
    } else {
        // 暂无该特征
        rt_tag_idx_map[feature->id()] = rt_feature_list.size();
        rt_feature_list.push_back(feature);
        CDEBUG_LOG("interface feature[%llu] to rt feature list", feature->id());
    }

    return;
}

int PaPreProcessQueryCtx::build_request_ctx(im::remix::QueryContext* q_ctx) {
    // check pa adslot
    request_ctx.is_valid_pa_flow = false;

    // parse src_id
    uint32_t src_id_size = TD(q_ctx).aspreq_data.src_num;
    std::vector<int> src_id_vec;
    src_id_vec.reserve(src_id_size);
    for (int i = 0; i < src_id_size; i++) {
        src_id_vec.push_back(TD(q_ctx).aspreq_data.src_id[i]);
    }
    pa::dsp::utility::FeedSourceId src_id = pa::dsp::utility::CMatchUtility::unique_multi_source_id(
            src_id_vec.begin(), src_id_vec.end());
    if (src_id == pa::dsp::utility::SRC_ID_UNKNOWN) {
        src_id = static_cast<pa::dsp::utility::FeedSourceId>(TD(q_ctx).aspreq_data.src_id[0]);
    }

    const feed::feedas::PaAdSlotItem* adslot_item = NULL;

    for (int i = 0; i < PD()->pa_adslot_conf->items_size(); ++i) {
        if (PD()->pa_adslot_conf->items(i).src_id() == src_id) {
            adslot_item = &PD()->pa_adslot_conf->items(i);
            break;
        }
    }
    // 找不到则为非法流量
    if (adslot_item == NULL || !adslot_item->enable()) {
        CDEBUG_LOG("fail, can not find pa_adslot_item for src_id: %u", src_id);
    } else {
        this->pa_adslot_item = adslot_item;
        request_ctx.is_valid_pa_flow = true;
    }

    // check store adslot 
    request_ctx.is_valid_store_flow = false;
   
    if (FLAGS_enable_pastore_refactor && g_switches_on(enable_pastore_refactor)) {
        for (int i = 0; i < PD()->store_adslot_conf->items_size(); ++i) {
            if (PD()->store_adslot_conf->items(i).src_id() == src_id) {
                adslot_item = &PD()->store_adslot_conf->items(i);
                break;
            }
        }
        // 找不到则为非法流量
        if (adslot_item == NULL || !adslot_item->enable()) {
            CDEBUG_LOG("fail, can not find store_adslot_item for src_id: %u", src_id);
        } else {
            request_ctx.is_valid_store_flow = true;
            this->store_adslot_item = adslot_item;
        }
    }

    if (!is_valid_pa_flow() && !is_valid_store_flow()) {
        CDEBUG_LOG("neither valid pa flow nor valid store flow");
        return 0;
    }

    if (FLAGS_enable_pa_parse_feature && g_switches_on(enable_pa_parse_feature)
            && is_valid_pa_flow()) {
        request_ctx.src_id = src_id;
        request_ctx.cmatch_id = pa_adslot_item->cmatch_id();
        request_ctx.external_flow_type = pa_adslot_item->external_flow_type();
        request_ctx.ad_type = 
            static_cast<pa::dsp::interface::AdType>(pa_adslot_item->ad_type());
        request_ctx.flow_type = pa_adslot_item->flow_type();
        request_ctx.app_type = pa_adslot_item->app_type();
        request_ctx.enable_pds_random_comp = 
            pa_adslot_item->enable_pds_random_comp();
        request_ctx.enable_content_product_filter = 
            pa_adslot_item->enable_content_product_filter();

        for (uint32_t idx = 0; idx < 
                pa_adslot_item->allowed_inner_matchtype_list_size(); ++idx) {
            request_ctx.enable_inner_matchtype_set.insert(
                    pa_adslot_item->allowed_inner_matchtype_list(idx).match_type());
        }

        get_curr_time();

        rt_tag_chans.update_exp();
    }

    return 0;
}

char PA_CUSTOM_TAG_LIST[] = "pa_custom_tag_list";
int PaPreProcessQueryCtx::parse_rt_filter(im::remix::QueryContext* q_ctx,
        const std::vector<kaiwu::kaiwu4nad::UserProfile>& pa_user_profile) {
    // vip class1 filter
    bool hit_class_other = false;
    const uint64_t vip_all = 120000623;
    const uint64_t vip_class_one = 120089061;
    for (auto & userProfile : pa_user_profile) {
        uint64_t tag = userProfile.tag_id();
        CDEBUG_LOG("parse rt filter process user profile tag_id[%llu]", tag);

        // 对于无商品的tag，在词表内的tag加入black list
        if (userProfile.has_openid_property()
                 && userProfile.openid_property().pa_property_list_size() == 0) {
            feed::feedas::dict::CustomTagDict item;
            if (Dict::seek<PA_CUSTOM_TAG_LIST>(tag, &item) == xbuiltin::RESULT_FOUND) {
                CDEBUG_LOG("tag id[%lu] hit custom tag list, add to black list", tag);
                black_rt_tag.insert(tag);
                continue;
            }
        }

        // vip class one
        if (!userProfile.has_source() || 
                (userProfile.source() != pa::dsp::interface::UserProfile_OpenIDSource_VIP)) {
            continue;
        }
        if ((tag == vip_all) || (tag == vip_class_one)) {
            continue;
        }

        black_rt_tag.insert(vip_class_one);
        CDEBUG_LOG("add vip tag[%lu] into black list", vip_class_one);
    }

    return 0;
}

bool PaPreProcessQueryCtx::enable_inner_matchtype(uint32_t inner_matchtype) {
    auto& set = request_ctx.enable_inner_matchtype_set;
    // 未指定则全部为true
    // 否则检查是否在开启的集合中
    if (!set.empty() && set.find(inner_matchtype) == set.end()) {
        CDEBUG_LOG("srcid[%lu] disable match_type[%u]", request_ctx.src_id, inner_matchtype);
        return false;
    }
    CDEBUG_LOG("srcid[%lu] enable match_type[%u]", request_ctx.src_id, inner_matchtype);
    return true;
}

int PaPreProcessQueryCtx::trigger_rt_feature(im::remix::QueryContext* q_ctx,
        const std::vector<kaiwu::kaiwu4nad::UserProfile>& pa_user_profile) {
    uint32_t rt_tags = 0;
    // 仅解析结构化重定向特征
    for (const auto & userProfile : pa_user_profile) {
        CDEBUG_LOG("trigger rt feature process user profile tag_id[%llu]", 
                userProfile.tag_id());
        ADD_USER_PROFILE_TO_SESSION(q_ctx, userProfile);
        // 如果存在 rt 结构化信息
        if (userProfile.has_openid_property()) {
            feed::feedas::dict::DmpidMapDict rt_map_item;
            // dmp 现在已经没有脏数据了，这部分无商品人群按客户需求映射成其它人群单独投放
            if (userProfile.openid_property().pa_property_list_size() == 0 &&
                    userProfile.has_tag_id()) {
                uint64_t tcid = userProfile.tag_id() + DEFAULT_LAD_BASE;
                if (xbuiltin::RESULT_FOUND == Dict::seek<PA_DMPID_MAP>(tcid, &rt_map_item)) {
                    for (int dmp_idx = 0; dmp_idx < rt_map_item.bs_dmpids_size(); ++dmp_idx) {
                        rt_tag_chans.add_rt_tag(q_ctx, rt_map_item.bs_dmpids(dmp_idx),
                                RT_LOOKALIKE_FEATURE_WEIGHT, request_ctx.curr_timestamp, 0);
                    }
                }
            }
            const OpenidProperty* open_profile = &userProfile.openid_property();
            rt_feas_map.emplace(std::make_pair(
                        userProfile.tag_id(), open_profile));
            CDEBUG_LOG("rt feas map insert fea pair <%llu, %s>", 
                    userProfile.tag_id(), open_profile->ShortDebugString().c_str());
        }
    }
    
    return 0;
}

int PaPreProcessQueryCtx::parse_pre_dmp_info(im::remix::QueryContext* q_ctx) {
    CDEBUG_LOG("start parse pre dmp info");

    CHECK_FATAL_RETURN(q_ctx != NULL);
    auto& td = TD(q_ctx);

    if (g_switches_on(pa_openid_property_from_kaiwu4nad)) {
        KaiwuProcessQueryCtx* kaiwu_ctx =
            dynamic_cast<KaiwuProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
        if (kaiwu_ctx == NULL) {
            CFATAL_LOG("kaiwu ctx is null");
            return -1;
        }
        IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
            (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
        if (intent_ctx == NULL) {
            CFATAL_LOG("intent ctx is null");
            return -1;
        }

        const std::vector<kaiwu::kaiwu4nad::UserProfile>& pa_user_profile = 
            (g_switches_on(add_new_intent) && td._is_req_intent) ? 
            intent_ctx->_pa_user_profile : kaiwu_ctx->_pa_user_profile;

        CDEBUG_LOG("user_profile size: %d", pa_user_profile.size());
        parse_rt_filter(q_ctx, pa_user_profile);

        if (enable_inner_matchtype(pa::dsp::interface::RT_TRIGGER)
                && trigger_rt_feature(q_ctx, pa_user_profile)) {
            CWARNING_LOG("parse user profile failed");
            return -1;
        }
    }

    // TODO
    
    CDEBUG_LOG("end parse pre dmp info");
    return 0;
}

int PaPreProcessQueryCtx::parse_freq_ctl_product(im::remix::QueryContext* q_ctx) {
    // TODO
    return 0;
}

int PaPreProcessQueryCtx::kt_fea_sort(im::remix::QueryContext* q_ctx) {
    // TODO
    return 0;
}

int PaPreProcessQueryCtx::parse_post_dmp_info(im::remix::QueryContext* q_ctx) {
    // TODO
    return 0;
}

remix_ret_t PaPreProcessModule::register_conf() {  
    return REMIX_GO_ON;
}

remix_ret_t PaPreProcessModule::register_dict() {
    return REMIX_GO_ON;
}

remix_ret_t PaPreProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::pa_pre_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to register monitor for pa_pre_process");
    return REMIX_GO_ON;
}

remix_ret_t PaPreProcessModule::prepare_request(Environment* env, im::remix::QueryContext* q_ctx) {
    MriLatencyTracer mri_tracer(&PA_PRE_REQ);

    CDEBUG_LOG("start pa_pre_process_module prepare_request");
    if (!FLAGS_enable_pa_pre_process || !g_switches_on(enable_pa_pre_process)) {
        CDEBUG_LOG("enable_pa_pre_process is false, skip pa_pre_process_module");
        return im::remix::REMIX_GO_ON;
    }
    if (q_ctx == nullptr || env == nullptr) {
        CFATAL_LOG("q_ctx[%p] or env[%p] is null, alloc message or dynamic cast failed", q_ctx, env);
        return im::remix::REMIX_ERROR;
    }
    PaPreProcessQueryCtx* self_ctx = get_self_context(q_ctx);
    
    ThreadData& td = TD(q_ctx);
    if (FLAGS_enable_pdsuserq_client && g_switches_on(move_pdsuserq_to_upin_response)) {
        do {
        PdsUserqClient* pdsuserq_client = td.pdsuserq_client;
        if (pdsuserq_client == NULL) {
            CFATAL_LOG("pdsuserq is null");
            break;
        }
        if (pdsuserq_client->predictor_guard.get_is_requested()) {
            self_ctx->is_request_pdsuserq = false;
        }
        } while (false);
    }
    if (self_ctx->is_request_pdsuserq) {
        self_ctx->predictor_guard.set_context(q_ctx);
    }
    self_ctx->ex_rt.set_context(q_ctx);
   
    {
        self_ctx->build_request_ctx(q_ctx);

        if (!self_ctx->is_valid_pa_flow() && !self_ctx->is_valid_store_flow()) {
            CDEBUG_LOG("flow is not valid, skip");
            return im::remix::REMIX_GO_ON;
        }
        
        if (self_ctx->is_valid_pa_flow()) {
            // parse device_id
            if (!FLAGS_move_pa_bdrp_to_upin_phase || !g_switches_on(move_pa_bdrp_to_upin_phase)) {
                _parse_device_id(q_ctx);
                // parse jd_flow_type
                feedas::dict::JdProxyFlowTypeDict flow_type_dict;
                if (xbuiltin::RESULT_FOUND == MDict::seek<JD_FLOW_TYPE_DICT>(self_ctx->pa_adslot_item->flow_type(), &flow_type_dict)) {
                    self_ctx->ex_rt.get_exrt_resp().jd_flow_type = (pa::dsp::interface::JdFlowType) flow_type_dict.jd_flow_type();
                    CDEBUG_LOG("jd_flow_type:%lu", (uint64_t)flow_type_dict.jd_flow_type());
                }
                // 发起异步请求bdrp
                if (FLAGS_enable_pa_bdrp) {
                    self_ctx->ex_rt.start_request();
                }
            }
            
            if (FLAGS_enable_pa_predictor) {
                if (self_ctx->is_request_pdsuserq) {
                    self_ctx->predictor_guard.request_predictor(self_ctx->pa_adslot_item->flow_type());
                }
            }

            if (FLAGS_enable_pa_parse_feature && g_switches_on(enable_pa_parse_feature)) {
                if (self_ctx->parse_pre_dmp_info(q_ctx) != 0) {
                    CWARNING_LOG("parse pre dmp info failed");
                    return REMIX_ERROR;
                }

                self_ctx->parse_freq_ctl_product(q_ctx);

                self_ctx->kt_fea_sort(q_ctx);
            }
        }
    }
    CDEBUG_LOG("end pa_pre_process_module prepare_request");

    return REMIX_GO_ON;
}

remix_ret_t PaPreProcessModule::handle_response(Environment* env, im::remix::QueryContext* q_ctx) {
    MriLatencyTracer mri_tracer(&PA_PRE_PARSE);

    CDEBUG_LOG("start pa_pre_process_module handle_response");
    if (!FLAGS_enable_pa_pre_process || !g_switches_on(enable_pa_pre_process)) {
        CDEBUG_LOG("enable_pa_pre_process off, skip pa_pre_process prepare request");
        return im::remix::REMIX_GO_ON;
    }
    CHECK_WARNING_RETURN_REMIX(env && q_ctx);
    PaPreProcessQueryCtx* self_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN_REMIX(self_ctx);
    
    {
        if (!self_ctx->is_valid_pa_flow()) {
            CDEBUG_LOG("flow is not valid, skip");
            return im::remix::REMIX_GO_ON;
        }

        if (self_ctx->is_request_pdsuserq) {
            do {
                PredictorGuard::RecvGuard predictor_recv_guard(&(self_ctx->predictor_guard));
            } while (false);
        }

        if (!FLAGS_move_pa_bdrp_to_upin_phase || !g_switches_on(move_pa_bdrp_to_upin_phase)) {
            auto bdrp_guard = pa::dsp::util::makeScopeGuard(
                    [] {},
                    [this, self_ctx] { self_ctx->ex_rt.cancel_request(); }
            );
            self_ctx->ex_rt.wait_for_response();
            bdrp_guard.dismiss();
        }


        if (FLAGS_enable_pa_parse_feature && g_switches_on(enable_pa_parse_feature)) {
            if (self_ctx->parse_post_dmp_info(q_ctx) != 0) {
                CWARNING_LOG("parse post dmp info failed");
                return REMIX_ERROR;
            }
        }
    }

    CDEBUG_LOG("end pa_pre_process_module handle_response");

    return REMIX_GO_ON;
}

int PaPreProcessModule::expect_run_time() {
    uint32_t pa_pre_process_expect_run_time = PD()->global_params_conf->pa_pre_process_expect_run_time();
    CDEBUG_LOG("get pa_pre_process_expect_run_time: %u ms", pa_pre_process_expect_run_time);
    if (pa_pre_process_expect_run_time > 0) {
        CDEBUG_LOG("return pa_pre_process_expect_run_time[%u] by setting", pa_pre_process_expect_run_time);
        return pa_pre_process_expect_run_time;
    } else {
        CDEBUG_LOG("return pa_pre_process_expect_run_time by default 0");
        return 0;
    }
}

void PaPreProcessModule::_parse_device_id(im::remix::QueryContext* q_ctx) {
    _parse_bes_device_id_type(q_ctx);
    _normalize_device_id(q_ctx); // 如若device_id无效，尝试使用cuid反解imei
    _encrypt_device_id(q_ctx); // 先计算md5，再进行ase64编码，然后使用url safe调整
}

// 目前在联盟(厂商)流量上(安卓设备)存在设备号加密下发情况，这里进行判断
bool PaPreProcessModule::_parse_bes_device_id_type(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        return false;
    }
    auto self_ctx = get_self_context(q_ctx);
    const feed::feedas::PaAdSlotItem* adslot_item = 
        self_ctx->pa_adslot_item != NULL ? 
        self_ctx->pa_adslot_item : self_ctx->store_adslot_item;
    if (adslot_item == NULL) {
        CFATAL_LOG("adslot item is NULL whrn parse bes device id");
        return false;
    }
    
    bool is_md5_encrypted = false;
    uint64_t src_id = TD(q_ctx).aspreq_data.src_id[0];
    if (adslot_item->flow_type() == pa::dsp::interface::BES
            && TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_ANDROID
            && TD(q_ctx).aspreq_data.device_id_encrypt_type != nullptr
            && md5_encrypted_device.compare(std::string(TD(q_ctx).aspreq_data.device_id_encrypt_type)) == 0) {
        for (const auto& src: PD()->bes_device_enc_conf->target_src()) {
            if (src == src_id) {
                is_md5_encrypted = true;
                break;
            }
        }
    }
    CDEBUG_LOG("deviceid normal in feedas req src[%llu][%d]", src_id, is_md5_encrypted);
    return is_md5_encrypted;
}

void PaPreProcessModule::_normalize_device_id(im::remix::QueryContext* q_ctx) {
    // 如果 已经传入 device_id 直接使用 device_id
    std::string device_id = TD(q_ctx).aspreq_data.device_id;
    std::string mob_cuid = TD(q_ctx).aspreq_data.mob_cuid;
    if (!device_id.empty() && device_id != "0") {
        get_self_context(q_ctx)->normalized_device_id.assign(device_id.begin(), device_id.end());
    } else if (!mob_cuid.empty()) {
        // cu_id包含"|"时"|"后半段是IMEI逆序，否则为加密后的idfa
        // idfa解密方式不明确，暂时直接传输密文
        std::string mob_cuid = TD(q_ctx).aspreq_data.mob_cuid;
        size_t pos = mob_cuid.find("|");
        if (pos != std::string::npos) {
            std::string imei = mob_cuid.substr(pos + 1);
            if (imei.size() == 15 || imei.size() == 16) { // imei为15或16位
                get_self_context(q_ctx)->normalized_device_id.assign(imei.rbegin(), imei.rend());
            }
        }
    }

    // 归一化
    if (TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        if (g_switches_on(fix_dpa_deviceid_android)) {
            if(TD(q_ctx).pa_is_use_oaid) {
                return;
            }
            StringToLowerASCII(&get_self_context(q_ctx)->normalized_device_id);
        } else {
            if (g_switches_on(dpa_support_oaid) && TD(q_ctx).pa_is_only_oaid) {
                return;
            }
            // IMEI小写
            StringToLowerASCII(&get_self_context(q_ctx)->normalized_device_id);
        }
    } else if (TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        // IDFA大写
        StringToUpperASCII(&get_self_context(q_ctx)->normalized_device_id);
    }
}

int PaPreProcessModule::_encrypt_device_id(im::remix::QueryContext* q_ctx) {
    const std::string& device_id = get_self_context(q_ctx)->normalized_device_id;
    if (device_id.empty() || device_id == "0") {
        return 0;
    }
    if (device_id == "000000000000000" || device_id == "00000000-0000-0000-0000-000000000000") {
        return 0;
    }

    // md5编码
    unsigned char encrypt_buf[EVP_MAX_MD_SIZE] = {'\0'};
    unsigned int encrypt_device_id_len = 0;
    bool is_md5_encrypted = _parse_bes_device_id_type(q_ctx);
    if (is_md5_encrypted) {
        // 下发的deviceid已经是md5过的了, 这里将md5字符串转换至base64函数输入格式(uint8)
        StringToUpperASCII(&get_self_context(q_ctx)->normalized_device_id);
        encrypt_device_id_len = _parse_md5_str_to_uint8(device_id, EVP_MAX_MD_SIZE, encrypt_buf);
        if (encrypt_device_id_len == 0) {
            CWARNING_LOG("parse md5 str to unit8 failed.");
            return -1;
        }
    } else {
        if (0 == EVP_DigestInit_ex(get_self_context(q_ctx)->evp_ctx, EVP_md5(), NULL)) {
            CWARNING_LOG("EVP_DigestInit_ex fail");
            return -1;
        }
        if (0 == EVP_DigestUpdate(get_self_context(q_ctx)->evp_ctx, device_id.c_str(), device_id.length())) {
            CWARNING_LOG("EVP_DigestUpdate fail");
            return -1;
        }
        if (0 == EVP_DigestFinal_ex(get_self_context(q_ctx)->evp_ctx, encrypt_buf, &encrypt_device_id_len)) {
            CWARNING_LOG("EVP_DigestFinal_ex fail");
            return -1;
        }
        if (0 == EVP_MD_CTX_cleanup(get_self_context(q_ctx)->evp_ctx)) {
            CWARNING_LOG("EVP_DigestFinal_ex fail");
        }
    }

    // base64 encode using openssl library
    BIO* b64 = BIO_new(BIO_f_base64());
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
    BIO *bmem = BIO_new(BIO_s_mem());
    b64 = BIO_push(b64, bmem);
    BIO_write(b64, encrypt_buf, encrypt_device_id_len);
    BIO_flush(b64);
    BUF_MEM *bptr = NULL;
    BIO_get_mem_ptr(b64, &bptr);
    if (bptr->data == NULL) {
        // some error happened
        BIO_free_all(b64);
        return -1;
    }
    // 256编码到64长度为原4/3
    const size_t BASE64_BUF_LEN = (size_t)(EVP_MAX_MD_SIZE * 1.5);
    char base64_buf[BASE64_BUF_LEN];
    int print_len = BASE64_BUF_LEN;
    if (bptr->length < BASE64_BUF_LEN) {
        print_len = bptr->length + 1;
    }
    if (g_switches_on(enable_fix_pa_encode_device_id)) {
        if (bptr->length >= bptr->max) {
            CWARNING_LOG("bptr.length[%u] >= bptr.max[%u]", bptr->length, bptr->max);
            BIO_free_all(b64);
            return -1;
        } else {
            bptr->data[bptr->length] = '\0';
        }
    }
    int enc_len = snprintf(base64_buf, print_len, "%s", bptr->data);
    BIO_free_all(b64);

    // Web Safe
    // ‘-’, ‘_’, ‘’依次代替‘+’, ‘/’, ‘=’
    for (int i = 0; i < enc_len; ++i) {
        if (base64_buf[i] == '+') {
            base64_buf[i] = '-';
        } else if (base64_buf[i] == '/') {
            base64_buf[i] = '_';
        } else if (base64_buf[i] == '=') {
            base64_buf[i] = '\0';
            break;
        }
    }

    if (is_md5_encrypted) {
        get_self_context(q_ctx)->md5_device_id.assign(device_id);
    } else {
        get_self_context(q_ctx)->md5_device_id.assign(base::HexEncode(encrypt_buf, encrypt_device_id_len));
    }
    get_self_context(q_ctx)->base64_device_id.assign(base64_buf);
    CDEBUG_LOG("deviceid: [%s][%s][%s]", 
            device_id.c_str(), 
            get_self_context(q_ctx)->md5_device_id.c_str(), 
            get_self_context(q_ctx)->base64_device_id.c_str());
    return 0;
}

im::remix::remix_ret_t PaPreProcessModule::record_debugpf_info(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    UNUSED(env);
    CHECK_WARNING_RETURN_REMIX(env && q_ctx);
    PaPreProcessQueryCtx* self_ctx = get_self_context(q_ctx);
    if (FLAGS_enable_pa_pre_process && !FLAGS_move_pa_bdrp_to_upin_phase) {
        im::debugpf::debug_array_t idea_arr = D_ARRAY();
        for (int i = 0; i < EXRT_CUST_NUM; i++) {
            if (self_ctx->ex_rt.get_session(i) != nullptr) {
                idea_arr.append(std::to_string(self_ctx->ex_rt.get_session(i)->get_feature_binding_size()).c_str());
            }
        }
        idea_arr.close();//must be closed
        //记录到user_profile路径下
        D_BRIEF("/user_profile/pa_bdrp_idea_list", idea_arr); //collect information
    }

    return im::remix::REMIX_GO_ON;
}

bool PaPreProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN_REMIX(env && q_ctx);
    if (!FLAGS_enable_pa_pre_process || !g_switches_on(enable_pa_pre_process)) {
        CDEBUG_LOG("FLAGS_enable_pa_pre_process is off, not enabled");
        return true;
    }

    // TODO 判断哪些流量下需要执行PaPreProcessModule，和feedproxy的请求条件以及pamixer里面的流量过滤条件保持一致
    // add by zhongxiaocheng

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq = td.aspreq_data;
    
    if (g_switches_on(tu_ignore_feedas_module)) {
        if (aspreq.bes_stra.ignore_feedas_module & TU_IGNORE_PA_PRE_PROCESS) {
            CDEBUG_LOG("ignore_feedas_module is [%u], ignore pa_pre_process_module",
                    aspreq.bes_stra.ignore_feedas_module);
            return true;
        }
    }

    int src_id = aspreq.src_id[0];
    if (aspreq.is_pa_req == false) {
        CDEBUG_LOG("src_id[%d] not request pa", src_id);
        return true;
    }

    CDEBUG_LOG("ignore check false, src_id[%d] request pa", src_id);

    return false;
}

int PaPreProcessModule::_parse_md5_str_to_uint8(const std::string& device_id, int buf_len, unsigned char* buf) {
    if (buf == nullptr) {
        CFATAL_LOG("encrypt buf null.");
        return 0;
    }
    int idx = 0;
    int buf_idx = 0;
    unsigned char tmp_hex = 0;
    while (idx < device_id.size() && buf_idx < buf_len) {
        unsigned char tmp_char = 0;
        if (device_id[idx] >= 'A') {
            tmp_char = device_id[idx] - 'A' + 10;
        } else {
            tmp_char = device_id[idx] - '0';
        }
        if (idx & 1) {
            tmp_hex += static_cast<unsigned char>(tmp_char);
            buf[buf_idx++] = tmp_hex;
            tmp_hex = 0;
        } else {
            tmp_hex += static_cast<unsigned char>(tmp_char) << 4;
        }
        ++idx;
    }
    return buf_idx;
}

#undef MOD_NAME

} // namespace feedas
} // namespace feed
