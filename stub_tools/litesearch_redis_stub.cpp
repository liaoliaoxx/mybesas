/***********************************************************************
 * 
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 *
 ***********************************************************************/


/**
 * @file    client_redis_stub.cpp
 * @author  hewu(hewu@baidu.com)
 * @date    2018-11-25 21:29:50
 * @brief   redis stub client 
 *
 **/

#include <iostream>
#include <fstream>
#include <gflags/gflags.h>
#include <base/logging.h>
#include <base/comlog_sink.h>
#include "Configure.h"
#include "com_log.h"
#include "baidu/rpc/channel.h"
#include "baidu/rpc/redis.h"
#include "boost/algorithm/string.hpp"
#include "json_to_pb.h"
#include "litesearch_redis_adv_info.pb.h"
#include "litesearch_nores_redis_adv_info.pb.h"
#include "nl_redis_cache_info.pb.h"
#include "baidu/rpc/policy/gzip_compress.h"

class StubRedisClient {
public:
    // 初始化redis交互channel
    int init_redis_channel();
    // 桩数据准备
    int data_process();
    // 交互
    int interact_with_local_redis();
private:
    int add_command_set(std::vector<std::string>& elements);
    int add_nores_command_set(std::vector<std::string>& elements);
    int add_nl_command_set(std::vector<std::string>& elements);
    int add_compress_nl_command_set(std::vector<std::string>& elements);
    int add_incr_command_set(std::vector<std::string>& elements);
    int add_command_set_string(std::vector<std::string>& elements);
    // redis通信channel
    baidu::rpc::Channel _redis_channel;
    // redis请求
    baidu::rpc::RedisRequest _redis_req;
    // redis返回
    baidu::rpc::RedisResponse _redis_res;
};

int StubRedisClient::init_redis_channel() {
    //get port
    comcfg::Configure conf;
    int ret = conf.load("./conf", "redis_stub.conf");
    if (0 != ret)  {
        CFATAL_LOG("load conf failed");
        return ret;
    }

    int32_t port  = conf["server_port"].to_int32();
    bsl::string ip_port;
    ip_port.appendf("%s:%d", "127.0.0.1", port);

    baidu::rpc::ChannelOptions options;
    options.protocol = baidu::rpc::PROTOCOL_REDIS;
    options.connection_type = "short";
    options.timeout_ms = 1000;
    options.max_retry = 0;
    if (_redis_channel.Init(ip_port.c_str(), &options) != 0) {
        CFATAL_LOG("Fail to initialize redis channel");
        return -1;
    }

    CDEBUG_LOG("Success to init redis channel");
    return 0;
}

int StubRedisClient::data_process() {
    // 逐行读取数据
    std::ifstream file_in("./data/data.txt");
    if (!file_in.is_open()) {
        CWARNING_LOG("Fail to open data file[./data.txt]");
        return -1;
    }

    // 整行文本
    std::string line;
    // 整行按分隔符切分后结果
    std::vector<std::string> elements;
    while (getline(file_in, line)) {
        if (line.empty()) {
            CWARNING_LOG("Empty line");
            continue;
        }
        elements.clear();

        // 按分隔符切分到vector
        boost::split(elements, line, boost::is_any_of("\t"));
        if (elements.empty()) {
            CWARNING_LOG("Fail to split line[%s]", line.c_str());
            continue;
        }

        // 按命令类型分配到各自执行函数
        if (elements[0] == "SET") {
            add_command_set(elements);
        } else if (elements[0] == "SET_STRING") {
            add_command_set_string(elements);
        } else if (elements[0] == "NORESSET") {
            add_nores_command_set(elements);
        } else if (elements[0] == "NLSET") {
            add_nl_command_set(elements);
        } else if (elements[0] == "NLCSET") {
            add_compress_nl_command_set(elements);
        } else if (elements[0] == "INCRSET") {
            add_incr_command_set(elements);
        } else {
            CWARNING_LOG("Command[%s] hasn't be supported in this stub",
                    elements[0].c_str());
        }
    }

    return 0;
}

int StubRedisClient::add_incr_command_set(std::vector<std::string>& elements) {
    if (elements.size() != 3) {
        CWARNING_LOG("Command SET should have three elements(SET KEY VALUE)");
        return -1;
    }

    std::string value = elements[2];
    // add command
    //uint32_t key_ttl = 2 * 3600;
    _redis_req.AddCommand("SET %s %b",
            elements[1].c_str(), value.c_str(), value.size());
    CDEBUG_LOG("add redis command SET %s %s",
            elements[1].c_str(), value.c_str());

    return 0;
}

int StubRedisClient::add_nores_command_set(std::vector<std::string>& elements) {
    // set key value
    if (elements.size() != 3) {
        CWARNING_LOG("Command SET should have three elements(SET KEY VALUE)");
        return -1;
    }

    feed::feedas::LiteSearchNoresRedisCache redis_info;
    if (!JsonToProtoMessage(elements[2], &redis_info)) {
        CWARNING_LOG("Fail to trans json[%s] to pb", elements[2].c_str());
        return -1;
    }

    std::string value;
    if (!redis_info.SerializeToString(&value)) {
        CWARNING_LOG("Fail to serialize[%s]", redis_info.ShortDebugString().c_str());
        return -1;
    }

    // add command
    //uint32_t key_ttl = 2 * 3600;
    _redis_req.AddCommand("SET %s %b",
            elements[1].c_str(), value.c_str(), value.size());
    CDEBUG_LOG("add redis command SET %s %s",
            elements[1].c_str(), redis_info.ShortDebugString().c_str());

    return 0;
}

