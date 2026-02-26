#include "pa_bdrp_process_module.h"
#include "remix_transport.h"
#include "feedas_thread_data.h"
#include "data_manager_module.h"
#include "req_process_module.h"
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

#define MOD_NAME "PaBdrpProcessModule"

// device_id_encrypt_type 0:不加密, 1:SHA1(暂不处理), 2:md5
const static std::string md5_encrypted_device = "2";
extern char JD_FLOW_TYPE_DICT[];

MODULE_REGISTER(PaBdrpProcessModule);

using im::remix::remix_ret_t;
using im::remix::REMIX_GO_ON;
using im::remix::REMIX_ERROR;
using im::remix::Environment;

void PaBdrpProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    notice_log.appendf("pa_bdrp_process=(%u|%u|%u",
            (uint32_t)ex_rt.get_exrt_resp().jdrt_status,
            (uint32_t)ex_rt.get_exrt_resp().jdm_status,
            (uint32_t)ex_rt.get_exrt_resp().bdrp_1688_status);
    // 前面添加新字段
    notice_log.appendf(") ");

    return;
}

// 添加监控项
void PaBdrpProcessQueryCtx::record_monitor_items(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    FEEDAS_ADD_MONITOR(ubmonitor::PA_BDRP_PROCESS_TIME, _mod_query_time.usec_elapsed());
    
    return;
}

int PaBdrpProcessQueryCtx::clear() {
    im::remix::ModBaseQueryContext::clear();
    
    if (FLAGS_move_pa_bdrp_to_upin_phase) {
        pa_adslot_item = nullptr;
        is_valid_pa_flow = false;
        ex_rt.reset();
        normalized_device_id.clear();
        md5_device_id.clear();
        base64_device_id.clear();
    }
   
    return 0;
}

int PaBdrpProcessQueryCtx::build_request_ctx(im::remix::QueryContext* q_ctx) {
    // check pa adslot
    is_valid_pa_flow = false;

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
        pa_adslot_item = adslot_item;
        is_valid_pa_flow = true;
    }

    return 0;
}

remix_ret_t PaBdrpProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::pa_bdrp_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to register monitor for pa_bdrp_process");
    return REMIX_GO_ON;
}

remix_ret_t PaBdrpProcessModule::prepare_request(Environment* env, im::remix::QueryContext* q_ctx) {
    MriLatencyTracer mri_tracer(&PA_BDRP_REQ);

    CDEBUG_LOG("start pa_bdrp_process_module prepare_request");
    if (!FLAGS_move_pa_bdrp_to_upin_phase || !g_switches_on(move_pa_bdrp_to_upin_phase)) {
        CDEBUG_LOG("enable_pa_bdrp_process is false, skip pa_bdrp_process_module");
        return im::remix::REMIX_GO_ON;
    }
    if (q_ctx == nullptr || env == nullptr) {
        CFATAL_LOG("q_ctx[%p] or env[%p] is null, alloc message or dynamic cast failed", q_ctx, env);
        return im::remix::REMIX_ERROR;
    }
    PaBdrpProcessQueryCtx* self_ctx = get_self_context(q_ctx);
    if (self_ctx == nullptr) {
        CFATAL_LOG("self_ctx[%p] is null, alloc message or dynamic cast failed", self_ctx);
        return im::remix::REMIX_ERROR;
    }
    self_ctx->ex_rt.set_context(q_ctx);
    self_ctx->build_request_ctx(q_ctx);

    if (!self_ctx->valid_pa_flow()) {
        CDEBUG_LOG("flow is not valid, skip");
        return im::remix::REMIX_GO_ON;
    }
    
    // parse device_id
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

    CDEBUG_LOG("end pa_bdrp_process_module prepare_request");

    return REMIX_GO_ON;
}

remix_ret_t PaBdrpProcessModule::handle_response(Environment* env, im::remix::QueryContext* q_ctx) {
    MriLatencyTracer mri_tracer(&PA_BDRP_PARSE);

    CDEBUG_LOG("start pa_bdrp_process_module handle_response");
    if (!FLAGS_move_pa_bdrp_to_upin_phase || !g_switches_on(move_pa_bdrp_to_upin_phase)) {
        CDEBUG_LOG("enable_pa_bdrp_process off, skip pa_bdrp_process handle_response");
        return im::remix::REMIX_GO_ON;
    }
    CHECK_WARNING_RETURN_REMIX(env && q_ctx);
    PaBdrpProcessQueryCtx* self_ctx = get_self_context(q_ctx);
    if (self_ctx == nullptr) {
        CFATAL_LOG("self_ctx[%p] is null, alloc message or dynamic cast failed", self_ctx);
        return im::remix::REMIX_ERROR;
    }

    if (!self_ctx->valid_pa_flow()) {
        CDEBUG_LOG("flow is not valid, skip");
        return im::remix::REMIX_GO_ON;
    }

    auto bdrp_guard = pa::dsp::util::makeScopeGuard(
            [] {},
            [this, self_ctx] { self_ctx->ex_rt.cancel_request(); }
    );
    self_ctx->ex_rt.wait_for_response();
    bdrp_guard.dismiss();

    CDEBUG_LOG("end pa_bdrp_process_module handle_response");

    return REMIX_GO_ON;
}

