#include "feedas_flow_control_manager.h"

#include "feedas_defines.h"
#include "feedas_process_data.h"
#include "feedas_utils.h"

#include "flow_control_manager.h"

namespace feed {
namespace feedas {
std::vector<std::string> FlowControlManager::_s_flow_control_list;
char FLOW_PROBABILITY_DICT[] = "flow_probability_dict";
// redis 失效时的回调函数
int FlowControlManager::flow_control_fun(const std::string& flow_name) {
    uint32_t hour = 0;
    uint32_t min = 0;
    if (!get_cur_time(&hour, &min)) {
        CWARNING_LOG("get current time failed");
    }

    float probability = 0;

    const feed::feedas::new_dict::z::FlowProbability::V* flow_probability_res_ptr = nullptr;
    if ((flow_probability_res_ptr = FlowProbability::seek(flow_name.c_str(), hour)) != nullptr) {
        probability = flow_probability_res_ptr->probability();
        CDEBUG_LOG("%s %u find: %f.", flow_name.c_str(), hour, probability);
    } else {
        CWARNING_LOG("get flow probability from dict failed");
    }

    if (probability >= 1) {
        return 1;
    }

    std::srand(unsigned(std::time(0)));
    float cur_p = std::rand() % 100;
    CDEBUG_LOG("probability: %f, cur_p: %f", probability, cur_p);
    if (cur_p < probability * 100) {
        return 1;
    }

    return 0;
}

int FlowControlManager::init() {
    CDEBUG_LOG("start init flow control process");
    ::ads::flowlib::FlowControlManager* flow_manager = ::ads::flowlib::FlowControlManager::instance();
    if (flow_manager == nullptr) {
        CFATAL_LOG("get FlowControlManager instance failed.");
        return -1;
    }
    // _s_flow_control_list 初始化加载，三个维度：平台，机房，业务
    auto& flow_control_conf = PD()->flow_control_conf;
    for (int plat_idx = 0; plat_idx < flow_control_conf->besas_plat_size(); ++plat_idx) {
        CDEBUG_LOG("plat_idx:%d", plat_idx);
        auto& besas_plat_conf = flow_control_conf->besas_plat(plat_idx);
        for (int isp_idx = 0; isp_idx < besas_plat_conf.besas_isp_size(); ++isp_idx) {
            CDEBUG_LOG("plat_idx:%d,isp_idx:%d", plat_idx, isp_idx);
            auto& besas_isp_conf = besas_plat_conf.besas_isp(isp_idx);
            for (int business_idx = 0; business_idx < besas_isp_conf.business_size(); ++business_idx) {
                auto& flow_control_business = besas_isp_conf.business(business_idx);
                uint32_t buz_idx = flow_control_business.business_index();
                _s_flow_control_list.emplace_back(besas_plat_conf.besas_plat_name() + "_" + besas_isp_conf.besas_isp_name() + "_" + std::to_string(buz_idx));
                CDEBUG_LOG("plat:%s, isp:%s, buz_idx:%u", besas_plat_conf.besas_plat_name().c_str(), besas_isp_conf.besas_isp_name().c_str(), buz_idx);
            }
        }
    }

    int ret = flow_manager->init(_s_flow_control_list, im::remix::Environment::get_instance()->get_yacl_manager());
    if (ret != 0) {
        CFATAL_LOG("init flow control manager failed");
        return -1;
    }

    flow_manager->set_user_flow_control_ptr(flow_control_fun);
    CDEBUG_LOG("end init flow control process");
    return 0;
}

int FlowControlManager::judge_pass(int business_idx) {
    // 默认值，不进行流控
    if (business_idx == -1) {
        return 0;
    }
    ::ads::flowlib::FlowControlManager* flow_manager = ::ads::flowlib::FlowControlManager::instance();
    if (flow_manager == nullptr) {
        CWARNING_LOG("get FlowControlManager instance to use failed.");
        return -1;
    }
    if (business_idx < 0 || business_idx >= _s_flow_control_list.size()) {
        CWARNING_LOG("business idx is out of range");
        return -1;
    }
    CDEBUG_LOG("flow_control_key is %s", _s_flow_control_list[business_idx].c_str());

    const BesasPlat* besas_plat_conf = PD()->flow_control_conf->get_besas_plat_by_key(FLAGS_besas_platform);
    const BesasIsp* besas_isp_conf = besas_plat_conf->get_besas_isp_by_key(FLAGS_besas_isp);
    const FlowControlBusiness* flow_control_buz = besas_isp_conf->get_business_by_key(business_idx);
    uint32_t need_flow_control = flow_control_buz->need_flow_control();
        
    int ret = flow_manager->flow_control(_s_flow_control_list[business_idx], need_flow_control);
    return ret;
}

int FlowControlManager::flow_pv_add(int business_idx, int num = 1) {
    // 默认值，不进行流控
    if (business_idx == -1) {
        return 0;
    }
    ::ads::flowlib::FlowControlManager* flow_manager = ::ads::flowlib::FlowControlManager::instance();
    if (flow_manager == nullptr) {
        CWARNING_LOG("get FlowControlManager instance to use failed.");
        return -1;
    }
    if (business_idx < 0 || business_idx >= _s_flow_control_list.size()) {
        CWARNING_LOG("business idx is out of range");
        return -1;
    }
    if (num <= 0) {
        CWARNING_LOG("flow_pv_add num is invalid");
        return -1;
    }
    flow_manager->flow_add(_s_flow_control_list[business_idx], num);
    return 0;
}

void FlowControlManager::record_notice_log(bsl::string* notice_log) {
    if (notice_log == NULL) {
        CFATAL_LOG("FlowControlManager notice_log is null");
        return;
    }
    notice_log->appendf("fc=[");
    for (int idx = 0; idx < _buz_status.size(); ++idx) {
        notice_log->appendf("(%d|%d),", idx, _buz_status[idx]);
    }
    notice_log->appendf("] ");
    return;
}

void FlowControlManager::set_buz_status(int idx, int status) {
    // 默认值，不进行流控
    if (idx == -1) {
        return 0;
    }
    if (idx < 0 || idx >= _buz_status.size()) {
        CWARNING_LOG("set_buz_status idx is out of range");
        return;
    }
    _buz_status[idx] = status;
    return;
}

void FlowControlManager::initialize() {
    this->_buz_status.clear();
    this->_buz_status.resize(FLOW_CONTROL_TYPE_COUNT);
}

void FlowControlManager::clear() {
    for (int i = 0; i < FLOW_CONTROL_TYPE_COUNT; ++i) {
        this->_buz_status[i] = -2;
    }
}

} // namespace feedas
} // namespace feed