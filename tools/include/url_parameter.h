#ifndef APP_ECOM_FEED_FEEDAS_TOOLS_INCLUDE_URL_PARAMETER_H
#define APP_ECOM_FEED_FEEDAS_TOOLS_INCLUDE_URL_PARAMETER_H

#include "feedas_defines.h"
#include <vector>
#include <cstdint>

namespace feed {
namespace feedas {

// Charset
class Charset {
public:
    static const uint8_t UTF8 = 1; // UTF-8 编码
    static const uint8_t GBK  = 2; // GBK 编码
};

// Constants
class Constants {
public:

    // 协议统一 header，\xBD (= 189) for bd_*
    static const uint8_t PROTOCOL_HEADER = 0xBD;

    // query_id，bd_* 参数的编号
    static const uint8_t PROTOCOL_QUERY_ID_BD_VID = 1; // 预留，bd_vid 尚未使用二进制编码
    static const uint8_t PROTOCOL_QUERY_ID_BD_BXST = 2;

    // TODO:
    // - 这里由于没有规范化、统一化：值必填 / 值可选、有默认值 的定义
    // - 目前对于必填字段，检查是否是 UNDEFINED 值

    // 未定义的整型值，用于字段初始化
    static const uint8_t UNDEFINED_INT_VAL = 0;
    static const uint8_t UNDEFINED_UINT8_VAL = UINT8_MAX;
    static const uint16_t UNDEFINED_UINT16_VAL = UINT16_MAX;
    static const uint32_t UNDEFINED_UINT32_VAL = UINT32_MAX;
    static const uint64_t UNDEFINED_UINT64_VAL = UINT64_MAX;

    // 未定义的字符串值，用于字段初始化
    static const std::string UNDEFINED_STRING_VAL_REQUIRED;

    // 默认的字符串值，对于可选字段，在为定义情况下使用的值
    static const std::string DEFAULT_STRING_VAL;

    // 未定义的 OptFrom 值
    // 由于 0 == OptFrom::XZH_PUSH 是 OptFrom 的有效值，因此单独定义新的未定义值
    static const uint16_t UNDEFINED_OPT_FROM_VAL = UINT16_MAX;

    // 未定义的 idea_id 值
    // 0 有可能有有效的 idea_id 值：例如未来某个渠道，没有 idea 概念，期望总传 0
    // 因此使用 UINT64_MAX 作为未定义值
    static const uint64_t UNDEFINED_IDEA_ID_VAL = UINT64_MAX;

    // 未定义的 cmatch 值
    // 允许 0 作为有效地 cmatch 值：兼容某些特殊逻辑
    // 因此使用 UINT16_MAX 作为未定义值
    static const uint16_t UNDEFINED_CMATCH_VAL = UINT16_MAX;

    // 未定义的 rank_1_based 值
    // 允许 0 作为有效地 rank_1_based 值：兼容某些特殊逻辑
    // 因此使用 UINT8_MAX 作为未定义值
    static const uint8_t UNDEFINED_RANK_1_BASED_VAL = UINT8_MAX;

};

//
class CRC {
public:
    static uint32_t calc_crc32(const unsigned char *input_bytes, unsigned int input_bytes_len);
    static uint32_t calc_crc32(const std::vector<unsigned char> &input_bytes);
    
private:
    static uint32_t _s_crc_32_tab[];

};
// OptFrom
class OptFrom {
public:

    static const uint16_t XZH_PUSH                      = 0; // 熊掌号push
    static const uint16_t NO_FOLLOW_PUSH                = 1; // 泛关注push
    static const uint16_t XZH                           = 2; // 发布熊掌号(推到号内)
    static const uint16_t FEED_CPC                      = 3; // Feed cpc或者ocpc
    static const uint16_t FC                            = 4; // 凤巢
    static const uint16_t BAIYI                         = 5; // 百意（网盟）
    static const uint16_t FEED_CPM                      = 6; // Feed cpm或者ocpm
    static const uint16_t B_TEST_FLOW                   = 7; // B端测试流量
    static const uint16_t MOBADS                        = 8; // mobads(秋实)
    static const uint16_t ZHITONGCHE                    = 9; // 直通车
    static const uint16_t GRLM                          = 10; // 个人联盟
    static const uint16_t MEDICAL_PROGRAM               = 12; // 医疗行业聚合小程序
    static const uint16_t ECOM_SMS                      = 13; // 电商短信渠道
    static const uint16_t RECOMMEND_PLATFORM            = 14; // 推荐平台
    static const uint16_t APP_OPEN_SCREEN               = 15; // 手百-小程序-开屏
    static const uint16_t APP_SECOND_FLOOR              = 16; // 手百-小程序-二楼
    static const uint16_t APP_PERSONAL_CENTER           = 17; // 手百-小程序-个人-任务中心
    static const uint16_t WISE_BANNER                   = 18; // 手百wise banner
    static const uint16_t APP_LOCAL_CHANNEL             = 19; // 手百地方频道
    static const uint16_t BJH                           = 20; // 百家号
    static const uint16_t QMXSP                         = 21; // 全民小视频
    static const uint16_t APP_WELFARE_CENTER            = 22; // 手百福利中心
    static const uint16_t APP_POINTS_CENTER             = 23; // 手百积分中心
    static const uint16_t SHIXIAOZAOJIE                 = 24; // 时效造节
    static const uint16_t OFFLINE_TUIGUANG              = 25; // 线下推广
    static const uint16_t NATURAL_SEARCH                = 26; // 百度自然搜索，包括自然结果、阿拉丁、熊掌号子链、搜索词推荐直达、语音直达、小程序单卡、小程序Tab、热议tab等
    static const uint16_t INF_FLOW                      = 27; // 百度信息流，非商业，包括信息流直接推荐、落地页自动挂载
    static const uint16_t APP_MY                        = 28; // 手百-我的
    static const uint16_t PROMOTION_MSG                 = 29; // 推广消息
    static const uint16_t SERVER_MSG                    = 30; // 服务消息
    static const uint16_t CUSTOM_SERVICE_MSG            = 31; // 客服消息
    static const uint16_t SHARE                         = 32; // 分享
    static const uint16_t SMALL_PROGRAM_OPEN            = 33; // 小程序打开小程序
    static const uint16_t SCAN_CODE                     = 34; // 扫码
    static const uint16_t SHAN_TOU                      = 35; // 闪投
    static const uint16_t PIN_ZHUAN                     = 36; // 品牌广告
    static const uint16_t TIEBA                         = 37; // 贴吧
    static const uint16_t CRAWLER                       = 38; // 百度爬虫
    static const uint16_t DU_LIFE                       = 39; // 度生活固定入口
    static const uint16_t WUTONG_ALD                    = 40; // 商业阿拉丁
    static const uint16_t WUTONG_ZSYX                   = 41; // 知识营销
    static const uint16_t FEED_YSYT                     = 42; // feed用商一体
    static const uint16_t KAIPING                       = 43; // 开屏
    static const uint16_t FEED_GD                       = 44; // 信息流gd
    static const uint16_t PINZHUAN                      = 45; // 品专
    static const uint16_t AQY                           = 46; // 爱奇艺
    static const uint16_t BQT                           = 47; // 百青藤
    static const uint16_t NATURAL_SEARCH_JMY_SEO        = 48; // 基木鱼托管页 SEO 的自然流量，通用不计费类
    static const uint16_t NATURAL_SEARCH_JMY_SEO_CHARGE = 49; // 基木鱼托管页 SEO 的自然流量，计费类
    // ...
    static const uint16_t OTHER_OPT_FROM                = 255; // 其他

};

// StringUtils
class StringUtils {
public:

    template<typename ... Args>
    static std::string printf_to_string(const char* format, Args ... args) {
        // TODO: 字符串长度目前是固定的 2048，不能变长
        // TODO: 对 std::snprintf 返回值未做检查

        // 初始化 char buffer
        const unsigned int BUFFER_SIZE = 2048;
        char buffer[BUFFER_SIZE];
        buffer[0] = '\0';

        // 使用 snprintf 构造字符串
        std::snprintf(buffer, BUFFER_SIZE, format, args ...);

        // 返回
        return std::string(buffer);
    }