int StubRedisClient::add_nl_command_set(std::vector<std::string>& elements) {
    // set key value
    if (elements.size() != 3) {
        CWARNING_LOG("Command SET should have three elements(SET KEY VALUE)");
        return -1;
    }

    feed::NlRedisInfo redis_info;
    if (!JsonToProtoMessage(elements[2], &redis_info)) {
        CWARNING_LOG("Fail to trans json[%s] to pb", elements[2].c_str());
        return -1;
    }

    std::string value;
    if (!redis_info.SerializeToString(&value)) {
        CWARNING_LOG("Fail to serialize[%s]", redis_info.ShortDebugString().c_str());
        return -1;
    }

    // add command
    //uint32_t key_ttl = 2 * 3600;
    _redis_req.AddCommand("SET %s %b",
            elements[1].c_str(), value.c_str(), value.size());
    CDEBUG_LOG("add redis command SET %s %s",
            elements[1].c_str(), redis_info.ShortDebugString().c_str());

    return 0;
}

int StubRedisClient::add_compress_nl_command_set(std::vector<std::string>& elements) {
    // set key value
    if (elements.size() != 3) {
        CWARNING_LOG("Command SET should have three elements(SET KEY VALUE)");
        return -1;
    }

    feed::NlRedisInfo redis_info;
    if (!JsonToProtoMessage(elements[2], &redis_info)) {
        CWARNING_LOG("Fail to trans json[%s] to pb", elements[2].c_str());
        return -1;
    }

    base::IOBuf tmp_request_buf;
    base::IOBufAsZeroCopyOutputStream request_wrapper(&tmp_request_buf);
    if (redis_info.SerializeToZeroCopyStream(&request_wrapper) == false) {
        CWARNING_LOG("fail serialize");
        return -1;
    }
    baidu::rpc::policy::GzipCompressOptions opt;
    opt.format = google::protobuf::io::GzipOutputStream::ZLIB;
    base::IOBuf zlib_buf;
    if (!baidu::rpc::policy::GzipCompress(tmp_request_buf, &zlib_buf, &opt)) {
        CWARNING_LOG("fail compress");
        return -1;
    }
    std::string value = zlib_buf.to_string();
    // add command
    //uint32_t key_ttl = 2 * 3600;
    _redis_req.AddCommand("SET %s %b",
            elements[1].c_str(), value.c_str(), value.size());
    CDEBUG_LOG("add redis command SET %s %s",
            elements[1].c_str(), redis_info.ShortDebugString().c_str());

    return 0;
}

int StubRedisClient::add_command_set(std::vector<std::string>& elements) {
    // set key value
    if (elements.size() != 3) {
        CWARNING_LOG("Command SET should have three elements(SET KEY VALUE)");
        return -1;
    }
    
    feed::feedas::LiteSearchRedisCache redis_info;
    if (!JsonToProtoMessage(elements[2], &redis_info)) {
        CWARNING_LOG("Fail to trans json[%s] to pb", elements[2].c_str());
        return -1;
    }

    std::string value;
    if (!redis_info.SerializeToString(&value)) {
        CWARNING_LOG("Fail to serialize[%s]", redis_info.ShortDebugString().c_str());
        return -1;
    }

    // add command
    //uint32_t key_ttl = 2 * 3600;
    _redis_req.AddCommand("SET %s %b",
            elements[1].c_str(), value.c_str(), value.size());
    CDEBUG_LOG("add redis command SET %s %s",
            elements[1].c_str(), redis_info.ShortDebugString().c_str());
            
    return 0;
}

int StubRedisClient::add_command_set_string(std::vector<std::string>& elements) {
    // set key value
    if (elements.size() != 3) {
        CWARNING_LOG("Command SET should have three elements(SET KEY VALUE)");
        return -1;
    }

    // add command
    //uint32_t key_ttl = 2 * 3600;
    _redis_req.AddCommand("SET %s %b",
            elements[1].c_str(), elements[2].c_str(), elements[2].size());
    CDEBUG_LOG("add redis command SET %s %s", elements[1].c_str(), elements[2].c_str());

    return 0;
}



int StubRedisClient::interact_with_local_redis() {
    if (_redis_req.command_size() <= 0) {
        return 0;
    }

    baidu::rpc::Controller cntl;
    _redis_channel.CallMethod(NULL, &cntl, &_redis_req, &_redis_res, NULL);
    if (cntl.Failed()) {
        CFATAL_LOG("Fail to access redis-server");
        return -1;
    }

    CDEBUG_LOG("redis rely size[%d]", _redis_res.reply_size());
    
    const baidu::rpc::RedisReply& first_reply = _redis_res.reply(0);
    CDEBUG_LOG("redis reply type", first_reply.type());

    if (first_reply.is_error()) {
        CFATAL_LOG("Fail to set, err_msg[%s]", first_reply.error_message());
        return -1;
    }

    return 0;
}

// 基于brpc的redis client,将文件中数据写入redis-server
int main() {
    StubRedisClient stub_cli;
    if (stub_cli.init_redis_channel() < 0) {
        return -1;
    }

    if (stub_cli.data_process() < 0) {
        return -1;
    }

    if (stub_cli.interact_with_local_redis() < 0) {
        return -1;
    }
    
    return 0;
}
