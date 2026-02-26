/***************************************************************************
 * 
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/feedas_rcv_url.h
 * @author fangyanwu(com@baidu.com)
 * @date 2016/12/03 16:15:39
 * @brief 
 *  
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDAS_RCV_URL_H
#define  APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDAS_RCV_URL_H

#include "stdlib.h"
#include "stdint.h"
#include "string.h"

namespace feed {
namespace feedas {

const int MAX_RCV_URL_LEN = 1024*4*4;
const int MAX_K_FIELD_LEN = 1024*3;
const char ASPLOG_KFIELD_SEPERATOR = (char)1;

#ifndef u_char
typedef unsigned char u_char;
#endif

#ifndef u_int32
typedef unsigned int u_int32;
#endif

#ifndef u_int16
typedef unsigned short u_int16;
#endif

struct rcv_s_t {
    u_int32 s1;
    u_int32 s2;
};

struct rcv_mac_t {
    u_int32 mac[4];
    u_int32 key;
};

// 参考链接: http://wiki.baidu.com/pages/viewpage.action?pageId=915466490
typedef struct _rcv_fc_url_v6_i_t {
    unsigned char version; // 值为6   -------升级字段
    uint32_t   accessid;   // Anti产品线id，由Anti根据反作弊业务分配，不会考虑其它下游依赖。唯一约束：一旦确定将不会更改。
    uint16_t   check_sum;  // I域校验和
    uint32_t   dtime;      // 展现时间，单位秒
    uint64_t   winfoid;    // 广告id，保证全局唯一
    uint64_t   descid;     // 创意id
    uint64_t   unitid;     // 单元id   -------升级字段
    uint32_t   price;      // 点击价格，对应shifen url的price，单位分，范围[10,99999]，默认值不能填0
    uint32_t   bid;        // 竞价价格，对应shifen url的bid，单位分，范围[1，99999]，默认值不能填0
    uint32_t   rank;       // 广告排名，值从1开始
    uint32_t   userid;     // 广告主id
    uint64_t   wordid;     // 关键词id
    uint64_t   planid;     // 计划id   -------升级字段
    uint32_t   cmatch;     // 投放频道，默认填0
    uint32_t   wmatch;     // 匹配模式，范围(0,1,2,15,31,63,20)，默认填0
    uint32_t   dipaddr;    // 展现ip，通过inet_pton从点分格式转换，默认填0，填默认值需要通知anti
    uint32_t   drate;      // 展现系数，默认填0 cpm产品复用该字段11发计费 默认没有二跳
    rcv_s_t    svalue;     // searchid，检索唯一id
    rcv_mac_t  mac;        // 唯一签名
    uint32_t   charge_appid;  // 一站式计费平台appid， 找计费平台 分配
    uint8_t    dispip6[16]; // 展现ip， ipv6格式，通过inet_pton转换，网络字节序，与dipaddr 互斥
    char   buffer[24]   ;    // 保留字段，默认填0
} rcv_fc_url_v6_i_t;

struct rcv_buf_t {
    u_int32 len;
    char buf[MAX_RCV_URL_LEN];
};

struct rcv_url_buf_t {
    rcv_url_buf_t() {
        clear();
    }
        
    void clear() {
        memset((void*)&rcv_url_i_v6, 0, sizeof(rcv_fc_url_v6_i_t));
        rcv_url_j.len = 0;
        rcv_url_j.buf[0] = 0;
        rcv_url_k.len = 0;
        rcv_url_k.buf[0] = 0;
        result.buf[0] = 0;
        result.len = 0;
        tmp_buf[0] = 0;
    }

    rcv_fc_url_v6_i_t rcv_url_i_v6; //unit id 32bit to  64bit
    rcv_buf_t rcv_url_j;		// j值缓冲区
    rcv_buf_t rcv_url_k;		// k值缓冲区
    rcv_buf_t result;				// 最终url的缓冲区，真正的url应该是\0结尾的一个字符串
    char tmp_buf[MAX_RCV_URL_LEN * 2 + 1];	// 临时缓冲区，用作中间数据
};

// 计费串透传url名称
struct rcv_url_name_t {
    rcv_url_name_t() : url_name("") {};  
    rcv_url_name_t(const char* rcv_name) : url_name(rcv_name) {}; // 主计费串url名称
    rcv_url_name_t(const char* rcv_name, uint32_t mt_id) {
        url_name.appendf("idea%u_%s", mt_id, rcv_name); // 物料层级计费串url名称
    }

    rcv_url_name_t(const char* rcv_name, uint32_t mt_id, size_t index) {
        url_name.appendf("idea%u_opt%zu_%s", mt_id, index, rcv_name); // 多图选项卡特殊物料层级url名称
    }

    bsl::string url_name;
};

}
}

#endif  //APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDAS_RCV_URL_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