    template<typename ... Args>
    static std::string printf_to_string(const std::string& format, Args ... args) {
        return printf_to_string(format.c_str(), args ...);
    }

};

// BinaryPackUnpack
class BinaryPackUnpack {
public:
    static void pack_uint8(std::vector<unsigned char> &byte_buffer, uint8_t value);
    static void pack_uint16(std::vector<unsigned char> &byte_buffer, uint16_t value);
    static void pack_uint32(std::vector<unsigned char> &byte_buffer, uint32_t value);
    static void pack_uint64(std::vector<unsigned char> &byte_buffer, uint64_t value);
    static void pack_std_string(std::vector<unsigned char> &byte_buffer, const std::string & value);
    static void pack_1_byte_var_length_std_string(std::vector<unsigned char> &byte_buffer, const std::string & value);
};

// ClickType
class ClickType {
public:

    static const uint32_t OTHER_CLICK_TYPE  = 0; // 其他
    // ...
    static const uint32_t FC                = 100; // 凤巢
    static const uint32_t FEED_CPC          = 3000; // Feed cpc或者ocpc

    // ClickType -> OptFrom
    static uint16_t to_opt_from(uint32_t click_type);

    // OptFrom -> ClickType
    static uint32_t from_opt_from(uint16_t opt_from);

};

class BaiduBase64 {
public:

    static std::string encode(const unsigned char *input_bytes, unsigned int input_bytes_len);

    static std::string encode(const std::vector<unsigned char> &input_bytes);

    static std::vector<unsigned char> decode(const std::string &input_str);

};

// BDVID
class BdVid {
public:

    static const uint8_t STYLE_A = 1; // bd_vid 形式 A（logid）
    static const uint8_t STYLE_B = 2; // bd_vid 形式 B（searchid_cmatch_rank_clicktype）

    static const uint8_t VERSION_1 = 1;
    static const uint8_t VERSION_2 = 2;

    // 解码 bd_vid 字符串，得到 BdVid 对象
    static BdVid decode(const std::string & bdVidStr);

    // 编码 BdVid 对象，得到 bd_vid 字符串
    std::string encode() const;

    // 获取协议版本
    uint8_t get_version() const {
        return this->_version;
    }

    // 获取 bd_vid 形式（A/B）
    uint8_t get_style() const {
        return this->_style;
    }

    // 获取 logid
    uint64_t get_logid() const {
        return this->_logid;
    }

    // 获取16进制形式的 search_id 字符串
    std::string get_search_id_hex() const;

    // 获取 search_id
    uint64_t get_search_id() const {
        return this->_search_id;
    }

    // 获取频道ID
    uint16_t get_cmatch() const {
        return this->_cmatch;
    }

    // 获取从0开始的广告位序号
    uint8_t get_rank_0_based() const {
        return this->_rank_1_based - 1;
    }

    // 获取从1开始的广告位序号
    uint8_t get_rank_1_based() const {
        return this->_rank_1_based;
    }

    // 获取点击类型
    uint32_t get_click_type() const {
        return ClickType::from_opt_from(this->_opt_from);
    }

    // 获取渠道类型
    uint16_t get_opt_from() const {
        return this->_opt_from;
    }

    // 获取创意ID
    uint64_t get_idea_id() const {
        return this->_idea_id;
    }

private:

    BdVid():
        _logid       (Constants::UNDEFINED_INT_VAL),
        _search_id   (Constants::UNDEFINED_INT_VAL),
        _idea_id     (Constants::UNDEFINED_IDEA_ID_VAL),
        _cmatch      (Constants::UNDEFINED_CMATCH_VAL),
        _opt_from    (Constants::UNDEFINED_OPT_FROM_VAL),
        _version     (Constants::UNDEFINED_INT_VAL),
        _style       (Constants::UNDEFINED_INT_VAL),
        _rank_1_based(Constants::UNDEFINED_RANK_1_BASED_VAL) {
        // 在构造时初始化为未定义值
    }

    friend class BdVidBuilder;

    // 因为内存对齐的原因，调整字段顺序。
    // 逻辑上的字段顺序，也是接口层面字段顺序：
    // 1. version
    // 2. style
    // 3. logid
    // 4. search_id
    // 5. cmatch
    // 6. rank_1_based
    // 7. opt_from
    // 8. idea_id

    uint64_t _logid;         // 3
    uint64_t _search_id;     // 4
    uint64_t _idea_id;       // 8
    uint16_t _cmatch;        // 5
    uint16_t _opt_from;      // 7
    uint8_t _version;        // 1
    uint8_t _style;          // 2
    uint8_t _rank_1_based;   // 6

};

// BdVidBuilder
class BdVidBuilder {
public:

