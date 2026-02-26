#pragma once

#include <unordered_map>
#include <base/logging.h>
#include <baidu/rpc/controller.h>
#include <baidu/rpc/channel.h>
#include <baidu/rpc/partition_channel.h>
#include <baidu/rpc/server.h>
#include <base/string_splitter.h>
#include <sstream>
#include "client_option_conf.yacl.h"
#include "debugpf.h"

namespace feed {
namespace feedas {

class ControllerChecker {
public:
    // 判断controller是否出错
    // 1. Output:
    //   sub_failed_count: 返回子channel出错的数量
    // 2. Return:
    //   整个请求是否成功，如果有分库，则失败数<fail_limit时为成功
    static bool __check_controller_normal(baidu::rpc::Controller* cntl, int* sub_failed_count = NULL) {
        if (sub_failed_count) {
            *sub_failed_count = cntl->Failed() ? 1 : 0;
        }
        if (cntl->Failed()) {
            CWARNING_LOG("cntl failed, error[%d]: %s ", cntl->ErrorCode(), cntl->ErrorText().c_str());
            return false;
        } else {
            return true;
        }
    }

    // DynamicPartitionChannel的Controller有三层：
    // 1.cntl(只要有一个sub_sub_cntl失败则状态为失败)
    //   2.sub_cntl(超过fail_limit个sub_sub_cntl失败状态才会被置为失败)
    //     3.sub_sub_cntl_list(sub_channle自身状态)
    static bool __check_controller_dync(baidu::rpc::Controller* cntl, int* sub_failed_count = NULL) {
        if (sub_failed_count) {
            *sub_failed_count = 0;
        }
        bool total_check = true;

        // CDEBUG_LOG("cntl: %d", cntl->ErrorCode());
        const baidu::rpc::Controller* sub_cntl = cntl->sub(0);
        if (sub_cntl == NULL) {
            total_check = false;
        } else {
            total_check = !sub_cntl->Failed();
            // CDEBUG_LOG("sub cntl: %d", sub_cntl->ErrorCode());

            for (int i = 0; i < sub_cntl->sub_count(); ++i) {
                const baidu::rpc::Controller* sub_sub_cntl = sub_cntl->sub(i);
                // CDEBUG_LOG("sub sub cntl: %d", sub_sub_cntl->ErrorCode());
                if (sub_sub_cntl == NULL || sub_sub_cntl->Failed()) {
                    if (sub_sub_cntl) {
                        CWARNING_LOG("sub_cntl[%d] failed, error[%d]: %s",
                            i, sub_sub_cntl->ErrorCode(), sub_sub_cntl->ErrorText().c_str());
                    }
                    if (sub_failed_count) {
                        *sub_failed_count += 1;
                    }
                }
            }
        }

        return total_check;
    }

    // check controller
    static bool check(baidu::rpc::Controller* cntl, int* sub_failed_count = NULL) {
        if (!cntl) {
            return false;
        }

        if (cntl->sub_count() == 0) { // 普通channel的controller
            return __check_controller_normal(cntl, sub_failed_count);
        } else if (cntl->sub_count() == 1) { // SelectiveChannel/DynamicPartitionChannel
            return __check_controller_dync(cntl, sub_failed_count);
        }
        // 暂时不支持ParallelChannel/PartitionChannel
        return false;
    }

