#include "redis_helper.h"
#include "feedas_adv_data.h"
#include "realtime_redis.pb.h"
#include "feedas_thread_data.h"

namespace feed {
namespace feedas {

// callback
void OnRPC(baidu::rpc::RedisResponse* response, baidu::rpc::Controller* cntl) {
    ;
}

void IaaOnRPC(baidu::rpc::RedisResponse* response, baidu::rpc::Controller* cntl, 
            uint32_t len, uint32_t* result) {
    if (response && cntl && result) {
        CDEBUG_LOG("before IaaOnRPC result[%u]", *result);
        if (!cntl->Failed() && response->reply_size() > 0) {
            if (g_switches_on(buy_sell_redis_v1) && response->reply_size() != len) {
                CWARNING_LOG("length unmatch, expect[%u] but[%u]", len, response->reply_size());
                return;
            }
            for (size_t i = 0; i < response->reply_size() && *result == 0; i++) {
                const baidu::rpc::RedisReply& reply = response->reply(i);
                if (reply.is_nil() || !reply.is_string()) {
                    continue;
                }
                *result = atoi(reply.data().as_string().c_str());
            }
        }
        CDEBUG_LOG("after IaaOnRPC result[%u]", *result);
    }
}

void IaaInstallOnRPCNew(baidu::rpc::RedisResponse* response, 
        baidu::rpc::Controller* cntl, 
        std::vector<std::vector<advt_data_t*>> *result,
        uint32_t *response_result) {
    if (response && cntl && result) {
        if (cntl->Failed()) {
            CDEBUG_LOG("cntl failed");
            return;
        }
        if (response->reply_size() == result->size()) {
            CDEBUG_LOG("length match");
            for (size_t i = 0; i < response->reply_size(); i++) {
                auto advs = (*result)[i];
                if (advs.size() == 0) {
                    continue;
                }
                const baidu::rpc::RedisReply& reply = response->reply(i);
                if (reply.is_nil() || !reply.is_string()) {
                    continue;
                }
                for (auto &adv: advs) {
                    CDEBUG_LOG("before IaaInstallOnRPC result[%u]", adv->install_flag);
                    adv->install_flag = atoi(reply.data().as_string().c_str());
                    if (g_switches_on(buy_sell_redis_v1)) {
                        *response_result = max(*response_result, adv->install_flag);
                    }

                    CDEBUG_LOG("after IaaInstallOnRPC result[%u]", adv->install_flag);
                }
            }
        } else {
            CDEBUG_LOG("length unmatch");
        }
    }
}

void AntouFreqOnRPCNew(baidu::rpc::RedisResponse* response, 
        baidu::rpc::Controller* cntl, 
        std::vector<std::vector<advt_data_t*>> *result,
        uint32_t *response_result) {
    if (response && cntl && result) {
        if (cntl->Failed()) {
            CDEBUG_LOG("cntl failed");
            return;
        }
        if (response->reply_size() == result->size()) {
            CDEBUG_LOG("length match");
            for (size_t i = 0; i < response->reply_size(); i++) {
                auto advs = (*result)[i];
                if (advs.size() == 0) {
                    continue;
                }
                const baidu::rpc::RedisReply& reply = response->reply(i);
                if (reply.is_nil() || !reply.is_string()) {
                    continue;
                }
                for (auto &adv: advs) {
                    CDEBUG_LOG("before AntouFreqOnRPC result[%u]", adv->antou_freq_value);
                    adv->antou_freq_value = atoi(reply.data().as_string().c_str());
                    if (g_switches_on(buy_sell_redis_v1)) {
                        *response_result = max(*response_result, adv->antou_freq_value);
                    }
                    CDEBUG_LOG("after AntouFreqOnRPC result[%u]", adv->antou_freq_value);
                }
            }
        } else {
            CDEBUG_LOG("length unmatch");
        }
    }
}


void IncrOnRPC(baidu::rpc::RedisResponse* response, baidu::rpc::Controller* cntl, 
            uint32_t len, uint32_t* result) {
    if (response && cntl && result) {
        if (cntl->Failed()) {
            CWARNING_LOG("cntl failed");
            return;
        }
        len *= 2;
        if (response->reply_size() == len) {
            CDEBUG_LOG("length match");
            for (size_t i = 0; i < len; i += 2) {
                const baidu::rpc::RedisReply& reply = response->reply(i);
                if (reply.is_nil() || !reply.is_integer()) {
                    CWARNING_LOG("reply is nil or not integer [%s]", 
                            baidu::rpc::RedisReplyTypeToString(reply.type()));
                    continue;
                }

                *result = max(*result, reply.integer());
                CDEBUG_LOG("after INCR result[%u]", *result);
            }
        } else {
            CWARNING_LOG("length unmatch, expect[%u] but[%u]", len, response->reply_size());
        }
    } else {
        CWARNING_LOG("response or cntl is null");
    }
}

void ParseMtCompOnRPC(baidu::rpc::RedisResponse* response, baidu::rpc::Controller* cntl, void *result) {
    if (response && cntl && result) {
        if (cntl->Failed()) {
            CWARNING_LOG("cntl failed");
            return;
        }
        if (response->reply_size() == 1) {
            const baidu::rpc::RedisReply& reply = response->reply(0);
            if (reply.is_nil()) {
                CDEBUG_LOG("reply is nil");
                return;
            }
            if (!reply.is_string()) {
                CWARNING_LOG("reply is nil or not string [%s]", 
                        baidu::rpc::RedisReplyTypeToString(reply.type()));
                return;
            }
            feed::feedas::realtime::RealtimeMtCompRes protobuf_result;
            protobuf_result.ParseFromString(reply.c_str());

            RealtimeMtCompMeta* meta_result = static_cast<RealtimeMtCompMeta*>(result);
            meta_result->eshow = protobuf_result.eshow();
            meta_result->click = protobuf_result.click();
            meta_result->bid = protobuf_result.bid();
            meta_result->timestamp = protobuf_result.timestamp();
            CDEBUG_LOG("eshow[%u] click[%u] bid[%llu] timestamp[%u]", 
                meta_result->eshow, meta_result->click, meta_result->bid, meta_result->timestamp);
        } else {
            CWARNING_LOG("length unmatch, expect[%u] but[%u]", 1, response->reply_size());
        }
    } else {
        CWARNING_LOG("response or cntl is null");
    }
}

// bvar
static constexpr char* redis_desc_names[] = {
    "iaa_buy_redis",
    "iaa_freq_redis",
    "iaa_install_redis",
    "antou_freq_redis",
    "mt_comp_redis"
};

int RedisRecorderManager::initialize() {
    constexpr uint32_t redis_size = sizeof(redis_desc_names) / sizeof(char*);

    for (size_t i = 0; i < redis_size; i++) {
        std::string redis_desc_name = redis_desc_names[i];
        if (redis_indexs.count(redis_desc_name) == 0) {
            redis_indexs[redis_desc_name] = i;
        } else {
            CFATAL_LOG("repeated redis_desc_name[%s]", redis_desc_names[i]);
            return -1;
        }

        CWARNING_LOG("insert redis_desc_name[%u][%s]", i, redis_desc_name.c_str());

        RedisRecorder& read_redis_recorder = *(new RedisRecorder);
        read_redis_recorder.set_name(std::string(redis_desc_names[i]) + "_read");
        read_redis_recorders.push_back(&read_redis_recorder);

        RedisRecorder& write_redis_recorder = *(new RedisRecorder);
        write_redis_recorder.set_name(std::string(redis_desc_names[i]) + "_write");
        write_redis_recorders.push_back(&write_redis_recorder);
    }
    CWARNING_LOG("success initialize redis recorder manager");

    return 0;
}

void RedisRecorderManager::record(uint32_t redis_index, 
        REQUEST_MODE request_mode, const baidu::rpc::Controller& cntl, bool miss) {
    if (redis_index >= redis_indexs.size()) {
        CFATAL_LOG("invalid redis index[%u]", redis_index);
        return;
    }
    if (request_mode != REQUEST_MODE::NIL_MODE) {
        auto& recorder = request_mode == REQUEST_MODE::READ_MODE ? 
                read_redis_recorders[redis_index] : write_redis_recorders[redis_index];
        if (cntl.Failed()) {
            recorder->fail_ratio << 10000;
        } else {
            recorder->fail_ratio << 0;
            recorder->miss_ratio << (miss ? 10000 : 0);
        }
        recorder->latency << cntl.latency_us();

        CDEBUG_LOG("redis[%s] record fail[%u] miss[%u]", 
                redis_desc_names[redis_index], cntl.Failed(), miss);
    }
}

// redis
bool RedisHelper::join() {
    // wait
    if (check_redis() && redis_send_stat && !redis_recv_stat) {
        CDEBUG_LOG("%s begin join", redis_desc_name.c_str());
        redis_recv_stat = true;
        {
            ::im::gst::QueryEnvCaptureGuard query_env;
            baidu::rpc::Join(cntl.call_id());
        }

        if (g_switches_on(buy_sell_redis_v1) && 
                request_mode != REQUEST_MODE::NIL_MODE && redis_index >= 0) {
            RedisRecorderManager::instance().record(redis_index, request_mode, cntl, redis_response_value == 0);
            CDEBUG_LOG("redis[%s] set latency[%u] fail[%u] miss[%u]", 
                    redis_desc_name.c_str(), cntl.latency_us(), cntl.Failed(), redis_response_value == 0);
            
            if (g_switches_on(buy_sell_debug)) {
                std::string tmp;
                debugString(tmp);
                CDEBUG_LOG("redis[%s] debug[%s]", redis_desc_name.c_str(), tmp.c_str());
            }
            request_mode = REQUEST_MODE::NIL_MODE;
        }
        CDEBUG_LOG("%s end join", redis_desc_name.c_str());
        return true;
    }
    return false;
}


void RedisHelper::debugString(std::string &str) const {
    if (g_switches_on(buy_sell_debug) && redis_send_stat && redis_keys.size() > 0) {
        uint32_t step = 1;

        if (redis_recv_stat) {
            if (redis_keys.size() == redis_response.reply_size()) {
                ;
            } else if (redis_keys.size() * 2 == redis_response.reply_size()) {
                step = 2;
            } else {
                CWARNING_LOG("length unmatch requst[%u] reply[%u]", redis_keys.size(), redis_response.reply_size());
                return;
            }
        }

        auto redis_key_iter = redis_keys.cbegin();

        for (int i = 0; i < redis_keys.size(); ++i, ++redis_key_iter) {
            const char* request = redis_key_iter->first.c_str();
            std::string reply_str = "";

            if (redis_recv_stat) {
                const auto& reply = redis_response.reply(i * step);
                if (reply.is_nil()) {
                    base::string_appendf(&reply_str, "%s:", baidu::rpc::RedisReplyTypeToString(reply.type()));
                } else if (reply.is_string()) {
                    base::string_appendf(&reply_str, "%s:%s", baidu::rpc::RedisReplyTypeToString(reply.type()), reply.c_str());
                } else if (reply.is_integer()) {
                    base::string_appendf(&reply_str, "%s:%d", baidu::rpc::RedisReplyTypeToString(reply.type()), reply.integer());
                } else if (reply.is_array()) {
                    base::string_appendf(&reply_str, "%s:%d", baidu::rpc::RedisReplyTypeToString(reply.type()), reply.size());
                } else if (reply.is_error()) {
                    base::string_appendf(&reply_str, "%s:%s", baidu::rpc::RedisReplyTypeToString(reply.type()), reply.error_message());
                } else {
                    base::string_appendf(&reply_str, "%s:", baidu::rpc::RedisReplyTypeToString(reply.type()));
                }
            }

            base::string_appendf(&str, "[%u:%s->%s] ", i, request, reply_str.c_str());
        }

        return;
    }
}


}
}