    BdVidBuilder():
        _logid       (Constants::UNDEFINED_INT_VAL),
        _search_id   (Constants::UNDEFINED_INT_VAL),
        _idea_id     (Constants::UNDEFINED_IDEA_ID_VAL),
        _cmatch      (Constants::UNDEFINED_CMATCH_VAL),
        _opt_from    (Constants::UNDEFINED_OPT_FROM_VAL),
        _version     (Constants::UNDEFINED_INT_VAL),
        _style       (Constants::UNDEFINED_INT_VAL),
        _rank_1_based(Constants::UNDEFINED_RANK_1_BASED_VAL) {
        // 在构造时初始化为未定义值
    }

    BdVidBuilder & version      (uint8_t version);
    BdVidBuilder & style        (uint8_t style);
    BdVidBuilder & logid        (uint64_t logid);
    BdVidBuilder & search_id_hex(const std::string & search_id_hex);
    BdVidBuilder & search_id    (uint64_t search_id);
    BdVidBuilder & cmatch       (uint16_t cmatch);
    BdVidBuilder & rank_0_based (uint8_t rank_0_based);
    BdVidBuilder & rank_1_based (uint8_t rank_1_based);
    BdVidBuilder & click_type   (uint32_t click_type);
    BdVidBuilder & opt_from     (uint16_t opt_from);
    BdVidBuilder & idea_id      (uint64_t idea_id);

    BdVid build();

private:

    uint64_t _logid;        // 3
    uint64_t _search_id;    // 4
    uint64_t _idea_id;      // 8
    uint16_t _cmatch;       // 5
    uint16_t _opt_from;     // 7
    uint8_t _version;       // 1
    uint8_t _style;         // 2
    uint8_t _rank_1_based;  // 6

};

// BdBxst
class BdBxst {
public:

    static const uint8_t VERSION_1 = 1;
    static const uint8_t VERSION_2 = 2;

    // 解码 bd_bxst 字符串，得到 BdBxst 对象
    static BdBxst decode(const std::string & bdBxstStr);

    // 编码 BdBxst 对象，得到 bd_bxst 字符串
    std::string encode() const;

    // 获取输出字符串编码
    static uint8_t get_output_charset() {
        return BdBxst::_s_output_charset;
    }

    // 设置输出字符串编码
    static void set_output_charset(uint8_t output_charset) {
        BdBxst::_s_output_charset = output_charset;
    }

    // 获取协议版本
    uint8_t get_version() const {
        return this->_version;
    }

    // 获取16进制形式的 search_id 字符串
    std::string get_search_id_hex() const;

    // 获取 search_id
    uint64_t get_search_id() const {
        return this->_search_id;
    }

    // 获取频道ID
    uint16_t get_cmatch() const {
        return this->_cmatch;
    }

    // 获取从0开始的广告位序号
    uint8_t get_rank_0_based() const {
        return this->_rank_1_based - 1;
    }

    // 获取从1开始的广告位序号
    uint8_t get_rank_1_based() const {
        return this->_rank_1_based;
    }

    // 获取渠道类型
    uint16_t get_opt_from() const {
        return this->_opt_from;
    }

    // 获取推广账号 ID
    uint32_t get_user_id() const {
        return this->_user_id;
    }

    // 获取关键词 ID
    uint64_t get_word_id() const {
        return this->_word_id;
    }

    // 获取（客户报告披露的）关键词
    std::string get_query_or_adqy() const {
        return this->_query_or_adqy;
    }

    // 获取百度账号 ID
    uint64_t get_passport_id() const {
        return this->_passport_id;
    }


    // 获取百度 APP 设备 ID
    std::string get_cuid() const {
        return this->_cuid;
    }

    // 获取百度访客 ID
    std::string get_baiduid() const {
        return this->_baiduid;
    }

    // 获取计划 ID
    uint32_t get_plan_id() const {
        return this->_plan_id;
    }

    // 获取单元 ID
    uint64_t get_unit_id() const {
        return this->_unit_id;
    }

    // 获取创意 ID
    uint64_t get_idea_id() const {
        return this->_idea_id;
    }

    // 获取关键词 ID
    uint64_t get_winfo_id() const {
        return this->_winfo_id;
    }

