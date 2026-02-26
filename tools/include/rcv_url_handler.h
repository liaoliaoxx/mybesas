/***************************************************************************
 * 
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/rcv_url_handler.h
 * @author zhouhaiyu(zhouhaiyu@baidu.com)
 * @date 2021-6-7 10:10:48
 * @brief bfid_bxst_tools
 *  
 **/

#ifndef APP_ECOM_FEED_FEEDAS_FEEDAS_RCV_URL_HANDLER_H
#define APP_ECOM_FEED_FEEDAS_FEEDAS_RCV_URL_HANDLER_H

#include "feedas_defines.h"
#include "stdint.h"
#include "bfid_bxst.pb.h"

namespace feed {
namespace feedas {

#define ENCODE_PARAM(_idx, _field_name, _stage_name, _buffer, _buf_len) \
do { \
    if (!check_buffer_length(_buffer, _buffer + _idx, sizeof(_field_name), _buf_len, #_stage_name)) { \
        return -1; \
    } \
    memcpy(_buffer + _idx, &_field_name, sizeof(_field_name)); \
    _idx += sizeof(_field_name); \
} while(0)

#define ENCODE_PARAM_STR(_idx, _field_name, _stage_name, _buffer, _buf_len) \
do { \
    if (!check_buffer_length(_buffer, _buffer + _idx, _field_name.length(), _buf_len, #_stage_name)) { \
        return -1; \
    } \
    memcpy(_buffer + _idx, _field_name.c_str(), _field_name.length()); \
    _idx += _field_name.length(); \
} while(0)

#define ENCODE_PARAM_C_STR(_idx, _field_name, _stage_name, _buffer, _buf_len) \
do { \
    size_t len = strlen(_field_name); \
    if (!check_buffer_length(_buffer, _buffer + _idx, len, _buf_len, #_stage_name)) { \
        return -1; \
    } \
    memcpy(_buffer + _idx, _field_name, len); \
    _idx += len; \
} while(0)

static const int BFID_MAX_BUFFER_LENGTH = 1024;
static const int BXST_MAX_BUFFER_LENGTH = 1024;
static const size_t MAX_ENCODE_STR_LENGTH = 255;
static const uint16_t END_OF_STRING_CHARACTER_LENGTH = 1; // '\0' length
static const char BFID_HEADER_NAME[] = "BFID";
static const char BXST_HEADER_NAME[] = "BXST";

struct BFid {
    BFid() :
        version(0),
        flags(0),
        search_id(0),
        idea_id(0),
        winfo_id(0),
        user_id(0),
        cmatch(0),
        pid(0),
        cid(0),
        match_type(0),
        rank(0),
        channel_id(0),
        query_len(0),
        title_len(0),
        bidword_len(0) {
    }
    uint8_t version; // protocol version
    union {
        struct {
            uint8_t charset : 1; // 0: UTF-8 1: GBK
            uint8_t extend  : 7; // extend field
        };
        uint8_t flags;
    };
    
    uint64_t search_id;
    uint64_t idea_id;
    uint64_t winfo_id;
    uint32_t user_id;
    uint16_t cmatch;
    uint16_t pid;
    uint16_t cid;
    uint16_t match_type;
    uint8_t rank;
    uint8_t channel_id;
    uint8_t query_len;
    uint8_t title_len;
    uint8_t bidword_len;
};

struct BXst {
    BXst() : 
        version(0),
        flags(0),
        search_id(0),
        word_id(0),
        passport(0),
        user_id(0),
        cmatch(0),
        rank(0),
        channel_id(0),
        query_len(0),
        cuid_len(0),
        baiduid_len(0) {
    }
    uint8_t version;     // protocol version
    union {
        struct {
            uint8_t charset : 1; // 0: UTF-8 1: GBK
            uint8_t extend  : 7; // extend field
        };
        uint8_t flags;
    };
    
    uint64_t search_id;
    uint64_t word_id;
    int64_t passport;
    uint32_t user_id;
    uint16_t cmatch;
    uint8_t rank;
    uint8_t channel_id;
    uint8_t query_len;
    uint8_t cuid_len;
    uint8_t baiduid_len;
};

class RcvUrlHandler {
public:
    RcvUrlHandler();
    ~RcvUrlHandler() {}
    // for deserialize_bfid() and deserialize_bxst(), pls refer to:
    // https://console.cloud.baidu-int.com/devops/icode/repos/baidu/im-as/common-nodes/blob/stable:rcvurl/rcv_url_handler.cpp?from=search#L590
    static int serialize_bfid(const feed::feedas::BFidData& bfid_pb, char* buffer, uint32_t buf_len);
    static int serialize_bfid(const feed::feedas::BFidData& bfid_pb, std::string* p_str);
    static int serialize_bxst(const feed::feedas::BXstData& bxst_pb, char* buffer, uint32_t buf_len);
    static int serialize_bxst(const feed::feedas::BXstData& bxst_pb, std::string* p_str);
    static bool check_buffer_length(char* buffer, char* cur_adress, uint32_t field_length, uint32_t total_length, const char* stage);
    static unsigned rcv_url_crc32(const char* s, int len);    
private:
    
};


} // feedas
} // feed

#endif // APP_ECOM_FEED_FEEDAS_FEEDAS_RCV_URL_HANDLER_H