    // 收集debugpf信息
    static int collect_debug_res(baidu::rpc::Controller& cntl, const char* path = NULL) {
        if (!D_IS_DEBUG_CONTEXT()) {
            return 0;
        }
        if (cntl.sub_count() == 0) {
            if (!cntl.response_attachment().empty()) {
                std::string data = cntl.response_attachment().to_string();
                if (path == NULL) {
                    D_MERGE(data.c_str(), data.size());
                } else {
                    // D_MERGE不支持微分库, 只能将其value json化存储在pamxier节点下
                    std::ostringstream oss;
                    D_DUMP_JSON(data.c_str(), data.size(), oss);
                    D_BRIEF(path, "%s", oss.str().c_str());
                }
            }
        } else if (cntl.sub_count() == 1) {
            const baidu::rpc::Controller* sub_cntl = cntl.sub(0);
            for (int i = 0; i < sub_cntl->sub_count(); ++i) {
                const baidu::rpc::Controller* sub_sub_cntl = sub_cntl->sub(i);
                if (sub_sub_cntl == NULL || sub_sub_cntl->Failed()) {
                    continue;
                }
                if (!sub_sub_cntl->response_attachment().empty()) {
                    std::string data = sub_sub_cntl->response_attachment().to_string();
                    if (path == NULL) {
                        D_MERGE(data.c_str(), data.size());
                    } else {
                        std::stringstream group_path;
                        group_path << path << "_" << i;
                        std::ostringstream oss;
                        D_DUMP_JSON(data.c_str(), data.size(), oss);
                        D_BRIEF(group_path.str().c_str(), "%s", oss.str().c_str());
                    }
                }
            }
        }
        return 0;
    }
};

// 实现一个BackupChannel，用于解决D平台流量转发的问题。
// 当前PaMixer请求下游D平台，实现是分别根据D平台和PS
// 平台创建了2个baidu::rpc::Channel，然后根据实验ID选择
// 某个channel进行流量转发。当前D平台部署重启是全机房
// 直接重启的，baidu::rpc::Channel无法感知到这种情况，因
// 在D平台部署重启时，会丢该机房D平台的所有流量。
// BackupChannel实现增加一个PS平台的channel作为backup，当
// 任何时候请求D平台失败时，请求PS平台的channel进行流量
// 转发。
template<typename BaseChannel>
class BackupChannel : public BaseChannel {
public:
    BackupChannel(const std::string& service_name, const std::string& platform)
        : BaseChannel(), _service_name(service_name),
        _platform(platform), _backup_channel(NULL) {}
    ~BackupChannel() {}
    // We don't own the backup_channel pointer
    void set_backup_channel(baidu::rpc::Channel* backup_channel) {
        _backup_channel = backup_channel;
    }
    // Reset会导致controller里设置的信息丢失，在我们目前的使用方式下没问题
    void CallMethod(const google::protobuf::MethodDescriptor* method,
        google::protobuf::RpcController* controller,
        const google::protobuf::Message* request,
        google::protobuf::Message* response,
        google::protobuf::Closure* done) {
        baidu::rpc::Controller* cntl = dynamic_cast<baidu::rpc::Controller*>(controller);
        if (g_switches_on(fix_pointer_problem)) {
            if (cntl == NULL) {
                CFATAL_LOG("create cntl failed");
                return;
            }
        }
        {
            ::im::gst::QueryEnvCaptureGuard query_env;
            BaseChannel::CallMethod(method, cntl, request, response, done);
        }
        // 成功则直接返回
        if (ControllerChecker::check(cntl)) {
            CDEBUG_LOG("Backup channel[%s:%s] request success, will not call _backup_channel",
                _service_name.c_str(), _platform.c_str());
            return;
        }
        // 由于我们无法区分请求失败到底是因为D平台bns在重启的窗口期内失效，还是请求D平台超时。
        // 对于D平台bns失效的情况，需要请求Backup Channel.
        if (is_rpc_timed_out(cntl)) {
            CDEBUG_LOG("Backup channel[%s:%s] timed out, latency %lluus",
                _service_name.c_str(), _platform.c_str(), cntl->latency_us());
            return;
        }
        CWARNING_LOG(
            "Send rpc to [%s:%s] failed, time %lldus, use backup channel to restart the RPC",
            _service_name.c_str(), _platform.c_str(), cntl->latency_us());
        cntl->Reset();
        {
            ::im::gst::QueryEnvCaptureGuard query_env;
            _backup_channel->CallMethod(method, cntl, request, response, done);
        }
    }
private:
    // 简单通过rpc时间是否超过2ms来判断是否是BNS失效还是超时
    bool is_rpc_timed_out(baidu::rpc::Controller* controller) {
        return (controller->latency_us() / 1000 >= 2);
    }
private:
    // 当前channel所在的service名字
    std::string _service_name;
    // 当前channel所在的平台
    std::string _platform;
    // 如果请求当前channel失败时，则fallback到这个备用channel上
    baidu::rpc::ChannelBase* _backup_channel;
};

class BaiduRpcClient {
public:
    BaiduRpcClient() : _default_channel(NULL) {}

    bool init(const std::string& name, const yacl::VectorWrapper<pa::dsp::util::BaiduRpcClientOption>& options) {
        for (int idx = 0; idx < options.size(); ++idx) {
            const auto& co = options.Get(idx);
            if (name != co.name()) {
                continue;
            } else {
                baidu::rpc::ChannelOptions option;
                option.succeed_without_server = true;
                option.connect_timeout_ms = co.connect_timeout_ms();
                option.timeout_ms = co.timeout_ms();
                option.max_retry = co.max_retry();
                option.connection_type = (baidu::rpc::ConnectionType)co.connection_type();
                option.protocol = (baidu::rpc::ProtocolType)co.protocol_type();
                baidu::rpc::Channel* channel = new baidu::rpc::Channel;
                if (channel->Init(
                    co.server_desc().c_str(), co.load_balance().c_str(), &option) != 0) {
                    CFATAL_LOG("Init channel with %s failed", co.server_desc().c_str());
                    return false;
                }
                _default_channel = channel;
                _channel_map["ps"] = channel;
                for (int idx2 = 0; idx2 < co.data_platform().size(); ++idx2) {
                    const auto& d = co.data_platform().Get(idx2);
                    // 如果是disable的，则直接忽略该d平台.主要是针对bp/bpoff平台上
                    // 带有D平台实验id的流量，不能转发给线上D平台
                    if (!d.is_enabled()) {
                        CWARNING_LOG("data platform [%s:%s] disabled, ignore", co.name().c_str(), d.platform().c_str());
                        continue;
                    }
                    CDEBUG_LOG("platform[%s:%s] enabled, add BackupChannel",
                        co.name().c_str(), d.platform().c_str());
                    BackupChannel<baidu::rpc::Channel>* chan
                        = new BackupChannel<baidu::rpc::Channel>(co.name(), d.platform());
                    chan->set_backup_channel(get_default_channel());
                    channel = chan;
                    if (channel->Init(
                        d.server_desc().c_str(), co.load_balance().c_str(), &option) != 0) {
                        CFATAL_LOG("Init channel with %s failed", d.server_desc().c_str());
                        return false;
                    }
                    _channel_map[d.platform()] = channel;
                }
                return true;
            }
        }
        CFATAL_LOG("Create baidu rpc client for %s failed, no configuration found", name.c_str());
        return false;
    }

    ~BaiduRpcClient() {
        _default_channel = NULL;
        for (auto item : _channel_map) {
            delete item.second;
        }
        _channel_map.clear();
    }
    baidu::rpc::Channel* get_default_channel() const {
        return dynamic_cast<baidu::rpc::Channel*> (_default_channel);
    }
    baidu::rpc::Channel* get_channel_by_name(const std::string& name) const {
        auto it = _channel_map.find(name);
        return dynamic_cast<baidu::rpc::Channel*> (it != _channel_map.end() ? it->second : _default_channel);
    }

private:
    baidu::rpc::ChannelBase* _default_channel;
    // Stub for different platforms, d0/d1/...
    std::unordered_map<std::string, baidu::rpc::ChannelBase*> _channel_map;
};

} // namespace feed
} // namespace feedas
