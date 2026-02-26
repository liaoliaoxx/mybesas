#ifndef BAIDU_NATIVA_ADS_FEEDAS_FRAMEWORK_FEEDAS_FLOW_CONTROL_MANAGER_H
#define BAIDU_NATIVA_ADS_FEEDAS_FRAMEWORK_FEEDAS_FLOW_CONTROL_MANAGER_H 

#include <vector>
#include <string>

#include "bsl/string.h"

namespace feed {
namespace feedas {

class FlowControlManager {
public:
    FlowControlManager() {};
    ~FlowControlManager() {};
    static int init();          // 进程级别初始化
    int judge_pass(int business_idx);
    int flow_pv_add(int business_idx, int num = 1);
    void initialize();          // 线程级别初始化
    void clear();               // 线程级别清理
    void record_notice_log(bsl::string* notice_log);
    void set_buz_status(int idx, int status);
private:
    static int flow_control_fun(const std::string& flow_name);
private:
    static std::vector<std::string> _s_flow_control_list;
    std::vector<int> _buz_status;
}; // class FlowControlManager

} // namespace feedas
} // namespace feed

#endif // BAIDU_NATIVA_ADS_FEEDAS_FRAMEWORK_FEEDAS_FLOW_CONTROL_MANAGER_H