int PaBdrpProcessModule::expect_run_time() {
    uint32_t pa_bdrp_process_expect_run_time = PD()->global_params_conf->pa_bdrp_process_expect_run_time();
    CDEBUG_LOG("get pa_bdrp_process_expect_run_time: %u ms", pa_bdrp_process_expect_run_time);
    if (pa_bdrp_process_expect_run_time > 0) {
        CDEBUG_LOG("return pa_bdrp_process_expect_run_time[%u] by setting", pa_bdrp_process_expect_run_time);
        return pa_bdrp_process_expect_run_time;
    } else {
        CDEBUG_LOG("return pa_bdrp_process_expect_run_time by default 0");
        return 0;
    }
}

void PaBdrpProcessModule::_parse_device_id(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    if (g_switches_on(nad_render_pa_wildcard)) {
        if (!td.base64_device_id.empty() && !td.md5_device_id.empty()) {
            get_self_context(q_ctx)->base64_device_id = td.base64_device_id;
            get_self_context(q_ctx)->md5_device_id = td.md5_device_id;
            CDEBUG_LOG("pa_bdrp_process_module:get base64_device_id[%s] md5_device_id[%s] from td", 
                            get_self_context(q_ctx)->base64_device_id.c_str(), get_self_context(q_ctx)->md5_device_id.c_str());
            return;
        }
    }
    _parse_bes_device_id_type(q_ctx);
    _normalize_device_id(q_ctx); // 如若device_id无效，尝试使用cuid反解imei
    _encrypt_device_id(q_ctx); // 先计算md5，再进行ase64编码，然后使用url safe调整
}

// 目前在联盟(厂商)流量上(安卓设备)存在设备号加密下发情况，这里进行判断
bool PaBdrpProcessModule::_parse_bes_device_id_type(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        return false;
    }
    auto self_ctx = get_self_context(q_ctx);
    const feed::feedas::PaAdSlotItem* adslot_item = self_ctx->pa_adslot_item;
    if (adslot_item == NULL) {
        CWARNING_LOG("adslot item is NULL whrn parse bes device id");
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

void PaBdrpProcessModule::_normalize_device_id(im::remix::QueryContext* q_ctx) {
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

int PaBdrpProcessModule::_encrypt_device_id(im::remix::QueryContext* q_ctx) {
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
    if (bptr->length >= bptr->max) {
        CWARNING_LOG("bptr.length[%u] >= bptr.max[%u]", bptr->length, bptr->max);
        BIO_free_all(b64);
        return -1;
    } else {
        bptr->data[bptr->length] = '\0';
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

im::remix::remix_ret_t PaBdrpProcessModule::record_debugpf_info(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    UNUSED(env);
    CHECK_WARNING_RETURN_REMIX(env && q_ctx);
    PaBdrpProcessQueryCtx* self_ctx = get_self_context(q_ctx);
    if (self_ctx == nullptr) {
        CFATAL_LOG("self_ctx[%p] is null, alloc message or dynamic cast failed", self_ctx);
        return im::remix::REMIX_ERROR;
    }
    if (FLAGS_move_pa_bdrp_to_upin_phase) {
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

bool PaBdrpProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN_REMIX(env && q_ctx);
    if (!FLAGS_move_pa_bdrp_to_upin_phase || !g_switches_on(move_pa_bdrp_to_upin_phase)) {
        CDEBUG_LOG("move_pa_bdrp_to_upin_phase is off, not enabled");
        return true;
    }

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq = td.aspreq_data;

    if (g_switches_on(tu_ignore_feedas_module)) {
        if (aspreq.bes_stra.ignore_feedas_module & TU_IGNORE_PA_BDRP_PROCESS) {
            CDEBUG_LOG("ignore_feedas_module is [%u], ignore pa_bdrp_process_module",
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

int PaBdrpProcessModule::_parse_md5_str_to_uint8(const std::string& device_id, int buf_len, unsigned char* buf) {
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