    // 获取投放省 ID
    uint16_t get_pid() const {
        return this->_pid;
    }

    // 获取投放市 ID
    uint16_t get_cid() const {
        return this->_cid;
    }

    // 获取：（FC）关键词字面；（Feed）query / 词包名 / 兴趣
    std::string get_bidword() const {
        return this->_bidword;
    }

    // 获取广告标题
    std::string get_title() const {
        return this->_title;
    }

    // 获取广告匹配方式
    uint16_t get_match_type() const {
        return this->_match_type;
    }

private:

    BdBxst():
        // TODO: 必填字段 与 选填字段+默认值
        _query_or_adqy(Constants::UNDEFINED_STRING_VAL_REQUIRED),
        _cuid         (Constants::UNDEFINED_STRING_VAL_REQUIRED),
        _baiduid      (Constants::UNDEFINED_STRING_VAL_REQUIRED),
        _bidword      (Constants::UNDEFINED_STRING_VAL_REQUIRED),
        _title        (Constants::UNDEFINED_STRING_VAL_REQUIRED),
        _search_id    (Constants::UNDEFINED_UINT64_VAL),
        _word_id      (Constants::UNDEFINED_UINT64_VAL),
        _passport_id  (Constants::UNDEFINED_UINT64_VAL),
        _unit_id      (Constants::UNDEFINED_UINT64_VAL),
        _idea_id      (Constants::UNDEFINED_UINT64_VAL),
        _winfo_id     (Constants::UNDEFINED_UINT64_VAL),
        _user_id      (Constants::UNDEFINED_INT_VAL),
        _plan_id      (Constants::UNDEFINED_UINT32_VAL),
        _cmatch       (Constants::UNDEFINED_CMATCH_VAL),
        _opt_from     (Constants::UNDEFINED_OPT_FROM_VAL),
        _pid          (Constants::UNDEFINED_UINT16_VAL),
        _cid          (Constants::UNDEFINED_UINT16_VAL),
        _match_type   (Constants::UNDEFINED_UINT16_VAL),
        _version      (Constants::UNDEFINED_INT_VAL),
        _flags        (Constants::UNDEFINED_INT_VAL),
        _rank_1_based (Constants::UNDEFINED_RANK_1_BASED_VAL) {
        // 在构造时初始化为未定义值
    }

    friend class BdBxstBuilder;

    // 输出字符串编码类型，用于控制 get_xxx 获取字符串类型字段时的编码。
    // 默认值为 Charset::UTF8，即 UTF-8 编码。
    static uint8_t _s_output_charset;

    // 因为内存对齐的原因，调整字段顺序。
    // 逻辑上的字段顺序，也是接口层面字段顺序：
    // 1. version
    // 2. flags
    // 3. search_id
    // 4. cmatch
    // 5. rank_1_based
    // 6. opt_from
    // 7. user_id
    // 8. word_id
    // 9. query_or_adqy
    // 10. passport_id
    // 11. cuid
    // 12. baiduid
    // 13. plan_id
    // 14. unit_id
    // 15. idea_id
    // 16. winfo_id
    // 17. pid
    // 18. cid
    // 19. bidword
    // 20. title
    // 21. match_type

    std::string _query_or_adqy; // 9
    std::string _cuid;          // 11
    std::string _baiduid;       // 12
    std::string _bidword;       // 19
    std::string _title;         // 20
    uint64_t    _search_id;     // 3
    uint64_t    _word_id;       // 8
    uint64_t    _passport_id;   // 10
    uint64_t    _unit_id;       // 14
    uint64_t    _idea_id;       // 15
    uint64_t    _winfo_id;      // 16
    uint32_t    _user_id;       // 7
    uint32_t    _plan_id;       // 13
    uint16_t    _cmatch;        // 4
    uint16_t    _opt_from;      // 6
    uint16_t    _pid;           // 17
    uint16_t    _cid;           // 18
    uint16_t    _match_type;    // 21
    uint8_t     _version;       // 1
    uint8_t     _flags;         // 2
    uint8_t     _rank_1_based;  // 5

};

class BdBxstBuilder {
public:

    BdBxstBuilder():
        // TODO: 必填字段 与 选填字段+默认值
        _query_or_adqy(Constants::UNDEFINED_STRING_VAL_REQUIRED),
        _cuid         (Constants::UNDEFINED_STRING_VAL_REQUIRED),
        _baiduid      (Constants::UNDEFINED_STRING_VAL_REQUIRED),
        _bidword      (Constants::UNDEFINED_STRING_VAL_REQUIRED),
        _title        (Constants::UNDEFINED_STRING_VAL_REQUIRED),
        _search_id    (Constants::UNDEFINED_UINT64_VAL),
        _word_id      (Constants::UNDEFINED_UINT64_VAL),
        _passport_id  (Constants::UNDEFINED_UINT64_VAL),
        _unit_id      (Constants::UNDEFINED_UINT64_VAL),
        _idea_id      (Constants::UNDEFINED_UINT64_VAL),
        _winfo_id     (Constants::UNDEFINED_UINT64_VAL),
        _user_id      (Constants::UNDEFINED_INT_VAL),
        _plan_id      (Constants::UNDEFINED_UINT32_VAL),
        _cmatch       (Constants::UNDEFINED_CMATCH_VAL),
        _opt_from     (Constants::UNDEFINED_OPT_FROM_VAL),
        _pid          (Constants::UNDEFINED_UINT16_VAL),
        _cid          (Constants::UNDEFINED_UINT16_VAL),
        _match_type   (Constants::UNDEFINED_UINT16_VAL),
        _version      (Constants::UNDEFINED_INT_VAL),
        _flags        (Constants::UNDEFINED_INT_VAL),
        _rank_1_based (Constants::UNDEFINED_RANK_1_BASED_VAL),
        _input_charset(Constants::UNDEFINED_INT_VAL) {
        // 在构造时初始化为未定义值
    }

    BdBxstBuilder & input_charset(uint8_t input_charset);
    BdBxstBuilder & version      (uint8_t version);
    BdBxstBuilder & search_id_hex(const std::string & search_id_hex);
    BdBxstBuilder & search_id    (uint64_t search_id);
    BdBxstBuilder & cmatch       (uint16_t cmatch);
    BdBxstBuilder & rank_0_based (uint8_t rank_0_based);
    BdBxstBuilder & rank_1_based (uint8_t rank_1_based);
    BdBxstBuilder & opt_from     (uint16_t opt_from);
    BdBxstBuilder & user_id      (uint32_t user_id);
    BdBxstBuilder & word_id      (uint64_t word_id);
    BdBxstBuilder & query_or_adqy(const std::string & query_or_adqy);
    BdBxstBuilder & passport_id  (uint64_t passport_id);
    BdBxstBuilder & cuid         (const std::string & cuid);
    BdBxstBuilder & baiduid      (const std::string & baiduid);
    BdBxstBuilder & plan_id      (uint32_t plan_id);
    BdBxstBuilder & unit_id      (uint64_t unit_id);
    BdBxstBuilder & idea_id      (uint64_t idea_id);
    BdBxstBuilder & winfo_id     (uint64_t winfo_id);
    BdBxstBuilder & pid          (uint16_t pid);
    BdBxstBuilder & cid          (uint16_t cid);
    BdBxstBuilder & bidword      (const std::string & bidword);
    BdBxstBuilder & title        (const std::string & title);
    BdBxstBuilder & match_type   (uint16_t match_type);

    BdBxst build();

private:

    std::string _query_or_adqy; // 9
    std::string _cuid;          // 11
    std::string _baiduid;       // 12
    std::string _bidword;       // 19
    std::string _title;         // 20
    uint64_t    _search_id;     // 3
    uint64_t    _word_id;       // 8
    uint64_t    _passport_id;   // 10
    uint64_t    _unit_id;       // 14
    uint64_t    _idea_id;       // 15
    uint64_t    _winfo_id;      // 16
    uint32_t    _user_id;       // 7
    uint32_t    _plan_id;       // 13
    uint16_t    _cmatch;        // 4
    uint16_t    _opt_from;      // 6
    uint16_t    _pid;           // 17
    uint16_t    _cid;           // 18
    uint16_t    _match_type;    // 21
    uint8_t     _version;       // 1
    uint8_t     _flags;         // 2
    uint8_t     _rank_1_based;  // 5
    uint8_t     _input_charset; // *1

};

} // namespace feedas
} // namespace feed

#endif // APP_ECOM_FEED_FEEDAS_TOOLS_INCLUDE_URL_PARAMETER_H
