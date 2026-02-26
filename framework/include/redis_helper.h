#pragma once
#include "remix_pub.h"
#include "feedas_defines.h"
#include "feedas_process_data.h"
#include "cache_redis_client_manager.h"
#include "baidu/rpc/channel.h"
#include "baidu/rpc/redis.h"
#include "bvar/bvar.h"

#ifndef _FEEDAS_REDIS_HELPER_H_
#define _FEEDAS_REDIS_HELPER_H_

namespace feed {
namespace feedas {

class advt_data_t;

enum REQUEST_MODE {
    NIL_MODE = 0,
    READ_MODE = 1,
    WRITE_MODE = 2,
};

// do nothing
void OnRPC(baidu::rpc::RedisResponse* response, baidu::rpc::Controller* cntl);
// 解析自增
void IaaOnRPC(baidu::rpc::RedisResponse* response, 
        baidu::rpc::Controller* cntl, uint32_t len, uint32_t* result);
// 自增，读写一起
void IncrOnRPC(baidu::rpc::RedisResponse* response, 
        baidu::rpc::Controller* cntl, uint32_t len, uint32_t *result);

// 已安装屏蔽
void IaaInstallOnRPCNew(baidu::rpc::RedisResponse* response, 
        baidu::rpc::Controller* cntl, std::vector<std::vector<advt_data_t*>> *result, uint32_t *response_result);
// 暗投频控
void AntouFreqOnRPCNew(baidu::rpc::RedisResponse* response, 
        baidu::rpc::Controller* cntl, std::vector<std::vector<advt_data_t*>> *result, uint32_t *response_result);

// 解析protobuf
void ParseMtCompOnRPC(baidu::rpc::RedisResponse* response, baidu::rpc::Controller* cntl, void *result);

struct RedisRecorder {
    std::string monitor_name;
    
    bvar::LatencyRecorder latency;
    bvar::IntRecorder miss_ratio;
    bvar::Window<bvar::IntRecorder> miss_ratio_minute;
    bvar::IntRecorder fail_ratio;
    bvar::Window<bvar::IntRecorder> fail_ratio_minute;

    RedisRecorder() : latency(1800),
            miss_ratio_minute(&miss_ratio, 1800), 
            fail_ratio_minute(&fail_ratio, 1800) {}

    void set_name(const string& _name) {
        monitor_name = _name;
        latency.expose(monitor_name + "_latency");
        miss_ratio_minute.expose_as(monitor_name, "_miss_ratio");
        fail_ratio_minute.expose_as(monitor_name, "_fail_ratio");
    }
};

struct RedisRecorderManager {
public:
    static RedisRecorderManager& instance() {
        static RedisRecorderManager ins;
        return ins;
    }
    
    int initialize();
    void record(uint32_t redis_index, REQUEST_MODE request_mode, const baidu::rpc::Controller& cntl, bool miss);

    int get_redis_index(const string& redis_desc_name) {
        auto res = redis_indexs.find(redis_desc_name);
        if (res != redis_indexs.end()) {
            return res->second;
        }
        return -1;
    }

    RedisRecorderManager() {
        initialize();
    }
private:
    std::vector<RedisRecorder*> read_redis_recorders;
    std::vector<RedisRecorder*> write_redis_recorders;
    std::unordered_map<std::string, uint32_t> redis_indexs;
};


class RedisHelper {
public:
    RedisHelper(const char* _redis_client_name, const char* _redis_desc_name) : 
            redis_client_name(_redis_client_name),
            redis_desc_name(_redis_desc_name) {}
    virtual ~RedisHelper() { deep_clear(); }

    virtual void deep_clear() {
        shallow_clear();
        redis_keys.clear();
        redis_keys_new.clear();
    }

    virtual void shallow_clear() {
        // 不会清理redis_keys
        join();
        redis_response_value = 0;
        redis_compare_value = 0;
        redis_ttl = 0;
        redis_send_stat = false;
        redis_recv_stat = false;
        redis_response_ptr = nullptr;
        redis_values.clear();

        request_mode = REQUEST_MODE::NIL_MODE;
        cntl.Reset();
        redis_request.Clear();
        PROTOBUF_CLEAR(baidu::rpc::RedisResponse, redis_response);
    }

    virtual void initialize() {
        deep_clear();
        if (p_redis_client == nullptr) {
            CHECK_STAT(CacheRedisClientManager::instance() != nullptr, 0, "fail to get redis manager");
            p_redis_client = CacheRedisClientManager::instance()->get_redis_client(redis_client_name);
            // 这里不需要校验enable_status 仅做初始化, 否则会存在误报的情况
            CHECK_STAT_FATAL(p_redis_client != nullptr, 0, "fail to get redis client instance[%s][%s]", 
                            redis_client_name.c_str(), redis_desc_name.c_str());

            redis_index = RedisRecorderManager::instance().get_redis_index(redis_desc_name);
        }
    }

    void bind_result_ptr(void* ptr) {
        redis_response_ptr = ptr;
    }

    void load_redis_key(const bsl::string& key, const uint32_t& value) {
        if (check_redis()) {
            redis_keys.emplace(key, value);
            CDEBUG_LOG("redis [%s] add key[%s] value[%u]", redis_client_name, key.c_str(), value);
        }
    }

    void load_redis_key(const bsl::string& key, const std::string& value) {
        if (check_redis()) {
            redis_keys_new.emplace_back(key);
            redis_values.emplace_back(value);
        }
    }

    void load_redis_key(const bsl::string& key) {
        if (check_redis()) {
            redis_keys_new.emplace_back(key);
        }
    }

    virtual bool read_redis() {
        return _read_redis(OnRPC);
    }

    virtual bool write_and_read_redis() {
        return _write_and_read_redis(OnRPC);
    }

    template<class _Fn, class... _Args>
    bool _read_redis(_Fn&& __f, _Args&&... __args) {
        // 异步读redis
        if (check_redis()) {
            if (!redis_keys.empty()) {
                request_mode = REQUEST_MODE::READ_MODE;
                if (p_redis_client->async_mget(redis_keys, &redis_request, &redis_response, &cntl, 
                        std::forward<_Fn>(__f), std::forward<_Args>(__args)...)) {
                    redis_send_stat = true;
                }
            } else if (!redis_keys_new.empty()) {
                request_mode = REQUEST_MODE::READ_MODE;
                if (p_redis_client->async_mget(redis_keys_new, &redis_request, &redis_response, &cntl, 
                        std::forward<_Fn>(__f), std::forward<_Args>(__args)...)) {
                    redis_send_stat = true;
                }
            }
        }
        return redis_send_stat;
    }

    template<class _Fn, class... _Args>
    bool _write_and_read_redis(_Fn&& __f, _Args&&... __args) {
        // 异步写redis 同时读取写的结果，用于读写keys一致的场景
        if (check_redis() && !redis_keys.empty()) {
            request_mode = REQUEST_MODE::WRITE_MODE;
            if (p_redis_client->async_mincr(redis_keys, &redis_request, &redis_response, &cntl, 
                    std::forward<_Fn>(__f), std::forward<_Args>(__args)...)) {
                redis_send_stat = true;
            }
        }
        return redis_send_stat;
    }

    virtual bool write_redis(uint32_t start_idc_index = 0) {
        // 异步写redis
        if (check_redis()) {
            if (!redis_keys.empty()) {
                request_mode = REQUEST_MODE::WRITE_MODE;
                p_redis_client->async_mincr(redis_keys, start_idc_index);
            } else if (!redis_keys_new.empty()) {
                request_mode = REQUEST_MODE::WRITE_MODE;
                p_redis_client->async_mset(redis_keys_new, redis_values, redis_ttl);
            }
        }
        return redis_send_stat;
    }
    
    bool join();

    virtual void debugString(std::string &str) const;

    bool check_redis() const {
        // 除initialize外，强制写check_redis
        return p_redis_client != nullptr && enable_redis;
    }

    void set_status(bool flag) {
        enable_redis = flag;
    }

    bool get_status() const {
        return enable_redis;
    }

    const auto* get_request() const {
        return &redis_request;
    }

    const auto* get_response() const {
        return &redis_response;
    }

    const auto* get_cntl() const {
        return &cntl;
    }

public:
    std::string redis_desc_name;
    std::string redis_client_name;

    uint32_t redis_response_value;
    uint32_t redis_compare_value;
    uint32_t redis_ttl;
    void* redis_response_ptr;

    bool redis_send_stat{false};
    bool redis_recv_stat{false};

    int32_t redis_index; // redis序号
    REQUEST_MODE request_mode; // 标记这次请求是读还是写

    // 设计时是为了去重考虑
    // 现在存放的值是 device_id : ttl, 且device_id只会写一个
    std::map<bsl::string, uint32_t> redis_keys;
    std::vector<bsl::string> redis_keys_new;
    std::vector<std::string> redis_values;

protected:
    // 只在初始化时赋值，每次pv随td.clear()函数改变，不在clear函数里清理
    bool enable_redis{true};

    NewCacheRedisClient* p_redis_client{nullptr};
    baidu::rpc::Controller cntl;
    baidu::rpc::RedisRequest redis_request;
    baidu::rpc::RedisResponse redis_response;

};

class IaaRedis : public RedisHelper {
public:
    IaaRedis(const char* _redis_desc_name) : RedisHelper(BUY_SELL_REDIS_CLIENT, _redis_desc_name) {}

    void initialize() override {
        if (FLAGS_buy_sell_interact_with_redis && g_switches_on(buy_sell_interact_with_redis)) {
            RedisHelper::initialize();
        }
    }

    bool read_redis() override {
        return RedisHelper::_read_redis(IaaOnRPC, static_cast<uint32_t>(redis_keys.size()), &redis_response_value);
    }

    template <class _Fn>
    bool read_redis(std::vector<std::vector<advt_data_t*>>* value, _Fn funcOnRPC) {
        return RedisHelper::_read_redis(funcOnRPC, value, &redis_response_value);
    }

    bool write_and_read_redis() override {
        return RedisHelper::_write_and_read_redis(IncrOnRPC, static_cast<uint32_t>(redis_keys.size()), &redis_response_value);
    }
private:

};

class RealtimeControlRedis : public RedisHelper {
public:
    RealtimeControlRedis(const char* _redis_desc_name) : 
        RedisHelper(REALTIME_CONTROL_REDIS_CLIENT, _redis_desc_name) {}

    void initialize() override {
        if (FLAGS_buy_sell_interact_with_redis && g_switches_on(enable_realtime_redis)) {
            // 临时的hack策略，后续redis就绪后可以下掉
            redis_client_name = PD()->global_params_conf->realtime_control_redis_client_name();
            RedisHelper::initialize();
        }
    }

    bool read_redis() override {
        return RedisHelper::_read_redis(ParseMtCompOnRPC, redis_response_ptr);
    }
};

}
}

#endif // _FEEDAS_REDIS_HELPER_H_