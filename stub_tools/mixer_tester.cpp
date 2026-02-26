// name:    imas_tester.cpp
// comment:     imas tester.
// modified:    maojiming@2008.9.8

#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/tcp.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <fstream>
#include <getopt.h>

#include <ul_thr.h>
#include <ul_net.h>
#include <ul_sign.h>
#include <el_common.h>
#include <sf_connpool.h>
#include <im_common.h>
#include <rapidjson_1.0/writer.h>
#include <rapidjson_1.0/stringbuffer.h>
#include <rapidjson_1.0/document.h>

// router support
#include "nshead.h"
#include "as/router_as_if.h"
//#include "asp-interface/asp_if.idl.h"
#include "feedas-proto/asp_if.idl.h"
#include "feedas-proto/asp_cmd_def.h"
#include "imas_lib.h"
#include "imas_def.h"
#include "bsl/pool/bsl_xcompool.h"
#include "mixer_util.h"
#include <baidu/rpc/redis.h>

// some defination
//#include "old/as_bs_if.h"
//#include "bs/bs_def.h"
//#include "im_def.h"
#include "route_def.h"
#include "route_api.h"
#include "im_protocol.h"
#include "debugpf.h"
#include "json_to_pb.h"
#include "im_log_lib.h"
#include "im_log_info.idl.h"
#include "im_res_pblog.pb.h"
#include "interaction_data.pb.h"
#include "general_trans_data.pb.h"
#include "dmp_service.pb.h"
#include "tianlu_interface.pb.h"
#include "common_msg.pb.h"
#include "afd_bes_trans_req.pb.h"
#include "style_optimization_request.pb.h"
#include "flow_header/flow_header.h"

extern "C"
{
#include <asp_bs_lib.h>
}

#include <string>
#include <set>
using namespace std;

#define PROJECT_NAME    "imas_tester"

#define CONF_FILE        "./conf/imas_tester.conf"
#define CONF_NUM        200

#define MAX_NOVA_TITLE_LEN  2048
#define MAX_SRC_NUM        16
#define MAX_COMMERCE_ZHIXIN_SRC_NUM   30
#define MAX_EID_NUMBER        12
#define MAX_RES_NUM        1024
#define MAX_RES_SIZE   128*1024*1024
#define MAX_NEWSTYLE_LEN    8*1024
#define COMPACK_BUFFER_SIZE 128*1024*1024
#define MEMPOOL_SIZE    128*1024*1024        //需要评估debug信息的大小再调整
#define MODULE_NUM                7
#define DEBUG_FILTER_COND_COUNT    100

#define MAX_PRINT_BUF_LEN (2*1024)
#define MAX_U_INT_32       0xffffffff
#define MAX_FIELD_LEN        64       // apres中字段最大长度64
#define MAX_FIELD_NUM       1024       // 支持统计的apres最大字段数
#define BID_SLOT     8
#define TITLEFLUSHLEN_SLOT 36
#define DESCFLUSHLEN_SLOT  37
//日志配置项默认值
#define DEFAULT_LOGPATH     "./log/"
#define DEFAULT_LOGNAME     "imastester."
#define DEFAULT_LOGLEVEL    4
#define DEFAULT_LOGSIZE     18000000
#define REFER_LENGTH        1024
#define UI_URL_LENGTH       1024
#define PLACEID_LEN         32
#define MAX_TRANS_DATA_PB_LEN (32*1024)
typedef asp_bs_req_t im_req_h;
typedef asp_src_t im_req_t;
typedef asp_res_header_t im_res_h;
typedef src_res_t im_res_src_t;
typedef asp_ad_res_t im_res_ad_t;

/** 长度限制 **/
enum {
    IM_IF_QUERY_LEN             = 128,
    IM_IF_EXTRA_INFO_LEN        = 4096,
    MAX_LOCATION_NUM            = 10,
    LOCATION_DEFAULT_VALUE      = 0x7FFFFFFFL
};
/* app */
const char* app_name = PROJECT_NAME;

#ifdef __VERSION_ID__
const char* version_id = __VERSION_ID__;
#else
const char* version_id = "unknown";
#endif
#if defined(__DATE__) && defined(__TIME__)
static const char built_time[] = __DATE__ " " __TIME__;
#else
static const char built_time[] = "unknown";
#endif

#define DFT_CONN_IP                "127.0.0.1"
#define DFT_CONN_PORT            2008
#define DFT_READ_TMOUT            100
#define DFT_WRITE_TMOUT            100
#define DFT_CONNECT_NUM            10
#define DFT_CONN_TMOUT            1200
#define DFT_MIN_CONNECT_NUM        5

#define DFT_THREAD_NUM            1
#define DFT_QUERY_SPEED            0

#define RESULT_SPLITLINE        "+++++"
#define HEADER_SPLITLINE        "-----"
#define RESULT_ENDLINE      "==="
#define EMPTY_STRING            ""

#define SELECT_VALID_UNIT    1000        // 必须大于1000，且必须是1000的倍数

#define DFT_PROGRAM_STARTED_SYMBOL    "START"
#define DFT_DAEMON_WAITING_SYMBOL    "WAITING"
#define CONF_DELIM ','

#define DFT_DEBUG_DUMP_FILE    "debug_json_dump.txt"

#define CLEAR_IDL(idl)    \
    if(NULL != idl)        \
    {                    \
        idl->clear();    \
    }


volatile bool sig_exit = false;

// 分层实验communication_name
const char* g_communication_name[MODULE_NUM] = {
    "feedas2feedcc",
    "imas2feed_bs",
    "feedas2pamixer",
    "pamixer2pafeedbs",
    "pamixer2pds",
    "feedas2feedrest",
    "usercenter"
};

//全局的debug请求级别和version
static int g_debug_info[2] = { -1, -1};
//全局的debug请求的filter的level和value
static unsigned long int g_filter_info[DEBUG_FILTER_COND_COUNT][2];
static int g_filter_num = 0;
//全局的debug请求的模块选择信息
static vector<string> g_debug_module_selections;
//全局的分层路径信息
static char g_lvl_exp_path[MODULE_NUM][PATH_SIZE];
const uint32_t MAX_US_RES_NUM = 64;
const uint32_t MAX_IP_PORT_STRING_LEN = 32;

// function definition
void print_info(void)
{
    printf(" App name: \t%s\n", app_name);
    printf(" Version:\t%s\n", version_id);
    printf(" Built date:\t%s\n", built_time);
}

inline char * ip_to_str(unsigned int ipaddr, char * str, int str_len )
{
    if ( NULL == str || str_len < 0 )
        return NULL;
    str[0] = 0;
    snprintf(str, str_len, "%u.%u.%u.%u",
    (ipaddr >> 24) & 0x000000FFU,
    (ipaddr >> 16) & 0x000000FFU,
    (ipaddr >> 8) & 0x000000FFU,
    (ipaddr) & 0x000000FFU);
    return str;
}

void print_help(void)
{
    printf("%s", " Usage:\n");
    printf(" imas_tester -c[conf_file]     config file name, default: [%s]\n", CONF_FILE);
    printf("         -i[ip]        connection_ip, default: [%s]\n", DFT_CONN_IP);
    printf("         -p[port]      connection_port, default: [%d]\n", DFT_CONN_PORT);
    printf("%s", "         -s[summery_file]  output summery to summery_file. \n");
    printf("%s", "         -t        rebuild connections. \n");
    printf("%s", "         -l[bs,ras,asq,bsq,ranker]   set lvl_exp_path with this order. \n");
    printf("%s",
            "         -e[expid1-paramsetid1-param1:value1@module1^param2:value2@module2,expid2-paramsetid2-param:value@module]	set ovlexp info. \n");
    printf("%s", "         -g[version,level]   debug request, and set version&level. \n");
    printf("%s",
            "         -f[ad_level1:value1,ad_level2:value2,...]   set debug request filter parameter. \n");
    printf("%s", "         -m[module1,module2,..] debug module selection. \n");
    printf("%s",
            "         -o[debug_dump_file]  dump debug info to debug_dump_file with json format. \n");
    printf("%s", "         -d        deamon mode. \n");
    printf("%s", "         -x        detect req. \n");
    printf("%s", "         -y        open level 16 log req\n");
    printf("%s", "         -v        print the version info\n");
    printf("%s", "         -h        print this message\n");
    printf("%s", " Input format: (TAB-seperator)\n");
    printf("%s",
            "    qry(coded) ext_qry(coded) ip pn tn prenum is_inner qid bdid sn pid cid eid_list mid flow_tag qry_src {srcid rn fn ofst nr title_len desc1_len desc2_len}\n\n");
}

typedef long LONG;
inline bool rt_strtol(char* str, LONG* val)
{
    char* endptr = NULL;
    if (NULL == str || NULL == val)
    { return false; }
    *val = strtol(str, &endptr, 10);
    return str != endptr;
}

inline bool rt_strtoul(char* str, unsigned long int* val)
{
    char* endptr = NULL;
    if (NULL == str || NULL == val)
    { return false; }
    *val = strtoul(str, &endptr, 10);
    return str != endptr;
}
/*
inline bool is_empty_str(char * str)
{
    return (NULL == str) || ('\0' == str[0]);
}
inline char * rt_strncpy(char * dest, const char * src, size_t n)
{
    *dest = 0;
    snprintf(dest, n, "%s", src);
    return dest;
}
inline char* rt_trim_str(char *str)
{
    char *p = str;
    char *p1;
    if ( is_empty_str(str))
        return str;
    p1 = p + strlen(str) - 1;
    while(*p && isspace(*p)) p++;
    while(p1 >= p && isspace(*p1)) *p1-- = '\0';
    if ( p == str )
        return str;
    p1=str;
    while(*p != '\0') *p1++ = *p++;
    *p1 = '\0';
    return str;
}*/
/**
 * @brief
 * 解析"int,int,...,int"格式的字符串。
 * @param [in/out] p_list   : int*
 * @param [in/out] list_size   : const int
 * @param [in/out] p_content   : char*
 * @param [in/out] delim   : const char 分隔符
 * @return  int
 * @retval  : 返回解析出来的数量。
 * @see
 * @author sunyongyi
 * @date 2009/05/22 11:49:41
 **/
inline int rt_parse_int_list(int* p_list, const int list_size, char* p_content, const char delim)
{
    if (0 >= list_size || NULL == p_content ||  NULL == p_list) {
        return -1;
    }
    if ('\0' == p_content[0]) {
        return 0;
    }

    int token_cnt = 0;
    char* tmp_ptr = p_content;
    char* start_ptr = NULL;
    LONG val;
    while ((start_ptr = get_token(tmp_ptr, delim)) != NULL && token_cnt < list_size) {
        if (!rt_strtol(start_ptr, &val))
        { return -1; }
        p_list[token_cnt] = (int) val;
        token_cnt ++;
    }
    return token_cnt;
}

inline int rt_parse_uint64_list(uint64_t* p_list, const int list_size, char* p_content,
        const char delim)
{
    if (0 >= list_size || NULL == p_content ||  NULL == p_list) {
        return -1;
    }
    if ('\0' == p_content[0]) {
        return 0;
    }

    int token_cnt = 0;
    char* tmp_ptr = p_content;
    char* start_ptr = NULL;
    unsigned long int val;
    while ((start_ptr = get_token(tmp_ptr, delim)) != NULL && token_cnt < list_size) {
        if (!rt_strtoul(start_ptr, &val))
        { return -1; }
        p_list[token_cnt] = (uint64_t) val;
        token_cnt ++;
    }
    return token_cnt;
}


/**
 * @brief
 * 解析"val,val,...,val"格式的字符串。
 * @param [in/out] p_list   : char* 结果地址
 * @param [in/out] list_size   : const int 数组长度
 * @param [in/out] item_size   : const int 每一项的长度
 * @param [in/out] p_content   : char* 待parse的buffer
 * @param [in/out] delim   : const char 分割符
 * @return  int
 * @retval   : 返回解析出来的数量。
 * @see
 * @author sunyongyi
 * @date 2009/05/22 11:49:42
**/ /*
inline int rt_parse_str_list(char* p_list, const int list_size, const int item_size, char *p_content, const char delim)
{
    if(0 >= list_size || NULL == p_content || NULL == p_list)
    {
        return -1;
    }

    if('\0' == p_content[0])
    {
        return 0;
    }

    int token_cnt = 0;
    char* tmp_str = p_content;
    char *start_ptr = NULL;
    while((start_ptr = get_token(tmp_str, delim)) != NULL && token_cnt < list_size)
    {
        rt_strncpy(&p_list[token_cnt*item_size], start_ptr, item_size);
        rt_trim_str(&p_list[token_cnt*item_size]);
        if( p_list[token_cnt*item_size] == '\0')
            continue;
        token_cnt ++;
    }
    return token_cnt;
}
*/

class file_reader {
public:
    file_reader() {
        _fp = NULL;
        ul_pthread_mutex_init(&_mutex, NULL);
    }
    ~file_reader() {
        ul_pthread_mutex_destroy(&_mutex);
    }

    int init(FILE* fp, int speed) {
        _lasttm.tv_sec = _lasttm.tv_usec = 0;
        _waitingtm = 0;

        if (fp == NULL) {
            _fp = NULL;
            return -1;
        } else if (speed == 0) {
            _fp = fp;
            _interval = 0;
            return 0;
        } else if (speed < 1) {
            _fp = fp;
            _interval = 1000 * 1000;
            return 0;
        } else {
            _fp = fp;
            _interval = 1000 * 1000 / speed;
            return 0;
        }
    }

    // -1: 表示结束了或者出错了
    // 0:  表示成功获取到line
    inline char* get_line(char* line, int size) {
        if (_fp == NULL || line == NULL) {
            return NULL;
        }

        ul_pthread_mutex_lock(&_mutex);

        if (_interval != 0) {
            if (_lasttm.tv_sec == 0 && _lasttm.tv_usec == 0) {
                gettimeofday(&_lasttm, NULL);
            } else {
                timeval curtm;
                gettimeofday(&curtm, NULL);
                long elapse = ((curtm.tv_sec - _lasttm.tv_sec) * 1000 * 1000 + (curtm.tv_usec - _lasttm.tv_usec));
                _waitingtm += _interval - elapse;
                _lasttm = curtm;
                WRITE_LOG(UL_LOG_DEBUG, "time_elapse: %ld, waiting_time:%ld", elapse, _waitingtm);

                if (_waitingtm >= SELECT_VALID_UNIT) {      // select的最小响应单位
                    long tm_unit = _waitingtm / SELECT_VALID_UNIT * SELECT_VALID_UNIT;
                    timeval tmp_tm = {tm_unit / 1000000, tm_unit % 1000000};
                    select(1, NULL, NULL, NULL, &tmp_tm);
                } else if (_waitingtm <= SELECT_VALID_UNIT * (-2)) {
                    _waitingtm = -SELECT_VALID_UNIT;
                }
            }
        }

        char* ret = fgets(line, size, _fp);
        im_chomp(line);
        ul_pthread_mutex_unlock(&_mutex);

        return ret;
    }

protected:
private:
    long _waitingtm;
    long _interval;
    timeval _lasttm;
    FILE* _fp;
    pthread_mutex_t _mutex;
};


struct apres_field_t {
    char* field_name;
    int32 field_slot;
    u_int64_t field_sum_value_rk1;
    u_int64_t field_sum_value_rk2;
    u_int64_t field_sum_value_rk3;
    u_int64_t field_sum_value_rk123;
    u_int64_t field_sum_value_all;
};

struct conn_summery_t {
    u_int32 request_sent;
    u_int32 response_recv;

    void output(FILE* fp) {
        if (fp == NULL)
        { return; }

        fprintf(fp, "%s", "=====connection summery======\n");
        fprintf(fp, "request sent : %u\n", request_sent);
        fprintf(fp, "response received : %u\n\n", response_recv);
    }
}
g_conn_summery;

struct result_summery_t {
    apres_field_t* apres_field_p;
    int32 field_num;
    u_int32 srcid;
    u_int32 query_cnt;
    u_int32 resquery_cnt;
    u_int32 adv_cnt;

    u_int32 psum_rank1;
    u_int32 bsum_rank1;
    u_int32 cnt_rank1;

    u_int32 psum_rank2;
    u_int32 bsum_rank2;
    u_int32 cnt_rank2;

    u_int32 psum_rank3;
    u_int32 bsum_rank3;
    u_int32 cnt_rank3;

    u_int32 psum_rank123;
    u_int32 bsum_rank123;
    u_int32 cnt_rank123;

    u_int32 psum;
    u_int32 bsum;

    u_int32 little_cnt;
    u_int32 medium_cnt;
    u_int32 large_cnt;

    u_int32 flush_qry_cnt;
    u_int32 flush_adv_cnt;
    u_int32 flush_qry_flag;

    result_summery_t() {
        bzero(this, sizeof(result_summery_t));
    }

    void output(FILE* fp) {
        if (!fp)
        { return; }

        fprintf(fp, "======srcid[%d]======\n", srcid);
        fprintf(fp, "总查询\t%u\n", query_cnt);
        fprintf(fp, "有结果的查询\t%u\n", resquery_cnt);
        fprintf(fp, "广告总数\t%u\n", adv_cnt);

        fprintf(fp, "第一位平均价格\t%f|%u\n", ((float)psum_rank1 / cnt_rank1), cnt_rank1);
        fprintf(fp, "第一位计费比\t%f\n", (float)psum_rank1 / bsum_rank1);

        fprintf(fp, "第二位平均价格\t%f|%u\n", ((float)psum_rank2 / cnt_rank2), cnt_rank2);
        fprintf(fp, "第二位计费比\t%f\n", (float)psum_rank2 / bsum_rank2);

        fprintf(fp, "第三位平均价格\t%f|%u\n", ((float)psum_rank3 / cnt_rank3), cnt_rank3);
        fprintf(fp, "第三位计费比\t%f\n", (float)psum_rank3 / bsum_rank3);

        fprintf(fp, "前三位平均价格\t%f|%u\n", ((float)psum_rank123 / cnt_rank123), cnt_rank123);
        fprintf(fp, "前三位计费比\t%f\n", (float)psum_rank123 / bsum_rank123);

        fprintf(fp, "总平均计费价格\t%f\n", (float)psum / adv_cnt);
        fprintf(fp, "总平均计费比\t%f\n", (float)psum / bsum);
        fprintf(fp, "%s\n", "***** 以下统计信息来自apres字段，可通过配置项设置 *****");

        for (int i = 0; i < field_num; i++) {
            fprintf(fp, "第一位平均%s\t%f|%u\n", apres_field_p[i].field_name, \
                    ((float)apres_field_p[i].field_sum_value_rk1 / cnt_rank1), cnt_rank1);
            fprintf(fp, "第二位平均%s\t%f|%u\n", apres_field_p[i].field_name, \
                    ((float)apres_field_p[i].field_sum_value_rk2 / cnt_rank2), cnt_rank2);
            fprintf(fp, "第三位平均%s\t%f|%u\n", apres_field_p[i].field_name, \
                    ((float)apres_field_p[i].field_sum_value_rk3 / cnt_rank3), cnt_rank3);

            fprintf(fp, "前三位平均%s\t%f|%u\n", apres_field_p[i].field_name, \
                    ((float)apres_field_p[i].field_sum_value_rk123 / cnt_rank123), cnt_rank123);

            fprintf(fp, "总平均%s\t%f\n", apres_field_p[i].field_name, \
                    ((float)apres_field_p[i].field_sum_value_all / adv_cnt));
        }
        fprintf(fp, "%s\n", "***************** apres字段统计结束 *******************");

        fprintf(fp, "PVR\t%f\n", (float)resquery_cnt / query_cnt * 100);
        fprintf(fp, "ASN\t%f\n", (float)adv_cnt / resquery_cnt);
        fprintf(fp, "广告数量分布\t[1~3]=%u,[4~6]=%u,[7~8]=%u\n\n", little_cnt, medium_cnt, large_cnt);
        fprintf(fp, "飘红query比例\t%f\n", (float)flush_qry_cnt / query_cnt);
        fprintf(fp, "飘红广告比例\t%f\n", (float)flush_adv_cnt / adv_cnt);
    }
} g_res_summery[MAX_SRC_NUM];

struct commerce_zhixin_src_info_t {
    uint32_t id;
    uint32_t pos;
};

struct gconf_t {
    // conf
    Ul_confdata* pconf;
    char conf_name[PATH_SIZE];

    // log
    ul_logstat_t log_stat;        // global log configures
    char log_path[PATH_SIZE];
    char log_name[PATH_SIZE];
    int log_size;

    // conn conf
    char conn_ip[PATH_SIZE];
    int conn_port;
    int read_timeout;
    int write_timeout;
    int conn_timeout;

    //debug info
    int is_debug_req;                //0 normal req, 1 debug req
    bool is_idl_req;
    char debug_req_info[LINE_SIZE];        //debug version & level
    char debug_filter_str[LINE_SIZE];    //debug req filter parameter
    char debug_modules_str[LINE_SIZE];

    // debug output file
    char debug_dump_file[PATH_SIZE];

    int is_detect_req;       //1 detect_req, 0, real_req

    //lvl info
    char lvl_exp_path_str[PATH_SIZE];
    int is_lvl_path;

    // summery file
    char summery_file[PATH_SIZE];
    FILE* fp_summery;

    // thread_num
    int thread_num;

    // connection mode
    bool is_test_mode;
    int max_test_times;
    char test_query[PATH_SIZE];

    // daemon mode
    bool is_daemon_mode;

    // file_reader
    file_reader reader;
    int query_speed;

    // imas_request_conf
    char local_ip[PATH_SIZE];
    char user_ip_v6[PATH_SIZE];
    int page_no;
    int src_num;
    char baidu_id[BAIDU_ID_LEN];
    char sid_list[IM_IF_EXTRA_INFO_LEN];
    int pre_ad_num;
    int is_inner;
    char flow_tag[16];
    int pid;
    int cid;
    uint32_t budget_bucket_id;
    uint32_t mri_trace_tag;
    int title_len[MAX_SRC_NUM];
    int desc1_len[MAX_SRC_NUM];
    int desc2_len[MAX_SRC_NUM];
    int src_id[MAX_SRC_NUM];
    int req_num[MAX_SRC_NUM];
    char place_id[MAX_SRC_NUM][PLACEID_LEN];
    int ad_offset[MAX_SRC_NUM];
    char charge_name[MAX_SRC_NUM][CHARGE_NAME_LEN];
    int need_region[MAX_SRC_NUM];
    int lastshow_num[MAX_SRC_NUM];
    int need_flush[MAX_SRC_NUM];
    char ui_template_name[32];
    char nova_title[MAX_NOVA_TITLE_LEN];
    commerce_zhixin_src_info_t commerce_zhixin_src_info[MAX_COMMERCE_ZHIXIN_SRC_NUM];
    uint32_t commerce_zhixin_src_info_size;
    uint32_t asyn_ads_pre_ppim_ads;
    uint32_t asyn_ads_pre_im_ads;
    char asyn_ads_ftitle[PATH_SIZE];
    unsigned long long asyn_ads_ftime;

    int query_source;

    int retry_num;

    int passport;

    unsigned long long request_time;

    static const uint32_t MAX_PLATFORM_LEN = 10;
    char platform[MAX_PLATFORM_LEN];
    char req_print[ASP_WISE_PRINT_LEN];
    char refer[REFER_LENGTH];
    char ui_url[UI_URL_LENGTH];
    char src_print[MAX_SRC_NUM][ASP_WISE_PRINT_LEN];

    char general_trans_data[MAX_TRANS_DATA_PB_LEN];
    char additional_limit[MAX_TRANS_DATA_PB_LEN];
    char cold_boot_info[MAX_TRANS_DATA_PB_LEN];
    char adx_req_trans[MAX_TRANS_DATA_PB_LEN];
    char common_filter_trans_data[MAX_TRANS_DATA_PB_LEN];
    char rec_streamdata[MAX_TRANS_DATA_PB_LEN];
    char columbus_info[MAX_TRANS_DATA_PB_LEN];
    char user_attentions[MAX_TRANS_DATA_PB_LEN];
    char shown_info[MAX_TRANS_DATA_PB_LEN];
    char style_candidates[MAX_TRANS_DATA_PB_LEN];
    char cache_package[MAX_TRANS_DATA_PB_LEN] = {0};
    char as_ori_plat[MAX_TRANS_DATA_PB_LEN] = {0};

    unsigned int us_result_size;
    char default_target_url[MAX_US_RES_NUM][UI_URL_LENGTH];

    unsigned int us_result_title_size;
    char default_target_title[MAX_US_RES_NUM][UI_URL_LENGTH];

    unsigned int us_result_desc_size;
    char default_target_desc[MAX_US_RES_NUM][UI_URL_LENGTH];

    unsigned int us_result_url_sign_size;
    char default_url_sign[MAX_US_RES_NUM][UI_URL_LENGTH];

    unsigned int us_result_stdstg_size;
    char default_stdstg[MAX_US_RES_NUM][UI_URL_LENGTH];

    // router_req
    int router_req;
    char router_tag[LINE_SIZE];
    float epvq;
    float wepvq;
    int32_t epvq_level;
    int elastic_id;
    int elastic_ignore_downstream;
    int elastic_timeout;

    bool is_router_mirror_flow;
    uint32_t router_mirror_ori_s1;
    uint32_t router_mirror_ori_s2;
    uint32_t flow_attr;

    char program_started_symbol[PATH_SIZE];
    char daemon_waiting_symbol[PATH_SIZE];

    unsigned int trade_id;

    int default_idl_req;

    int field_num;
    char field_name[MAX_FIELD_NUM][MAX_FIELD_LEN];
    int field_slot[MAX_FIELD_NUM];
    // run_mode
    pthread_mutex_t _mutex;

    //default_version_level
    int default_version_level;
    int default_version;
    int default_level;

    //ovlexp info
    char ovlexp_str_info[PATH_SIZE];
    bool is_ovlexp_req;

    //open level 16 log
    bool open_debug_log;
    // instant search
    uint32_t is_mode;
    uint32_t is_bd;
    uint32_t is_pstg;

    uint32_t ignore_ums;
    uint32_t ignore_uas;
    uint32_t ignore_upin;
    uint32_t ignore_kaiwu;
    
    uint32_t bes_level;
    uint32_t lite_bes_level;
    uint32_t adx_edu;
    uint32_t adx_ei_query_num;
    unsigned long long adx_ei_query[1024];

    char sp_page_id[64];
    char sp_app_id[64];
    char sp_title[256];
    char sp_tags[128];
    char sp_url[1024];
    char sp_category[64];
    char sp_sub_category[64];
    char sp_category_id[64];
    char sp_sub_category_id[64];
    char sp_web_url[128];
    char sp_wd_title[64];
    char sp_description[128];
    char sp_keywords[64];

    int raw_data_list_num;
    uint32_t data_type[256];
    uint32_t timestamp[256];
    char raw_data[256][256];
    char data_items[256][256];
    uint32_t is_splitted[256];

    int32_t flow_header_size;

    bsl::xcompool* p_compool;
    control_header::ovlexp_t* ovlexp_info;

    char debug_server_ip_port[MAX_IP_PORT_STRING_LEN];
    char search_id[64];

    mesh_ecom::VersionedFlowHeader* versioned_flow_header;

    char bes_device_id_list[MAX_TRANS_DATA_PB_LEN] = {0};

    uint32_t trochi_index;

    gconf_t() {
        bzero(this, sizeof(gconf_t));
        ul_pthread_mutex_init(&_mutex, NULL);
        is_idl_req = true;
        is_ovlexp_req = false;
        open_debug_log = false;
    }

    int init() {
        if (p_compool != NULL) {
            p_compool->destroy();
            delete p_compool;
            p_compool = NULL;
        }

        p_compool = new(std::nothrow) bsl::xcompool;
        if (p_compool == NULL) {
            WRITE_LOG(UL_LOG_FATAL, "xcompool in gconf new failed!");
            return -1;
        }

        if (p_compool->create(1 << 23) != 0) {
            WRITE_LOG(UL_LOG_FATAL, "xcompool create failed!");
            return -1;
        }

        try {
            ovlexp_info = control_header::ovlexp_t::create(p_compool);
            if (ovlexp_info == NULL) {
                WRITE_LOG(UL_LOG_FATAL, "ovlexp create failed!");
                return -1;
            }
            ovlexp_info->clear();
        } catch (const bsl::Exception& cre) {
            WRITE_LOG(UL_LOG_FATAL, "create ovlexp failed, except:%s", cre.what());
            return -1;
        } catch (...) {
            WRITE_LOG(UL_LOG_FATAL, "create ovlexp failed, sth except");
            return -1;
        }
        versioned_flow_header = new mesh_ecom::VersionedFlowHeader;

        return 0;
    }

    ~gconf_t() {
        ul_pthread_mutex_destroy(&_mutex);
        if (p_compool != NULL) {
            p_compool->destroy();
            delete p_compool;
            p_compool = NULL;
        }
    }
}
g_conf;

int parse_debug_server_ip_port(char *server_ip, uint32_t& server_port)
{
    char sep[] = ":";
    char str_tmp[MAX_IP_PORT_STRING_LEN] = "";
    snprintf(str_tmp, sizeof(str_tmp), "%s", g_conf.debug_server_ip_port);
    WRITE_LOG(UL_LOG_DEBUG, "debug server ip port: %s", str_tmp);
    char* p = strstr(str_tmp, sep);
    if (p != NULL) {
        *p = '\0';
        snprintf(server_ip, MAX_IP_PORT_STRING_LEN, "%s", str_tmp);
        if ((p + 1) != NULL) {
            server_port = strtoul(p + 1, NULL, 10);
        }
        WRITE_LOG(UL_LOG_DEBUG, "debug server ip: %s", server_ip);
        WRITE_LOG(UL_LOG_DEBUG, "debug server port: %u", server_port);
    } else {
        WRITE_LOG(UL_LOG_WARNING, "debug server ip port not valid: %s",
                g_conf.debug_server_ip_port);
        return -1;
    }

    return 0;
}

struct res_header_t {
    int src_num;                //数据源数量
    char addinfo[IMAS_LINE_SIZE];                //附加信息
    u_int32 time_stamp;            //用作反作弊的时间戳
};

struct src_item_t {
    u_int32 src_id;
    char spres[LINE_SIZE];
    int res_num;

    // TODO:
    u_int32 flush_strategy;
};

struct res_item_t {
    u_int64_t ad_id;                //广告ID
    u_int32 user_id;            //广告商ID
    u_int32 price;                //本条广告的竞拍价格
    u_int32 need_set_filesize;
    char term[LINE_SIZE];
    char title[LINE_SIZE];
    char desc1[LINE_SIZE];
    char desc2[LINE_SIZE];
    char encoded_link[LINE_SIZE];
    char show_url[LINE_SIZE];
    char addinfo[IMAS_LINE_SIZE*2];
    char apres2[LINE_SIZE];
    char k_info[LINE_SIZE];
    char newstyle[MAX_NEWSTYLE_LEN];

    // For stat
    u_int32 bid;            //apres 8
    u_int32 title_flushlen; //apres 36
    u_int32 desc_flushlen; //apres 37
    // TODO:
    u_int32 ad_type;
    u_int32 im_flushed;
    u_int32 rank;
    u_int32 sub_product_type;
};

struct thr_arg {
    // request info
    im_req_h req_header;
    im_req_t req_src_item[MAX_SRC_NUM];
    char place_id[MAX_SRC_NUM][PLACEID_LEN];

    char print[MAX_PRINT_BUF_LEN];
    uint32_t print_len;

    char query[IM_IF_QUERY_LEN];        //请求QUERY词
    char extend_query[IM_IF_QUERY_LEN];    //扩展query

    // response info
    im_res_h res_header_buff;
    char res_buffer[MAX_RES_SIZE];

    res_header_t res_header;
    src_item_t src_items[MAX_SRC_NUM];
    res_item_t res_items[MAX_SRC_NUM][MAX_RES_NUM];

    bool is_req_send;
    bool is_ret_recv;

    // router_tag
    bool is_ok;

    // lvl_path
    control_header::lvlexp_t* lvlexp_info;
    compack::Buffer* pack_idl_buff;
    char pack_idl_cbuf[COMPACK_BUFFER_SIZE];        //idl打包buffer使用的空间, 普通请求将lvl打为pack, debug请求用于打包debug_req_t

    // asp_if_idl
    feedas_feed::asp_req_t* idl_asp_req;
    feedas_feed::asp_res_t* idl_asp_res;

    //debug req
    debugpf_if::debug_req_t* debug_req;

	//log info
	im_log_info::im_log_info_t* log_info;
	char pack_imlog_buf[COMPACK_BUFFER_SIZE];
	uint32_t imlog_buf_size;

    //itp
    itp::req_writer_t<feedas_feed::asp_req_t>* asp_req_writer;
    itp::res_reader_t<feedas_feed::asp_res_t>* asp_res_reader;

    //xcompool
    bsl::xcompool* p_mempool;

    uint32_t default_target_url_size;
    char default_target_url[MAX_US_RES_NUM][UI_URL_LENGTH];

    thr_arg() {
        bzero(&req_header, sizeof(im_req_h));
        bzero(&res_header_buff, sizeof(im_res_h));
        bzero(&pack_idl_cbuf, sizeof(pack_idl_cbuf));
        res_header.src_num = 0;
        bzero(res_buffer, sizeof(res_buffer));
		bzero(pack_imlog_buf, sizeof(pack_imlog_buf));
		imlog_buf_size = 0;
    }

    ~thr_arg() {
        if (lvlexp_info != NULL) {
            lvlexp_info->clear();
        }
        if (p_mempool != NULL) {
            p_mempool->destroy();
            delete p_mempool;
        }
        if (pack_idl_buff != NULL) {
            delete pack_idl_buff;
        }
    }


    //初始化需要使用的compack & idl
    int init_idl_class() {
        try {
            p_mempool = new(std::nothrow) bsl::xcompool();
            if (NULL == p_mempool) {
                WRITE_LOG(UL_LOG_FATAL, "init bsl::xcompool for idl class failed!");
                return -1;
            }
            if (p_mempool->create(MEMPOOL_SIZE) != 0) {
                WRITE_LOG(UL_LOG_FATAL, "create bsl::xcompool for idl class failed!");
                return -1;
            }

            p_mempool->clear();

            pack_idl_buff = new(std::nothrow) compack::Buffer((void*)pack_idl_cbuf, sizeof(pack_idl_cbuf));
            if (NULL == pack_idl_buff) {
                WRITE_LOG(UL_LOG_FATAL, "fail to new compack::Buffer");
                return -1;
            }

            lvlexp_info = control_header::lvlexp_t::create(p_mempool);
            idl_asp_req = feedas_feed::asp_req_t::create(p_mempool);
            idl_asp_res = feedas_feed::asp_res_t::create(p_mempool);
            debug_req = debugpf_if::debug_req_t::create(p_mempool);
            log_info = im_log_info::im_log_info_t::create(p_mempool);
            if (NULL == lvlexp_info || NULL == idl_asp_req
                    || NULL == idl_asp_res || NULL == debug_req
                    || NULL == log_info) {
                WRITE_LOG(UL_LOG_FATAL,
                        "fail to malloc memory for lvlexp_info[%p] "
                        "OR idl_asp_req[%p] OR idl_asp_res[%p] "
                        "OR debug_req[%p] OR log_info[%p]",
                        lvlexp_info, idl_asp_req, idl_asp_res, debug_req,
                        log_info);
                return -1;
            }

            asp_req_writer = itp::req_writer_t<feedas_feed::asp_req_t>::create(p_mempool);
            asp_res_reader = itp::res_reader_t<feedas_feed::asp_res_t>::create(p_mempool);
            if (NULL == asp_req_writer || NULL == asp_res_reader) {
                WRITE_LOG(UL_LOG_FATAL, "fail to new asp_req_writer[%p] OR asp_res_reader[%p]",
                        asp_req_writer, asp_res_reader);
                return -1;
            }

        } catch (const bsl::Exception& cre) {
            WRITE_LOG(UL_LOG_WARNING, "set id except:%s", cre.what());
            return -1;
        } catch (...) {
            WRITE_LOG(UL_LOG_WARNING, "set id ERROR");
            return -1;
        }
        return 0;
    }

    void clear() {
        bzero(&req_header, sizeof(im_req_h));
        bzero(&res_header_buff, sizeof(im_res_h));
		bzero(pack_imlog_buf, sizeof(pack_imlog_buf));
		imlog_buf_size = 0;
        pack_idl_cbuf[0] = 0;
        res_header.src_num = 0;
        try {
            /*
             *    clear后重新在p_mempool上new idl结构体，会导致在连续debug压力下的某些特定长query在as端unpack_user_data时报bad data
             *    但单独发送这些长query不会有问题
             *
             *    临时方案：delete后重新new不会产生该问题，但源码上 clear和重新 new是一样的，具体差别还在追查中
             *              tester不会发送在一次启动中发送连续debug压力，对debug平台暂无影响
             *
            if(NULL != p_mempool)
            {
                p_mempool->clear();
            }
            */

            //下面delete掉p_mempool，重新new xcompool
            //

            if (NULL != p_mempool) {
                p_mempool->destroy();
                delete p_mempool;
                p_mempool = NULL;
            }

            p_mempool = new(std::nothrow) bsl::xcompool();
            if (NULL == p_mempool) {
                WRITE_LOG(UL_LOG_FATAL, "init bsl::xcompool for idl class failed!");
                return;
            }
            if (p_mempool->create(MEMPOOL_SIZE) != 0) {
                WRITE_LOG(UL_LOG_FATAL, "create bsl::xcompool for idl class failed!");
                return;
            }

            p_mempool->clear();


            lvlexp_info = control_header::lvlexp_t::create(p_mempool);
            idl_asp_req = feedas_feed::asp_req_t::create(p_mempool);
            idl_asp_res = feedas_feed::asp_res_t::create(p_mempool);
            debug_req = debugpf_if::debug_req_t::create(p_mempool);
            log_info = im_log_info::im_log_info_t::create(p_mempool);
            if (NULL == lvlexp_info || NULL == idl_asp_req
                    || NULL == idl_asp_res || NULL == debug_req
                    || NULL == log_info) {
                WRITE_LOG(UL_LOG_FATAL,
                        "fail to malloc memory for lvlexp_info[%p] "
                        "OR idl_asp_req[%p] OR idl_asp_res[%p] "
                        "OR debug_req[%p] OR log_info[%p]",
                        lvlexp_info, idl_asp_req, idl_asp_res, debug_req,
                        log_info);
                return;
            }

            asp_req_writer = itp::req_writer_t<feedas_feed::asp_req_t>::create(p_mempool);
            asp_res_reader = itp::res_reader_t<feedas_feed::asp_res_t>::create(p_mempool);
            if (NULL == asp_req_writer || NULL == asp_res_reader) {
                WRITE_LOG(UL_LOG_FATAL, "fail to new asp_req_writer[%p] OR asp_res_reader[%p]",
                        asp_req_writer, asp_res_reader);
                return;
            }

        } catch (const bsl::Exception& cre) {
            WRITE_LOG(UL_LOG_WARNING, "set id except:%s", cre.what());
            return;
        } catch (...) {
            WRITE_LOG(UL_LOG_WARNING, "set id ERROR");
            return;
        }
        is_ret_recv = true;
        is_req_send = true;
    }
};

int load_request_conf(Ul_confdata* pconf)
{
    // request info
    if (ul_getconfnstr(g_conf.pconf, "search_id", g_conf.search_id, PATH_SIZE) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find search_id conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "search_id = %s", g_conf.search_id);
    if (ul_getconfnstr(g_conf.pconf, "local_ip", g_conf.local_ip, PATH_SIZE) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find local_ip conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "local_ip = %s", g_conf.local_ip);
    if (ul_getconfnstr(g_conf.pconf, "user_ip_v6", g_conf.user_ip_v6, PATH_SIZE) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find user_ip_v6 conf_item.");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "user_ip_v6 = %s", g_conf.user_ip_v6);

    if (ul_getconfint(g_conf.pconf, "page_no", &g_conf.page_no) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find page_no conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "page_no = %d", g_conf.page_no);

    if (ul_getconfstr(g_conf.pconf, "template_name", g_conf.ui_template_name) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find template_name conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "template_name = %s", g_conf.ui_template_name);

    if (ul_getconfint(g_conf.pconf, "is_inner", &g_conf.is_inner) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find is_inner conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "is_inner = %d", g_conf.is_inner);

    if (ul_getconfuint(g_conf.pconf, "asyn_ads_pre_ppim_ads", &g_conf.asyn_ads_pre_ppim_ads) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find asyn_ads_pre_ppim_ads conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "asyn_ads_pre_ppim_ads = %u", g_conf.asyn_ads_pre_ppim_ads);

    if (ul_getconfuint(g_conf.pconf, "asyn_ads_pre_im_ads", &g_conf.asyn_ads_pre_im_ads) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find asyn_ads_pre_im_ads conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "asyn_ads_pre_im_ads = %u", g_conf.asyn_ads_pre_im_ads);

    if (ul_getconfstr(g_conf.pconf, "asyn_ads_ftitle", g_conf.asyn_ads_ftitle) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find asyn_ads_ftitle conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "asyn_ads_ftitle = %s", g_conf.asyn_ads_ftitle);

    if (ul_getconfuint64(g_conf.pconf, "asyn_ads_ftime", &g_conf.asyn_ads_ftime) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find asyn_ads_ftime conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "asyn_ads_ftime = %llu", g_conf.asyn_ads_ftime);

    if (ul_getconfuint(g_conf.pconf, "commerce_zhixin_src_info_size", &g_conf.commerce_zhixin_src_info_size) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find commerce_zhixin_src_info_size conf_item. ");
        g_conf.commerce_zhixin_src_info_size = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "commerce_zhixin_src_info_size = %u", g_conf.commerce_zhixin_src_info_size);

    for (uint32_t i = 0; i < g_conf.commerce_zhixin_src_info_size && i < MAX_COMMERCE_ZHIXIN_SRC_NUM; i++) {
        char conf_key[PATH_SIZE];

        // commerce_zhixin_src_info_id
        snprintf(conf_key, PATH_SIZE, "commerce_zhixin_src_info_id_%u", i);
        if (ul_getconfuint(g_conf.pconf, conf_key, &(g_conf.commerce_zhixin_src_info[i].id)) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %u", conf_key, g_conf.commerce_zhixin_src_info[i].id);
        // commerce_zhixin_src_info_pos
        snprintf(conf_key, PATH_SIZE, "commerce_zhixin_src_info_pos_%u", i);
        if (ul_getconfuint(g_conf.pconf, conf_key, &(g_conf.commerce_zhixin_src_info[i].pos)) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %u", conf_key, g_conf.commerce_zhixin_src_info[i].pos);
    }

    if (ul_getconfint(g_conf.pconf, "src_num", &g_conf.src_num) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find src_num conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "src_num = %d", g_conf.src_num);

    if (ul_getconfint(g_conf.pconf, "query_source", &g_conf.query_source) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find query_source conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "query_source = %d", g_conf.query_source);

    if (ul_getconfint(g_conf.pconf, "retry_num", &g_conf.retry_num) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find retry_num conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "retry_num = %d", g_conf.retry_num);

    if (ul_getconfint(g_conf.pconf, "passport", &g_conf.passport) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find passport conf_item. ");
        g_conf.passport = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "passport = %d", g_conf.passport);

    if (ul_getconfnstr(g_conf.pconf, "platform", g_conf.platform, sizeof(g_conf.platform)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find platform conf_item. ");
        g_conf.platform[0] = '\n';
    }
    WRITE_LOG(UL_LOG_NOTICE, "platform = %s", g_conf.platform);

    if (ul_getconfuint64(g_conf.pconf, "request_time", &(g_conf.request_time)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find request_time conf_item. ");
        g_conf.request_time = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "request_time = %llu", g_conf.request_time);

    if (ul_getconfuint(g_conf.pconf, "us_result_size", &(g_conf.us_result_size)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find us_result_size conf_item. ");
        g_conf.us_result_size = 0;
    }

    if (ul_getconfuint(g_conf.pconf, "us_result_title_size", &(g_conf.us_result_title_size)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find us_result_title_size conf_item. ");
        g_conf.us_result_title_size = 0;
    }
    if (ul_getconfuint(g_conf.pconf, "us_result_desc_size", &(g_conf.us_result_desc_size)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find us_result_desc_size conf_item. ");
        g_conf.us_result_desc_size = 0;
    }

    if (ul_getconfuint(g_conf.pconf, "us_result_url_sign_size", &(g_conf.us_result_url_sign_size)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find us_result_url_sign_size conf_item. ");
        g_conf.us_result_url_sign_size = 0;
    }
    WRITE_LOG(UL_LOG_DEBUG, "us_result_url_sign_size: %u", g_conf.us_result_url_sign_size);

    if (ul_getconfuint(g_conf.pconf, "us_result_stdstg_size", &(g_conf.us_result_stdstg_size)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find us_result_stdstg_size conf_item. ");
        g_conf.us_result_stdstg_size = 0;
    }
    WRITE_LOG(UL_LOG_DEBUG, "us_result_stdstg_size: %u", g_conf.us_result_stdstg_size);


    if (g_conf.us_result_size > 0) {
        if (g_conf.us_result_size > MAX_US_RES_NUM) {
            g_conf.us_result_size = MAX_US_RES_NUM;
        }
        char tmp_buf[UI_URL_LENGTH * MAX_US_RES_NUM];
        if (ul_getconfnstr(g_conf.pconf, "default_target_url", tmp_buf, sizeof(tmp_buf)) < 0) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find default_target_url conf_item. ");
            g_conf.us_result_size = 0;
        } else {
            char * url_head = tmp_buf;
            WRITE_LOG(UL_LOG_DEBUG, "default_target_url: %s", tmp_buf);
            for (unsigned int i = 0;i < g_conf.us_result_size - 1;i ++) {
                char * ptr = strstr(url_head,";");
                if (!ptr) {
                    WRITE_LOG(UL_LOG_WARNING, "us_result_format error ");
                    g_conf.us_result_size = i + 1;
                    break;
                }
                else {
                    *ptr = '\0';
                    strncpy(g_conf.default_target_url[i], url_head, ptr - url_head);
                    url_head = ptr + 1;
                }
            }
            strncpy(g_conf.default_target_url[g_conf.us_result_size - 1], url_head, strlen(url_head));
        }
    }

    if (g_conf.us_result_title_size > 0) {
        if (g_conf.us_result_title_size > MAX_US_RES_NUM) {
            g_conf.us_result_title_size = MAX_US_RES_NUM;
        }
        char tmp_buf[UI_URL_LENGTH * MAX_US_RES_NUM];
        if (ul_getconfnstr(g_conf.pconf, "default_target_title", tmp_buf, sizeof(tmp_buf)) < 0) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find default_target_title conf_item. ");
            g_conf.us_result_title_size = 0;
        } else {
            WRITE_LOG(UL_LOG_DEBUG, "default_target_title: %s", tmp_buf);
            char * title_head = tmp_buf;
            for (unsigned int i = 0;i < g_conf.us_result_title_size - 1;i ++) {
                char * ptr = strstr(title_head,";");
                if (!ptr) {
                    WRITE_LOG(UL_LOG_WARNING, "us_result_format error ");
                    g_conf.us_result_title_size = i + 1;
                    break;
                }
                else {
                    *ptr = '\0';
                    strncpy(g_conf.default_target_title[i], title_head, ptr - title_head);
                    title_head = ptr + 1;
                    WRITE_LOG(UL_LOG_DEBUG,"find default_target_title: %s", g_conf.default_target_title[i]);
                }
            }
            strncpy(g_conf.default_target_title[g_conf.us_result_title_size - 1], title_head, strlen(title_head));
            WRITE_LOG(UL_LOG_DEBUG,"find default_target_title: %s", g_conf.default_target_title[g_conf.us_result_title_size - 1]);
        }
    }

    if (g_conf.us_result_desc_size > 0) {
        if (g_conf.us_result_desc_size > MAX_US_RES_NUM) {
            g_conf.us_result_desc_size = MAX_US_RES_NUM;
        }
        char tmp_buf[UI_URL_LENGTH * MAX_US_RES_NUM];
        if (ul_getconfnstr(g_conf.pconf, "default_target_desc", tmp_buf, sizeof(tmp_buf)) < 0) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find default_target_desc conf_item. ");
            g_conf.us_result_desc_size = 0;
        } else {
            WRITE_LOG(UL_LOG_DEBUG, "default_target_desc: %s", tmp_buf);
            char * desc_head = tmp_buf;
            for (unsigned int i = 0;i < g_conf.us_result_desc_size - 1;i ++) {
                char * ptr = strstr(desc_head,";");
                if (!ptr) {
                    WRITE_LOG(UL_LOG_WARNING, "us_result_format error ");
                    g_conf.us_result_desc_size = i + 1;
                    break;
                }
                else {
                    *ptr = '\0';
                    strncpy(g_conf.default_target_desc[i], desc_head, ptr - desc_head);
                    desc_head = ptr + 1;
                    WRITE_LOG(UL_LOG_DEBUG,"find default_target_desc: %s", g_conf.default_target_desc[i]);
                }
            }
            strncpy(g_conf.default_target_desc[g_conf.us_result_desc_size - 1], desc_head, strlen(desc_head));
            WRITE_LOG(UL_LOG_DEBUG,"find default_target_desc: %s", g_conf.default_target_desc[g_conf.us_result_desc_size - 1]);
        }
    }

    if (g_conf.us_result_url_sign_size > 0) {
        if (g_conf.us_result_url_sign_size > MAX_US_RES_NUM) {
            g_conf.us_result_url_sign_size = MAX_US_RES_NUM;
        }
        char tmp_buf[UI_URL_LENGTH * MAX_US_RES_NUM];
        if (ul_getconfnstr(g_conf.pconf, "default_url_sign", tmp_buf, sizeof(tmp_buf)) < 0) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find default_url_sign conf_item. ");
            g_conf.us_result_url_sign_size = 0;
        } else {
            WRITE_LOG(UL_LOG_DEBUG, "default_url_sign: %s", tmp_buf);
            char * url_sign_head = tmp_buf;
            for (unsigned int i = 0; i < g_conf.us_result_url_sign_size - 1; i++) {
                char * ptr = strstr(url_sign_head,";");
                if (!ptr) {
                    WRITE_LOG(UL_LOG_WARNING, "us_result_format error ");
                    g_conf.us_result_url_sign_size = i + 1;
                    break;
                } else {
                    *ptr = '\0';
                    strncpy(g_conf.default_url_sign[i], url_sign_head, ptr - url_sign_head);
                    url_sign_head = ptr + 1;
                    WRITE_LOG(UL_LOG_DEBUG,"find default_url_sign: %s", g_conf.default_url_sign[i]);
                }
            }
            strncpy(g_conf.default_url_sign[g_conf.us_result_url_sign_size - 1], url_sign_head, strlen(url_sign_head));
            WRITE_LOG(UL_LOG_DEBUG,"find default_url_sign: %s", g_conf.default_url_sign[g_conf.us_result_url_sign_size - 1]);
        }
    }

    if (g_conf.us_result_stdstg_size > 0) {
        if (g_conf.us_result_stdstg_size > MAX_US_RES_NUM) {
            g_conf.us_result_stdstg_size = MAX_US_RES_NUM;
        }
        char tmp_buf[UI_URL_LENGTH * MAX_US_RES_NUM];
        if (ul_getconfnstr(g_conf.pconf, "default_stdstg", tmp_buf, sizeof(tmp_buf)) < 0) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find default_stdstg conf_item. ");
            g_conf.us_result_stdstg_size = 0;
        } else {
            WRITE_LOG(UL_LOG_DEBUG, "default_stdstg: %s", tmp_buf);
            char * stdstg_head = tmp_buf;
            for (unsigned int i = 0; i < g_conf.us_result_stdstg_size - 1; i++) {
                char * ptr = strstr(stdstg_head,";");
                if (!ptr) {
                    WRITE_LOG(UL_LOG_WARNING, "us_result_format error ");
                    g_conf.us_result_stdstg_size = i + 1;
                    break;
                } else {
                    *ptr = '\0';
                    strncpy(g_conf.default_stdstg[i], stdstg_head, ptr - stdstg_head);
                    stdstg_head = ptr + 1;
                    WRITE_LOG(UL_LOG_DEBUG,"find default_stdstg: %s", g_conf.default_stdstg[i]);
                }
            }
            strncpy(g_conf.default_stdstg[g_conf.us_result_stdstg_size - 1], stdstg_head, strlen(stdstg_head));
            WRITE_LOG(UL_LOG_DEBUG,"find default_stdstg: %s", g_conf.default_stdstg[g_conf.us_result_stdstg_size - 1]);
        }
    }

    if (ul_getconfuint(g_conf.pconf, "trade_id", &(g_conf.trade_id)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find trade_id conf_item. ");
        g_conf.trade_id = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "trade_id = %u", g_conf.trade_id);

    if (ul_getconfnstr(g_conf.pconf, "baidu_id", g_conf.baidu_id, BAIDU_ID_LEN) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find baidu_id conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "baidu_id = %s", g_conf.baidu_id);

    if (ul_getconfnstr(g_conf.pconf, "sid_list", g_conf.sid_list, IM_IF_EXTRA_INFO_LEN) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find sid_list conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "sid_list = %s", g_conf.sid_list);
    
    if (ul_getconfnstr(g_conf.pconf, "flow_tag", g_conf.flow_tag, sizeof(g_conf.flow_tag)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Cann't find flow_tag conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "flow_tag = %s", g_conf.flow_tag);

    get_conf_int(g_conf.pconf, "pid", &(g_conf.pid), 0);
    WRITE_LOG(UL_LOG_NOTICE, "pid = %d", g_conf.pid);

    get_conf_uint(g_conf.pconf, "budget_bucket_id", &(g_conf.budget_bucket_id), 0);
    WRITE_LOG(UL_LOG_NOTICE, "budget_bucket_id = %u", g_conf.budget_bucket_id);

    get_conf_uint(g_conf.pconf, "mri_trace_tag", &(g_conf.mri_trace_tag), 0);
    WRITE_LOG(UL_LOG_NOTICE, "mri_trace_tag = %u", g_conf.mri_trace_tag);

    get_conf_int(g_conf.pconf, "cid", &(g_conf.cid), 0);
    WRITE_LOG(UL_LOG_NOTICE, "cid = %d", g_conf.cid);

    g_conf.nova_title[0] = '\0';
    ul_getconfnstr(g_conf.pconf, "nova_title", g_conf.nova_title, sizeof(g_conf.nova_title));
    WRITE_LOG(UL_LOG_NOTICE, "nova_title = %s", g_conf.nova_title);

    if (ul_getconfint(g_conf.pconf, "pre_ad_num", &(g_conf.pre_ad_num)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find pre_ad_num conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "pre_ad_num = %d", g_conf.pre_ad_num);

    if (ul_getconfuint(g_conf.pconf, "is_mode", &(g_conf.is_mode)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find is_mode conf_item. ");
        g_conf.is_mode = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "is_mode = %u", g_conf.is_mode);

    if (ul_getconfuint(g_conf.pconf, "ignore_ums", &(g_conf.ignore_ums)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find ignore_ums conf_item. ");
        g_conf.ignore_ums = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "ignore_ums = %u", g_conf.ignore_ums);

    if (ul_getconfuint(g_conf.pconf, "ignore_uas", &(g_conf.ignore_uas)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find ignore_uas conf_item. ");
        g_conf.ignore_uas = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "ignore_uas = %u", g_conf.ignore_uas);

    if (ul_getconfuint(g_conf.pconf, "ignore_upin", &(g_conf.ignore_upin)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find ignore_upin conf_item. ");
        g_conf.ignore_upin = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "ignore_upin = %u", g_conf.ignore_upin);

    if (ul_getconfuint(g_conf.pconf, "ignore_kaiwu", &(g_conf.ignore_kaiwu)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find ignore_kaiwu conf_item. ");
        g_conf.ignore_kaiwu = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "ignore_kaiwu = %u", g_conf.ignore_kaiwu);

    if (ul_getconfuint(g_conf.pconf, "bes_level", &(g_conf.bes_level)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find bes_level conf_item. ");
        g_conf.bes_level = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "bes_level = %u", g_conf.bes_level);

    if (ul_getconfuint(g_conf.pconf, "lite_bes_level", &(g_conf.lite_bes_level)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find lite_bes_level conf_item. ");
        g_conf.lite_bes_level = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "lite_bes_level = %u", g_conf.lite_bes_level);

    if (ul_getconfuint(g_conf.pconf, "edu", &(g_conf.adx_edu)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find adx_edu conf_item. ");
        g_conf.adx_edu = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "adx_edu = %u", g_conf.adx_edu);

    if (ul_getconfuint(g_conf.pconf, "ei_query_num", &(g_conf.adx_ei_query_num)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find ei_query_num conf_item. ");
        g_conf.adx_ei_query_num = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "adx_ei_query_num = %u", g_conf.adx_ei_query_num);

    if (ul_getconfuint(g_conf.pconf, "trochi_index", &(g_conf.trochi_index)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find trochi_index conf_item. ");
        g_conf.trochi_index = 0;
    }

    if (ul_getconfint(g_conf.pconf, "raw_data_num", &(g_conf.raw_data_list_num)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find raw_data_list_num conf_item. ");
        g_conf.raw_data_list_num = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "raw_data_num = %d", g_conf.raw_data_list_num);


    if (ul_getconfnstr(g_conf.pconf, "sp_page_id", g_conf.sp_page_id, sizeof(g_conf.sp_page_id)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Cann't find sp_page_id conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "sp_page_id = %s", g_conf.sp_page_id);

    if (ul_getconfnstr(g_conf.pconf, "sp_app_id", g_conf.sp_app_id, sizeof(g_conf.sp_app_id)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Cann't find sp_app_id conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "sp_app_id = %s", g_conf.sp_app_id);

    if (ul_getconfnstr(g_conf.pconf, "sp_title", g_conf.sp_title, sizeof(g_conf.sp_title)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Cann't find sp_title conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "sp_title = %s", g_conf.sp_title);

    if (ul_getconfnstr(g_conf.pconf, "sp_tags", g_conf.sp_tags, sizeof(g_conf.sp_tags)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Cann't find sp_tags conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "sp_tags = %s", g_conf.sp_tags);

    if (ul_getconfnstr(g_conf.pconf, "sp_url", g_conf.sp_url, sizeof(g_conf.sp_url)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Cann't find sp_url conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "sp_url = %s", g_conf.sp_url);

    if (ul_getconfnstr(g_conf.pconf, "sp_category", g_conf.sp_category, sizeof(g_conf.sp_category)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Cann't find sp_category conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "sp_category = %s", g_conf.sp_category);

    if (ul_getconfnstr(g_conf.pconf, "sp_sub_category", g_conf.sp_sub_category, sizeof(g_conf.sp_sub_category)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Cann't find sp_sub_category conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "sp_sub_category = %s", g_conf.sp_sub_category);

    if (ul_getconfnstr(g_conf.pconf, "sp_category_id", g_conf.sp_category_id, sizeof(g_conf.sp_category_id)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Cann't find sp_category_id conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "sp_category_id = %s", g_conf.sp_category_id);

    if (ul_getconfnstr(g_conf.pconf, "sp_sub_category_id", g_conf.sp_sub_category_id, sizeof(g_conf.sp_sub_category_id)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Cann't find sp_sub_category_id conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "sp_sub_category_id = %s", g_conf.sp_sub_category_id);

    if (ul_getconfnstr(g_conf.pconf, "sp_web_url", g_conf.sp_web_url, sizeof(g_conf.sp_web_url)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Cann't find sp_web_url conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "sp_web_url = %s", g_conf.sp_web_url);

    if (ul_getconfnstr(g_conf.pconf, "sp_wd_title", g_conf.sp_wd_title, sizeof(g_conf.sp_wd_title)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Cann't find sp_wd_title conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "sp_wd_title = %s", g_conf.sp_wd_title);

    if (ul_getconfnstr(g_conf.pconf, "sp_description", g_conf.sp_description, sizeof(g_conf.sp_description)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Cann't find sp_description conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "sp_description = %s", g_conf.sp_description);

    if (ul_getconfnstr(g_conf.pconf, "sp_keywords", g_conf.sp_keywords, sizeof(g_conf.sp_keywords)) < 1) {
        WRITE_LOG(UL_LOG_WARNING, "Cann't find sp_keywords conf_item. ");
        return -1;
    }
    WRITE_LOG(UL_LOG_NOTICE, "sp_keywords = %s", g_conf.sp_keywords);

    {
        if (ul_getconfint(g_conf.pconf, "flow_header_size", &g_conf.flow_header_size) < 0) {
            g_conf.flow_header_size = 0;
        }
        for (int32_t i = 0; i < g_conf.flow_header_size; i++) {
            char conf_key[128];
            char conf_val[512];
            // get key
            snprintf(conf_key, sizeof(conf_key), "flow_header_key_%d", i);
            if (ul_getconfnstr(g_conf.pconf, conf_key, conf_val, sizeof(conf_val)) < 1) {
                WRITE_LOG(UL_LOG_WARNING, "fail to get %s", conf_key);
                return -1;
            }
            std::string header_key(conf_val);
            // get val
            snprintf(conf_key, sizeof(conf_key), "flow_header_val_%d", i);
            if (ul_getconfnstr(g_conf.pconf, conf_key, conf_val, sizeof(conf_val)) < 1) {
                WRITE_LOG(UL_LOG_WARNING, "fail to get %s", conf_key);
                return -1;
            }
            std::string header_val(conf_val);
            // set
            g_conf.versioned_flow_header->set(header_key, header_val);
            WRITE_LOG(UL_LOG_NOTICE, "add header %s = %s", header_key.c_str(), header_val.c_str());
        }
    }

    for (int i = 0; i < g_conf.adx_ei_query_num; i++) {
        char conf_key[PATH_SIZE] = {0};
        snprintf(conf_key, PATH_SIZE, "ei_query_%d", i);
        if (ul_getconfuint64(g_conf.pconf, conf_key, &g_conf.adx_ei_query[i]) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %d", conf_key, g_conf.adx_ei_query[i]);
    }

    for (uint32_t i = 0; i < g_conf.raw_data_list_num; i++) {
        char conf_key[PATH_SIZE] = {0};
        snprintf(conf_key, PATH_SIZE, "raw_data_%d", i);
        if (ul_getconfnstr(g_conf.pconf, conf_key, g_conf.raw_data[i], sizeof(g_conf.raw_data[i])) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %s", conf_key, g_conf.raw_data[i]);
        
        snprintf(conf_key, PATH_SIZE, "data_items_%d", i);
        if (ul_getconfnstr(g_conf.pconf, conf_key, g_conf.data_items[i], sizeof(g_conf.data_items[i])) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %s", conf_key, g_conf.data_items[i]);
        
        snprintf(conf_key, PATH_SIZE, "data_type_%d", i);
        if (ul_getconfuint(g_conf.pconf, conf_key, &g_conf.data_type[i]) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %d", conf_key, g_conf.data_type[i]);
        
        snprintf(conf_key, PATH_SIZE, "timestamp_%d", i);
        if (ul_getconfuint(g_conf.pconf, conf_key, &g_conf.timestamp[i]) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %d", conf_key, g_conf.timestamp[i]);
        
        snprintf(conf_key, PATH_SIZE, "is_splitted_%d", i);
        if (ul_getconfuint(g_conf.pconf, conf_key, &g_conf.is_splitted[i]) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %d", conf_key, g_conf.is_splitted[i]);
    }


    if (ul_getconfuint(g_conf.pconf, "is_bd", &(g_conf.is_bd)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find is_bd conf_item. ");
        g_conf.is_bd = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "is_bd = %u", g_conf.is_bd);

    if (ul_getconfuint(g_conf.pconf, "is_pstg", &(g_conf.is_pstg)) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't find is_pstg conf_item. ");
        g_conf.is_pstg = 0;
    }
    WRITE_LOG(UL_LOG_NOTICE, "is_pstg = %u", g_conf.is_pstg);

    if ('\0' == g_conf.req_print[0]) {
        // 如果没有命令行指定，读取配置文件
        if (ul_getconfnstr(g_conf.pconf, "req_print", g_conf.req_print, sizeof(g_conf.req_print))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "req_print", g_conf.req_print);
        } else {
            g_conf.req_print[0] = '\0';
        }
    }

    if ('\0' == g_conf.refer[0]) {
        // 如果没有命令行指定，读取配置文件
        if (ul_getconfnstr(g_conf.pconf, "refer", g_conf.refer, sizeof(g_conf.refer))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "refer", g_conf.refer);
        } else {
            g_conf.refer[0] = '\0';
        }
    }

    if ('\0' == g_conf.ui_url[0]) {
        if (ul_getconfnstr(g_conf.pconf, "ui_url", g_conf.ui_url, sizeof(g_conf.ui_url))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "ui_url", g_conf.ui_url);
        } else {
            g_conf.ui_url[0] = '\0';
        }
    }

    if ('\0' == g_conf.general_trans_data[0]) {
        if (ul_getconfnstr(g_conf.pconf, "general_trans_data", g_conf.general_trans_data,
                    sizeof(g_conf.general_trans_data))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "general_trans_data", g_conf.general_trans_data);
        } else {
            g_conf.general_trans_data[0] = '\0';
        }
    }

    if ('\0' == g_conf.additional_limit[0]) {
        if (ul_getconfnstr(g_conf.pconf, "additional_limit", g_conf.additional_limit,
                    sizeof(g_conf.additional_limit))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "additional_limit", g_conf.additional_limit);
        } else {
            g_conf.additional_limit[0] = '\0';
        }
    }
    if ('\0' == g_conf.cold_boot_info[0]) {
        if (ul_getconfnstr(g_conf.pconf, "cold_boot_info", g_conf.cold_boot_info,
                           sizeof(g_conf.cold_boot_info))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "cold_boot_info", g_conf.cold_boot_info);
        } else {
            g_conf.cold_boot_info[0] = '\0';
        }
    }
    if ('\0' == g_conf.adx_req_trans[0]) {
        if (ul_getconfnstr(g_conf.pconf, "adx_req_trans", g_conf.adx_req_trans,
                           sizeof(g_conf.adx_req_trans))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "adx_req_trans", g_conf.adx_req_trans);
        } else {
            g_conf.adx_req_trans[0] = '\0';
        }
    }

    if ('\0' == g_conf.common_filter_trans_data[0]) {
        if (ul_getconfnstr(g_conf.pconf, "common_filter_trans_data", g_conf.common_filter_trans_data,
                    sizeof(g_conf.common_filter_trans_data))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "common_filter_trans_data", g_conf.common_filter_trans_data);
        } else {
            g_conf.common_filter_trans_data[0] = '\0';
        }
    }

    if ('\0' == g_conf.style_candidates[0]) {
        if (ul_getconfnstr(g_conf.pconf, "style_candidates", g_conf.style_candidates,
                    sizeof(g_conf.style_candidates))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "style_candidates", g_conf.style_candidates);
        } else {
            g_conf.style_candidates[0] = '\0';
        }
    }

    if ('\0' == g_conf.cache_package[0]) {
        if (ul_getconfnstr(g_conf.pconf, "cache_package", g_conf.cache_package,
                    sizeof(g_conf.cache_package))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "cache_package", g_conf.cache_package);
        } else {
            g_conf.cache_package[0] = '\0';
        }
    }

    if ('\0' == g_conf.as_ori_plat[0]) {
        if (ul_getconfnstr(g_conf.pconf, "as_ori_plat", g_conf.as_ori_plat,
                    sizeof(g_conf.as_ori_plat))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "as_ori_plat", g_conf.as_ori_plat);
        } else {
            g_conf.as_ori_plat[0] = '\0';
        }
    }


    if ('\0' == g_conf.rec_streamdata[0]) {
        if (ul_getconfnstr(g_conf.pconf, "rec_streamdata", g_conf.rec_streamdata,
                    sizeof(g_conf.rec_streamdata))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "rec_streamdata", g_conf.rec_streamdata);
        } else {
            g_conf.rec_streamdata[0] = '\0';
        }
    }

    if ('\0' == g_conf.columbus_info[0]) {
        if (ul_getconfnstr(g_conf.pconf, "columbus_info", g_conf.columbus_info,
                    sizeof(g_conf.columbus_info))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "columbus_info", g_conf.columbus_info);
        } else {
            g_conf.columbus_info[0] = '\0';
        }
    }

    if ('\0' == g_conf.user_attentions[0]) {
        if (ul_getconfnstr(g_conf.pconf, "user_attentions", g_conf.user_attentions,
                    sizeof(g_conf.user_attentions))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "user_attentions", g_conf.user_attentions);
        } else {
            g_conf.user_attentions[0] = '\0';
        }
    }

    if ('\0' == g_conf.shown_info[0]) {
        if (ul_getconfnstr(g_conf.pconf, "shown_info", g_conf.shown_info,
                    sizeof(g_conf.shown_info))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "shown_info", g_conf.shown_info);
        } else {
            g_conf.shown_info[0] = '\0';
        }
    }

    if ('\0' == g_conf.bes_device_id_list[0]) {
        if (ul_getconfnstr(g_conf.pconf, "bes_device_id_list", g_conf.bes_device_id_list,
                    sizeof(g_conf.bes_device_id_list))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", "bes_device_id_list", g_conf.bes_device_id_list);
        } else {
            g_conf.bes_device_id_list[0] = '\0';
        }
    }

    // for every sources
    for (int i = 0; i < g_conf.src_num; i++) {
        char conf_key[PATH_SIZE];

        // title_len
        snprintf(conf_key, PATH_SIZE, "title_len_%d", i);
        if (ul_getconfint(g_conf.pconf, conf_key, &g_conf.title_len[i]) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %d", conf_key, g_conf.title_len[i]);

        // desc1_len
        snprintf(conf_key, PATH_SIZE, "desc1_len_%d", i);
        if (ul_getconfint(g_conf.pconf, conf_key, &g_conf.desc1_len[i]) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %d", conf_key, g_conf.desc1_len[i]);

        // desc2_len
        snprintf(conf_key, PATH_SIZE, "desc2_len_%d", i);
        if (ul_getconfint(g_conf.pconf, conf_key, &g_conf.desc2_len[i]) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %d", conf_key, g_conf.desc2_len[i]);

        // src_id
        snprintf(conf_key, PATH_SIZE, "src_id_%d", i);
        if (ul_getconfint(g_conf.pconf, conf_key, &g_conf.src_id[i]) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %d", conf_key, g_conf.src_id[i]);

        // req_num
        snprintf(conf_key, PATH_SIZE, "req_num_%d", i);
        if (ul_getconfint(g_conf.pconf, conf_key, &g_conf.req_num[i]) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %d", conf_key, g_conf.req_num[i]);

        // ad_offset
        snprintf(conf_key, PATH_SIZE, "ad_offset_%d", i);
        if (ul_getconfint(g_conf.pconf, conf_key, &g_conf.ad_offset[i]) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %d", conf_key, g_conf.ad_offset[i]);

        // charge_name
        snprintf(conf_key, PATH_SIZE, "charge_name_%d", i);
        if (ul_getconfnstr(g_conf.pconf, conf_key, g_conf.charge_name[i], CHARGE_NAME_LEN) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %s", conf_key, g_conf.charge_name[i]);

        // place_id
        snprintf(conf_key, PATH_SIZE, "place_id_%d", i);
        if (ul_getconfnstr(g_conf.pconf, conf_key, g_conf.place_id[i], PLACEID_LEN) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %s", conf_key, g_conf.place_id[i]);

        // need_region
        snprintf(conf_key, PATH_SIZE, "need_region_%d", i);
        if (ul_getconfint(g_conf.pconf, conf_key, &(g_conf.need_region[i])) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %d", conf_key, g_conf.need_region[i]);

        // need_flush
        snprintf(conf_key, PATH_SIZE, "need_flush_%d", i);
        if (ul_getconfint(g_conf.pconf, conf_key, &(g_conf.need_flush[i])) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        g_conf.need_flush[i] = g_conf.need_flush[i] == 1 ? 0 : 1;
        WRITE_LOG(UL_LOG_NOTICE, "%s = %d", conf_key, g_conf.need_flush[i]);

        // lastshow_num
        snprintf(conf_key, PATH_SIZE, "lastshow_num_%d", i);
        if (ul_getconfint(g_conf.pconf, conf_key, &(g_conf.lastshow_num[i])) < 1) {
            WRITE_LOG(UL_LOG_WARNING, "Can't find %s conf_item. ", conf_key);
            return -1;
        }
        WRITE_LOG(UL_LOG_NOTICE, "%s = %d", conf_key, g_conf.lastshow_num[i]);

        snprintf(conf_key, PATH_SIZE, "src_print_%d", i);
        if (ul_getconfnstr(g_conf.pconf, conf_key, g_conf.src_print[i], sizeof(g_conf.src_print[i]))) {
            WRITE_LOG(UL_LOG_NOTICE, "%s = %s", conf_key, g_conf.src_print[i]);
        } else {
            g_conf.src_print[i][0] = '\0';
        }
    }

    return 0;
}

//解析g_conf中的ovlexp_str_info,并填充到g_conf.ovlexp_info中
int parse_ovlexp_info()
{
    if (g_conf.ovlexp_info == NULL || g_conf.ovlexp_str_info[0] == '\0') {
        WRITE_LOG(UL_LOG_WARNING, "prase failed, parameter invalid, ovlexp_info[%p], ovlexp_str_info[%s]",
                g_conf.ovlexp_info, g_conf.ovlexp_str_info);
        return -1;
    }

    control_header::ovlexp_t* p_ovlexp = g_conf.ovlexp_info;
    char* ovlexp_str = g_conf.ovlexp_str_info;

    //需要用到的分隔符
    //输入的example  /* -e 1001-1-A:2@imas;B:1@imbs;C:strparam@ras,1002-3-a:3@imas;b:1@asq */
    //

    static const char OVLEXP_DELIM = ',';
    static const char OVLEXP_INTERNAL_DELIM = '#';
    static const char OVLEXP_PARAM_DELIM = '^';
    static const char OVLEXP_KEY_DELIM = ':';
    static const char OVLEXP_MODULE_DELIM = '@';

    //实验配置
    static const int OVLEXP_MAX_EXP_NUM = 1024;
    static const int OVLEXP_MAX_PARAM_NUM = 1024;
    static const int OVLEXP_MODULE_NUM = 17;
    static const char OVLEXP_MODULE_NAME[OVLEXP_MODULE_NUM][PATH_SIZE] = {
        "imas", "imbs", "asq", "asq_personal_clkq", "wise_asq_personal_clkq",
        "feedbs", "gxyfeedctrq", "pamixer", "predictor", "feedadrest",
        "goldengate","platform", "feedas", "feedclkq", "usercenter",
        "customercenter", "rtaserver"};

    char module_expid_str[OVLEXP_MODULE_NUM][PATH_SIZE];	//记录每个模块的expid_str
    int module_str_off[OVLEXP_MODULE_NUM];
    for (int i = 0; i < OVLEXP_MODULE_NUM; i++) {
        bzero(module_expid_str[i], sizeof(module_expid_str[i]));
        module_str_off[i] = 0;
    }

    set<string> expids;
    set<string>::iterator exp_iter;

    //,对实验切割
    char exps_str[OVLEXP_MAX_EXP_NUM][PATH_SIZE];
    int expnum = rt_parse_str_list(&exps_str[0][0], OVLEXP_MAX_EXP_NUM, PATH_SIZE, ovlexp_str,
                 OVLEXP_DELIM);
    if (expnum < 0) {
        WRITE_LOG(UL_LOG_WARNING, "parse exps_str[%s] failed, ret[%d]", ovlexp_str, expnum);
        return -1;
    }

    try {

        WRITE_LOG(UL_LOG_DEBUG, "split get exp num[%d]", expnum);

        //逐个实验id处理
        for (int i = 0 ; i < expnum; i++) {
            WRITE_LOG(UL_LOG_DEBUG, "exp[%d], expinfo_str[%s]", i, exps_str[i]);
            //实验内部切割
            //expid - paramsetid - paraminfo
            char exp_inter_info[3][PATH_SIZE];
            int exp_internal = rt_parse_str_list(&exp_inter_info[0][0], 3, PATH_SIZE, exps_str[i],
                               OVLEXP_INTERNAL_DELIM);
            if (exp_internal != 3) {
                WRITE_LOG(UL_LOG_WARNING, "parse internal failed, exp_str[%s], i[%d], ret[%d]",
                        exps_str[i], i, exp_internal);
                return -1;
            }

            //check是否已经有了某个实验的expid了
            exp_iter = expids.find(exp_inter_info[0]);
            if (exp_iter != expids.end()) {
                WRITE_LOG(UL_LOG_WARNING, "expid has conflict, expid[%s]", exp_inter_info[0]);
                return -1;
            }

            //记录该expid
            expids.insert(exp_inter_info[0]);

            //拼串
            char exp_ids[PATH_SIZE];
            snprintf(exp_ids, PATH_SIZE, "%s-%s", exp_inter_info[0], exp_inter_info[1]);

            //处理param列表
            char param_list[OVLEXP_MAX_PARAM_NUM][PATH_SIZE];
            int param_num = rt_parse_str_list(&param_list[0][0], OVLEXP_MAX_PARAM_NUM, PATH_SIZE,
                            exp_inter_info[2], OVLEXP_PARAM_DELIM);
            if (param_num < 0) {
                WRITE_LOG(UL_LOG_WARNING, "parse param list failed, paramset[%s]", exp_inter_info[2]);
                return -1;
            }

            //用于记录该实验id是否已经添加到对应module的expid中
            int has_join_expid[OVLEXP_MODULE_NUM];
            for (int j = 0 ; j < OVLEXP_MODULE_NUM; j++) {
                has_join_expid[j] = 0;
            }


            for (int j = 0 ; j < param_num ; j++) {
                WRITE_LOG(UL_LOG_DEBUG, "param split:[%s]", param_list[j]);
                //key:value@module
                char* delim = NULL;
                char* key = NULL;
                char* value = NULL;
                char* module = NULL;
                char* p_str = param_list[j];

                //获取key
                delim = strchr(p_str, OVLEXP_KEY_DELIM);
                if (delim == NULL) {
                    WRITE_LOG(UL_LOG_WARNING, "get key value delimter failed, str[%s]", p_str);
                    return -1;
                }
                key = p_str;

                *delim = '\0';
                p_str = delim + 1;


                //获取value
                delim = strchr(p_str, OVLEXP_MODULE_DELIM);
                if (delim == NULL) {
                    WRITE_LOG(UL_LOG_WARNING, "get value module delimter failed, str[%s]", p_str);
                    return -1;
                }
                value = p_str;

                //最后是module
                *delim = '\0';
                module = delim + 1;

                if (key == NULL || value == NULL || module == NULL) {
                    WRITE_LOG(UL_LOG_WARNING, "split failed, key[%p], value[%p], module[%p]", key, value, module);
                    return -1;
                }

                WRITE_LOG(UL_LOG_DEBUG, "get param info: param[%s], value[%s], module[%s]", key, value, module);


                //将key,value,module填充control_header::ovlexp里
                //1. 判断module名是否合法(为imas,imbs)
                int module_idx = -1;
                for (int k = 0; k < OVLEXP_MODULE_NUM; k++) {
                    if (strcmp(module, OVLEXP_MODULE_NAME[k]) == 0) {
                        module_idx = k;
                        break;
                    }
                }
                if (module_idx == -1) {
                    WRITE_LOG(UL_LOG_WARNING, "module name is invalid, [%s]", module);
                    return -1;
                }

                //2. 获取对应module的control_header::module_param_t
                control_header::module_param_t* p_module_param = NULL;
                for (int k = 0; k < (int)p_ovlexp->m_module_params()->size(); k++) {
                    control_header::module_param_t* tmp_module = p_ovlexp->m_module_params(k);
                    const char* tmp_module_name = tmp_module->module_name();
                    if (tmp_module_name != NULL && strcmp(tmp_module_name, module) == 0) {	//found module
                        p_module_param = tmp_module;
                        break;
                    }
                }

                //not found, creata a new one
                if (p_module_param == NULL) {
                    p_module_param = p_ovlexp->m_module_params()->push_back();
                    if (p_module_param == NULL) {
                        WRITE_LOG(UL_LOG_WARNING, "module param push_back failed!");
                        return -1;
                    }
                    //set module name
                    p_module_param->set_module_name(module);
                }

                //3. 寻找是否已经存在了key, 有则覆盖 ....如果是launch层需要覆盖，这个后续需要确认
                for (int k = 0; k < (int)p_module_param->m_params()->size(); k++) {
                    control_header::ovlexp_param_t* p_param = p_module_param->m_params(k);
                    const char* name = p_param->name();
                    if (name != NULL && strcmp(name, key) == 0) {
                        WRITE_LOG(UL_LOG_WARNING, "conflict param[%s] in module[%s]", key, module);
                        return -1;
                    }
                }

                //4. not found, 设置key&value
                control_header::ovlexp_param_t* p_param = p_module_param->m_params()->push_back();
                p_param->set_name(key);
                p_param->set_value(value);


                //5. 判断该实验的id是否输入到了模块的实验id中，没有则直接输入
                if (has_join_expid[module_idx] == 0) {
                    p_module_param->set_exp_ids(p_module_param->exp_ids_size(), exp_ids);
                    has_join_expid[module_idx] = 1;
                }
            }

            //将该实验添加到全局的信息中
            p_ovlexp->set_exp_ids(i, exp_ids);
        }

    } catch (const bsl::Exception& cre) {
        WRITE_LOG(UL_LOG_WARNING, "parse ovlexp and set failed, except[%s]", cre.what());
        return -1;
    } catch (...) {
        WRITE_LOG(UL_LOG_WARNING, "parse ovlexp and set wrong");
        return -1;
    }

    //将信息用json格式打印
    try {
        char json_buf[10240];
        compack::Buffer debug_json_buf(json_buf, sizeof(json_buf));
        compack::JsonFormatter<compack::Buffer> formatter(true);
        std::stringstream stream;

        p_ovlexp->save(&debug_json_buf);
        formatter.format(debug_json_buf, &stream);
        WRITE_LOG(UL_LOG_DEBUG, "[ovlexp json]:%s", stream.str().c_str());
    } catch (const bsl::Exception& cre) {
        WRITE_LOG(UL_LOG_WARNING, "json formatter output ovlexp failed. except:%s", cre.what());
    } catch (...) {
        WRITE_LOG(UL_LOG_WARNING, "json formatter output ovlexp failed.");
    }

    return 0;
}

int init()
{
    if (g_conf.init() < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't init g_conf buffer");
        return -1;
    }

    g_conf.pconf = ul_initconf(1000);
    if (g_conf.pconf == NULL) {
        WRITE_LOG(UL_LOG_WARNING, "Can't init ul_conf object. ");
        return -1;
    }

    int err = 0;
    if ((err = (ul_readconf_no_dir(g_conf.conf_name, g_conf.pconf))) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't open conffile: [%s]", g_conf.conf_name);
        return -1;
    }

    // log
    get_conf_str(g_conf.pconf, "LOG_PATH", g_conf.log_path, DEFAULT_LOGPATH);
    get_conf_str(g_conf.pconf, "LOG_NAME", g_conf.log_name, DEFAULT_LOGNAME);
    get_conf_int(g_conf.pconf, "LOG_LEVEL", &(g_conf.log_stat.events), DEFAULT_LOGLEVEL);
    get_conf_int(g_conf.pconf, "LOG_SIZE", &(g_conf.log_size), DEFAULT_LOGSIZE);
    g_conf.log_stat.spec = 0;
    g_conf.log_stat.to_syslog = 0;
    err = OPEN_LOG(g_conf.log_path, g_conf.log_name, &(g_conf.log_stat), g_conf.log_size);
    if (err < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't open log. %s/%s", g_conf.log_path, g_conf.log_name);
        return -1;
    }

    // query reader
    get_conf_int(g_conf.pconf, "QUERY_SPEED", &(g_conf.query_speed), DFT_QUERY_SPEED);
    g_conf.reader.init(stdin, g_conf.query_speed);

    // bidinfo
    if (g_conf.summery_file[0] != '\0') {
        if ((g_conf.fp_summery = fopen(g_conf.summery_file, "w")) == NULL) {
            WRITE_LOG(UL_LOG_FATAL, "Can't open summery_file. file=%s", g_conf.summery_file);
            return -1;
        }
    } else {
        g_conf.fp_summery = NULL;
    }

    // connection
    if (g_conf.conn_ip[0] == '\0')
    { get_conf_str(g_conf.pconf, "CONN_IP", g_conf.conn_ip, DFT_CONN_IP); }
    if (g_conf.conn_port == 0)
    { get_conf_int(g_conf.pconf, "CONN_PORT", &g_conf.conn_port, DFT_CONN_PORT); }
    get_conf_int(g_conf.pconf, "READ_TIMEOUT", &g_conf.read_timeout, DFT_READ_TMOUT);
    get_conf_int(g_conf.pconf, "WRITE_TIMEOUT", &g_conf.write_timeout, DFT_WRITE_TMOUT);
    get_conf_int(g_conf.pconf, "CONN_TIMEOUT", &g_conf.conn_timeout, DFT_CONN_TMOUT);

    // thread_num
    get_conf_int(g_conf.pconf, "THREAD_NUM", &g_conf.thread_num, DFT_THREAD_NUM);

    // max connection times
    get_conf_int(g_conf.pconf, "MAX_TEST_TIMES", &g_conf.max_test_times, 512);
    get_conf_str(g_conf.pconf, "TEST_QUERY", g_conf.test_query, "mp3");

    // router_req
    get_conf_int(g_conf.pconf, "ROUTER_REQ", &(g_conf.router_req), 0);
    get_conf_str(g_conf.pconf, "ROUTER_TAG", g_conf.router_tag, 0);
    get_conf_float(g_conf.pconf, "epvq", &(g_conf.epvq), 1.0);
    get_conf_float(g_conf.pconf, "wepvq", &(g_conf.wepvq), 1.0);
    get_conf_int(g_conf.pconf, "epvq_level", &(g_conf.epvq_level), -1);
    get_conf_int(g_conf.pconf, "elastic_id", &(g_conf.elastic_id), 0);
    get_conf_int(g_conf.pconf, "elastic_ignore_downstream", &(g_conf.elastic_ignore_downstream), 0);
    get_conf_int(g_conf.pconf, "elastic_timeout", &(g_conf.elastic_timeout), 0);

    // router mirror flow
    int router_mirror_flow = 0;
    get_conf_int(g_conf.pconf, "IS_ROUTER_MIRROR_FLOW",
            &router_mirror_flow, 0);
    g_conf.is_router_mirror_flow = (bool)(router_mirror_flow);

    // open_debug_log
    int open_debug_log = 0;
    if (!g_conf.open_debug_log){
        get_conf_int(g_conf.pconf, "OPEN_DEBUG_LOG",
               &open_debug_log, 0);
        g_conf.open_debug_log = (bool)(open_debug_log);
    }

    get_conf_uint(g_conf.pconf, "ROUTER_MIRROR_ORI_S1",
            &(g_conf.router_mirror_ori_s1), 15);

    get_conf_uint(g_conf.pconf, "ROUTER_MIRROR_ORI_S2",
            &(g_conf.router_mirror_ori_s2), 12);
    get_conf_uint(g_conf.pconf, "FLOW_ATTR",
            &(g_conf.flow_attr), 0);

    //default version level
    get_conf_int(g_conf.pconf, "DEFAULT_VERSION_LEVEL_SWITCH", &(g_conf.default_version_level), 0);
    get_conf_int(g_conf.pconf, "DEFAULT_VERSION", &(g_conf.default_version), 0);
    get_conf_int(g_conf.pconf, "DEFAULT_LEVEL", &(g_conf.default_level), 0);

    // 设置默认的请求类型
    get_conf_int(g_conf.pconf, "DEFAULT_IDL_REQ", &(g_conf.default_idl_req), 1);
    // 默认C,且没配-a时，类型为C
    if (0 == g_conf.default_idl_req && (true == g_conf.is_idl_req)) {
        g_conf.is_idl_req = false;
    }

    // daemon mode
    get_conf_str(g_conf.pconf, "PROGRAM_STARTED_SYMBOL", g_conf.program_started_symbol,
            DFT_PROGRAM_STARTED_SYMBOL);
    get_conf_str(g_conf.pconf, "DAEMON_WAITING_SYMBOL", g_conf.daemon_waiting_symbol,
            DFT_DAEMON_WAITING_SYMBOL);

    // debug dump file
    if (g_conf.debug_dump_file[0] == '\0') {
        get_conf_str(g_conf.pconf, "DEBUG_DUMP_FILE", g_conf.debug_dump_file, DFT_DEBUG_DUMP_FILE);
    }

    // is_detect_req
    get_conf_int(g_conf.pconf, "IS_DETECT_REQ", &g_conf.is_detect_req, 0);

    // is_idl_req
    /*    int is_idl_req = 0;
        get_conf_int(g_conf.pconf, "IS_IDL_REQ", &is_idl_req, 1);
        g_conf.is_idl_req = is_idl_req; */

    // request info
    if (load_request_conf(g_conf.pconf) < 0) {
        WRITE_LOG(UL_LOG_FATAL, "Init failed. ");
        return -1;
    }

    // apres field
    if (ul_getconfint(g_conf.pconf, "field_num", &g_conf.field_num) < 1) {
        g_conf.field_num = 0;
        WRITE_LOG(UL_LOG_WARNING, "Can't find field_num conf_item. default 0");
    }
    if (g_conf.field_num > MAX_FIELD_NUM) {
        g_conf.field_num = MAX_FIELD_NUM;
    }
    char conf_key[PATH_SIZE];
    for (int i = 0; i < g_conf.field_num; i++) {
        snprintf(conf_key, PATH_SIZE, "field_name_%d", i);
        if (ul_getconfnstr(g_conf.pconf, conf_key, g_conf.field_name[i],
                sizeof(g_conf.field_name[i])) < 1) {
            WRITE_LOG(UL_LOG_FATAL, "Can't find %s conf_item. default 0", conf_key);
            return -1;
        }
        snprintf(conf_key, PATH_SIZE, "field_slot_%d", i);
        if (ul_getconfint(g_conf.pconf, conf_key, &g_conf.field_slot[i]) < 1) {
            WRITE_LOG(UL_LOG_FATAL, "Can't find %s conf_item. default 0", conf_key);
            return -1;
        }
    }
    for (int i = 0; i < g_conf.src_num; i++) {
        g_res_summery[i].field_num = g_conf.field_num;
        g_res_summery[i].apres_field_p = (apres_field_t*)malloc(sizeof(apres_field_t) * g_conf.field_num);
        if (NULL == g_res_summery[i].apres_field_p) {
            WRITE_LOG(UL_LOG_FATAL, "Can't malloc memory");
            return -1;
        }
        for (int j = 0; j < g_conf.field_num; j++) {
            g_res_summery[i].apres_field_p[j].field_name = g_conf.field_name[j];
            g_res_summery[i].apres_field_p[j].field_slot = g_conf.field_slot[j];
            g_res_summery[i].apres_field_p[j].field_sum_value_rk1 = 0;
            g_res_summery[i].apres_field_p[j].field_sum_value_rk2 = 0;
            g_res_summery[i].apres_field_p[j].field_sum_value_rk3 = 0;
            g_res_summery[i].apres_field_p[j].field_sum_value_rk123 = 0;
            g_res_summery[i].apres_field_p[j].field_sum_value_all = 0;
        }
    }

    // random
    srand((uint32_t)time(NULL));

    // 初始化命令行相关参数 (debug version&level, filter),进程中初始化，线程中构造请求时填充

    // 分层路径
    if (g_conf.is_lvl_path == 1) {
        for (int i = 0; i < MODULE_NUM; i++) {
            g_lvl_exp_path[i][0] = '\0';
        }

        rt_parse_str_list(&g_lvl_exp_path[0][0], MODULE_NUM, PATH_SIZE, g_conf.lvl_exp_path_str, ',');
    }


    //debug的req_version,level
    if (g_conf.is_debug_req == 1) {
        int ret = 0;
        ret = rt_parse_int_list(g_debug_info, 2, g_conf.debug_req_info, ',');
        if (ret != 2) {
            WRITE_LOG(UL_LOG_WARNING, "parse command debug request info failed,msg:%s", g_conf.debug_req_info);
            return -1;
        }
        if (g_debug_info[0] < 0 || g_debug_info[1] < 0) {
            WRITE_LOG(UL_LOG_WARNING, "parse command debug request is negative, msg:%s", g_conf.debug_req_info);
            return -1;
        }
        if (g_conf.default_version_level == 1) {
            g_debug_info[0] = g_conf.default_version;
            g_debug_info[1] = g_conf.default_level;
        }
    }

    //debug的filter
    if (g_conf.is_debug_req == 1) {
        g_filter_num = 0;
        int ret = 0;
        char filterinfos[DEBUG_FILTER_COND_COUNT][LINE_SIZE];
        ret = rt_parse_str_list(&filterinfos[0][0], DEBUG_FILTER_COND_COUNT, LINE_SIZE,
                g_conf.debug_filter_str, ',');
        for (int i = 0; i < ret && i < DEBUG_FILTER_COND_COUNT; i++) {
            if (rt_parse_uint64_list(g_filter_info[i], 2, filterinfos[i], ':') != 2) {
                WRITE_LOG(UL_LOG_WARNING, "parse filter info failed, info:%s", filterinfos[i]);
                return -1;
            }
            g_filter_num++;
        }
    }

    //debug的模块选择信息
    if (g_conf.is_debug_req == 1) {
        char* ptr = strtok(g_conf.debug_modules_str, ",");
        while (ptr != NULL) {
            g_debug_module_selections.push_back(string(ptr));
            ptr = strtok(NULL, ",");
        }
    }

    //全流量分层实验信息
    if (g_conf.is_ovlexp_req == true) {
        if (g_conf.ovlexp_str_info[0] == '\0') {
            WRITE_LOG(UL_LOG_WARNING, "set ovlexp but str is empty");		//未设置ovlexp的str info
            g_conf.is_ovlexp_req = false;
        } else if (parse_ovlexp_info() < 0) {
            //解析实验信息，填入ovlexp_info
            WRITE_LOG(UL_LOG_WARNING, "parse ovlexp info failed, str:%s", g_conf.ovlexp_str_info);
            return -1;
        }
    }

    return 0;
}

int uninit()
{
    if (NULL != g_conf.pconf) {
        ul_freeconf(g_conf.pconf);
        g_conf.pconf = NULL;
    }

    if (g_conf.fp_summery != NULL) {
        g_conn_summery.output(g_conf.fp_summery);

        for (int i = 0; i < g_conf.src_num; i++) {
            g_res_summery[i].output(g_conf.fp_summery);
        }

        fclose(g_conf.fp_summery);
    }

    ul_closelog(0);

    return 0;
}

int set_us_trigger_urls(const char* urls_str, thr_arg* arg) {
    if (urls_str == NULL || arg == NULL) {
        return -1;
    }

    char urls_str_buf[MAX_US_RES_NUM * UI_URL_LENGTH] = {'\0'};
    snprintf(urls_str_buf, sizeof(urls_str_buf), "%s", urls_str);
    char* sep = ";";
    char* url = NULL;
    char* save_point = NULL;
    uint32_t url_count = 0;
    url = strtok_r(urls_str_buf, sep, &save_point);
    while (url != NULL) {
        if (url_count == MAX_US_RES_NUM) {
            break;
        }
        snprintf(arg->default_target_url[url_count], UI_URL_LENGTH, "%s", url);
        WRITE_LOG(UL_LOG_DEBUG, "get one target_url: %s", arg->default_target_url[url_count]);
        url = strtok_r(NULL, sep, &save_point);
        url_count++;
    }
    arg->default_target_url_size = url_count;

    return 0;
}

int make_request(char* line, thr_arg* arg)
{
    im_req_h& req_head = arg->req_header;

    char* parse_pos = line;
    char* reading_pos = line;

    // header
    // 1. default
    req_head.ui_req.magic = htonl(VERSION_MAGIC_INT);
    req_head.ui_req.version = ASP_BS_REQ_NEW_VERSION;
    req_head.ui_req.screen_length = DEFAULT_REQ_SCREEN_LEN;
    req_head.ui_req.screen_width = DEFAULT_REQ_SCREEN_WIDTH;
    req_head.ui_req.page_width = DEFAULT_REQ_PAGE_WIDTH;
    req_head.ui_req.page_height = DEFAULT_REQ_PAGE_LEN;

    req_head.ui_req.print_len = 0;
    req_head.ui_req.print_offset = MAX_U_INT_32;
    req_head.ui_req.url_len = 0;
    req_head.ui_req.url_offset = MAX_U_INT_32;
    req_head.ui_req.refer_len = 0;
    req_head.ui_req.refer_offset = MAX_U_INT_32;

    uint32_t& cur_print_offset = arg->print_len;
    cur_print_offset = 0;

    // query
    reading_pos = get_token(parse_pos, '\t');
    //for outside flow like 58, the query can be empty.
    if (reading_pos == NULL) {
        return -1;
    }

    ctrstat_decode(arg->query, IM_IF_QUERY_LEN, reading_pos);
    snprintf(req_head.ui_req.query, IM_IF_QUERY_LEN, "%s", arg->query);

    // ext_query
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果获取不到则取ext_query为空串
        arg->extend_query[0] = '\0';
    } else {
        ctrstat_decode(arg->extend_query, IM_IF_QUERY_LEN, reading_pos);
    }
    snprintf(req_head.ui_req.extend_query, IM_IF_QUERY_LEN, "%s", arg->extend_query);

    // req_ip
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置ip，则用默认的ip
        struct in_addr in;
        WRITE_LOG(UL_LOG_NOTICE, "g_conf.local_ip = %s", g_conf.local_ip);
        inet_aton(g_conf.local_ip, &in);
        //req_head.ui_req.ip = in.s_addr;
        req_head.ui_req.ip = strlen(g_conf.local_ip) ? in.s_addr : 0; // 如果没有设置ip，则设置ip为0;
    } else {
        struct in_addr in;
        inet_aton(reading_pos, &in);
        req_head.ui_req.ip = in.s_addr;
    }
    

    // page_no
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置page_no，则用默认的page_no
        req_head.ui_req.page_no = g_conf.page_no;
    } else {
        req_head.ui_req.page_no = atoi(reading_pos);
    }

    // template_name
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置page_no，则用默认的page_no
        snprintf(req_head.ui_req.ui_template_name, 32, "%s", g_conf.ui_template_name);
    } else {
        snprintf(req_head.ui_req.ui_template_name, 32, "%s", reading_pos);
    }

    // pre_ad_num
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置pre_ad_num，则用默认的pre_ad_num
        req_head.ui_req.pre_ad_num_d = g_conf.pre_ad_num;
    } else {
        req_head.ui_req.pre_ad_num_d = atoi(reading_pos);
    }

    // is_inner
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置page_no，则用默认的page_no
        req_head.ui_req.flag.internal = g_conf.is_inner;
    } else {
        req_head.ui_req.flag.internal = atoi(reading_pos);
    }

    // qid
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置qid，则用默认的qid
        // 默认qid为0
        req_head.qid[0] = 0;
        req_head.qid[1] = rand();
    } else {
        unsigned long long log_qid = strtoull(reading_pos, NULL, 16);
        req_head.qid[0] = (unsigned int)(log_qid >> 32);
        req_head.qid[1] = (unsigned int)(log_qid & 0x00000000ffffffff);
    }

    if (g_conf.search_id[0] != '\0' && g_conf.search_id[0] != '0') {
        WRITE_LOG(UL_LOG_DEBUG, "cmd opt -q: %s", g_conf.search_id);
        unsigned long long log_qid = strtoull(g_conf.search_id, NULL, 10);
        req_head.qid[0] = (unsigned int)(log_qid >> 32);
        req_head.qid[1] = (unsigned int)(log_qid & 0x00000000ffffffff);
    }

    // bdid
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置baiduid，则用默认的baiduid
        snprintf(req_head.ui_req.baidu_id, BAIDU_ID_LEN, "%s", g_conf.baidu_id);
    } else {
        snprintf(req_head.ui_req.baidu_id, BAIDU_ID_LEN, "%s", reading_pos);
    }

    // src_num  10
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置src_num，则用默认的src_num
        req_head.ui_req.src_num = g_conf.src_num;
    } else {
        req_head.ui_req.src_num = atoi(reading_pos);
    }

    // pid
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置pid，则用默认的pid
        req_head.ui_req.province = g_conf.pid;
    } else {
        req_head.ui_req.province = atoi(reading_pos);
    }

    // cid
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置cid，则用默认的cid
        req_head.ui_req.city = g_conf.cid;
    } else {
        req_head.ui_req.city = atoi(reading_pos);
    }

    // eid
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置eid,则用默认的eid
        req_head.ui_exper_size = 0;
    } else {
        req_head.ui_exper_size
            = rt_parse_int_list((int*)req_head.ui_exper_id, MAX_EID_NUM, reading_pos, '_');
    }

    // mid
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置mid,则用默认的mid
        req_head.ps_new_ad_mid = 0; /**<默认的mid为0>*/
    } else {
        req_head.ps_new_ad_mid = atoi(reading_pos);
    }

    //flow_tag ，将flow_tag信息提前到src之前 15
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置flow_tag,则用默认的flow_tag
        snprintf(req_head.flow_tag, sizeof(req_head.flow_tag), "%s", g_conf.flow_tag);
    } else {
        snprintf(req_head.flow_tag, sizeof(req_head.flow_tag), "%s", reading_pos);
    }

    //pluto url 16
    reading_pos = get_token(parse_pos, '\t');
    WRITE_LOG(UL_LOG_DEBUG, "get us trigger urls stdin input: %s", reading_pos);
    if (reading_pos != NULL && reading_pos[0] != '\0') {
        set_us_trigger_urls(reading_pos, arg);
    }

    // query_source  17
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置qry_src，则用默认的
        req_head.ui_req.query_source = g_conf.query_source;
    } else {
        req_head.ui_req.query_source = atoi(reading_pos);
    }


    // passport 18
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置qry_src，则用默认的
    } else {
        g_conf.passport = atoi(reading_pos);
    }

    // 请求级别print字段
    char* req_print = arg->print + cur_print_offset;
    if (g_conf.req_print[0] != '\0') {
        snprintf(req_print, ASP_WISE_PRINT_LEN, "%s", g_conf.req_print);
        req_head.ui_req.print_offset = cur_print_offset;
        cur_print_offset += strlen(g_conf.req_print) + 1;
    }
    // 请求级别refer字段
    char* refer = arg->print + cur_print_offset;
    if (g_conf.refer[0] != '\0') {
        snprintf(refer, REFER_LENGTH, "%s", g_conf.refer);
        req_head.ui_req.refer_offset = cur_print_offset;
        req_head.ui_req.refer_len = strlen(g_conf.refer);
        cur_print_offset += strlen(g_conf.refer) + 1;
    }

    char* ui_url = arg->print + cur_print_offset;
    if (g_conf.ui_url[0] != '\0') {
        snprintf(ui_url, UI_URL_LENGTH, "%s", g_conf.ui_url);
        req_head.ui_req.url_offset = cur_print_offset;
        req_head.ui_req.url_len = strlen(g_conf.ui_url);
        cur_print_offset += strlen(g_conf.ui_url) + 1;
    }

    // src_content
    for (int i = 0; i < req_head.ui_req.src_num; i++) {
        im_req_t& req_src = arg->req_src_item[i];

        // srcid
        reading_pos = get_token(parse_pos, '\t');
        if (reading_pos == NULL || reading_pos[0] == '\0') {
            req_src.id = g_conf.src_id[i];
        } else {
            req_src.id = atoi(reading_pos);
        }

        // req_num
        reading_pos = get_token(parse_pos, '\t');
        if (reading_pos == NULL || reading_pos[0] == '\0') {
            req_src.req_num = g_conf.req_num[i];
        } else {
            req_src.req_num = atoi(reading_pos);
        }

        // charge_name
        reading_pos = get_token(parse_pos, '\t');
        if (reading_pos == NULL || reading_pos[0] == '\0') {
            snprintf(req_src.charge_name, CHARGE_NAME_LEN, "%s", g_conf.charge_name[i]);
        } else {
            snprintf(req_src.charge_name, CHARGE_NAME_LEN, "%s", reading_pos);
        }

        // place_id
        reading_pos = get_token(parse_pos, '\t');
        if (reading_pos == NULL || reading_pos[0] == '\0') {
            snprintf(arg->place_id[i], PLACEID_LEN, "%s", g_conf.place_id[i]);
        } else {
            snprintf(arg->place_id[i], PLACEID_LEN, "%s", reading_pos);
        }

        // ad_offset
        reading_pos = get_token(parse_pos, '\t');
        if (reading_pos == NULL || reading_pos[0] == '\0') {
            req_src.ad_offset = g_conf.ad_offset[i];
        } else {
            req_src.ad_offset = atoi(reading_pos);
        }

        // need_region
        reading_pos = get_token(parse_pos, '\t');
        if (reading_pos == NULL || reading_pos[0] == '\0') {
            req_src.flag.region_match = (g_conf.need_region[i] > 0 ? 1 : 0);
        } else {
            req_src.flag.region_match = atoi(reading_pos) > 0 ? 1 : 0;
        }

        // need_flush
        reading_pos = get_token(parse_pos, '\t');
        if (reading_pos == NULL || reading_pos[0] == '\0') {
            req_src.flag.noneed_im_flush = (g_conf.need_flush[i] > 0 ? 1 : 0);
        } else {
            req_src.flag.noneed_im_flush = atoi(reading_pos) > 0 ? 1 : 0;
        }

        // lastshow_num
        reading_pos = get_token(parse_pos, '\t');
        if (reading_pos == NULL || reading_pos[0] == '\0') {
            req_src.pre_ad_num.im_ad_num = (g_conf.lastshow_num[i] > 0 ? 1 : 0);
        } else {
            req_src.pre_ad_num.im_ad_num = atoi(reading_pos) > 0 ? 1 : 0;
        }

        // title_len
        reading_pos = get_token(parse_pos, '\t');
        if (reading_pos == NULL || reading_pos[0] == '\0') {
            req_src.title_length = g_conf.title_len[i];
        } else {
            req_src.title_length = atoi(reading_pos);
        }

        // desc1_len
        reading_pos = get_token(parse_pos, '\t');
        if (reading_pos == NULL || reading_pos[0] == '\0') {
            req_src.desc_length = g_conf.desc1_len[i];
        } else {
            req_src.desc_length = atoi(reading_pos);
        }

        // desc2_len
        reading_pos = get_token(parse_pos, '\t');
        if (reading_pos == NULL || reading_pos[0] == '\0') {
            req_src.desc2_length = g_conf.desc2_len[i];
        } else {
            req_src.desc2_length = atoi(reading_pos);
        }

        // default
        req_src.flag.online_eval = 0;
        req_src.material_type.text_block = 1;
        req_src.reserved[0] = 0;
        req_src.user_def[0] = 0;
        req_src.flag.im = (req_head.ui_req.page_no == 0 ? 1 : 0) ;

        char* src_print = arg->print + cur_print_offset;
        if (g_conf.src_print[i][0] != '\0') {
            snprintf(src_print, ASP_WISE_PRINT_LEN, "%s", g_conf.src_print[i]);
            req_src.print_offset = cur_print_offset;
            cur_print_offset += strlen(src_print) + 1;
        } else {
            req_src.print_offset = MAX_U_INT_32;
        }
    }

    // 最后设置print字段长度
    req_head.ui_req.print_len = cur_print_offset;

    // asp_set_strategy_flag(&(req_head.ui_req));

    //retry_num  18
    reading_pos = get_token(parse_pos, '\t');
    if (reading_pos == NULL || reading_pos[0] == '\0') {
        // 如果没有设置retry_num，则用默认的
        req_head.ui_req.retry_num = g_conf.retry_num;
    } else {
        req_head.ui_req.retry_num = atoi(reading_pos);
    }

    // SET LVLEXP_INFO
    if (g_conf.is_lvl_path == 1) {
        //从全局的g_lvl_exp_path中填充期望路径
        try {
            if (g_conf.is_detect_req) {
                arg->lvlexp_info->set_cmd(CMD_TALK_DETECT);
            } else {
                arg->lvlexp_info->set_cmd(CMD_TALK_ON_ROUTES);
            }
            arg->lvlexp_info->set_status(STATUS_COMM_TALK_INIT);
            for (int i = 0; i < MODULE_NUM; i++) {
                control_header::route_t* p_route = arg->lvlexp_info->m_routes(i);
                p_route->clear();
                p_route->set_communication_name(g_communication_name[i]);
                p_route->set_status(STATUS_COMM_TALK_INIT);
                if (g_lvl_exp_path[i][0] == '\0') {
                    // if not specific, not set expect router_path
                    continue;
                }
                p_route->set_expect_route_path(g_lvl_exp_path[i]);
                p_route->set_actual_route_path("");
            }
        } catch (bsl::Exception& cre) {
            WRITE_LOG(UL_LOG_WARNING, "lvl idl save failed, what:%s", cre.what());
            return -1;
        } catch (...) {
            WRITE_LOG(UL_LOG_WARNING, "lvl idl save ERROR");
            return -1;
        }
    }

    // TRACE
    asp_req_t* p_asp_req = &(req_head.ui_req);
    WRITE_LOG(UL_LOG_TRACE, "[asp_head] page_no[%d] pre_ad_num[%d] src_num[%d] ip[%u] "
            "query[%s] extend_query[%s] baidu_id[%s]",
            p_asp_req->page_no, p_asp_req->pre_ad_num_d, p_asp_req->src_num, p_asp_req->ip,
            p_asp_req->query, p_asp_req->extend_query, p_asp_req->baidu_id);


    for (int turn = 0; turn < p_asp_req->src_num; ++turn) {
        asp_src_t* p_asp_src = &(arg->req_src_item[turn]);

        // debug info
        WRITE_LOG(UL_LOG_TRACE,
                "[asp_src:%d] src_id[%d] ad_offset[%d] im_flag[%d] need_rgn[%d] charge_name[%s] "
                "req_num[%d] title_len[%d] sf_desc_len[%d] fc_desc_len[%d]",
                turn,
                p_asp_src->id, p_asp_src->ad_offset, p_asp_src->flag.im, p_asp_src->flag.region_match,
                p_asp_src->charge_name, p_asp_src->req_num,
                p_asp_src->title_length, p_asp_src->desc_length, p_asp_src->desc2_length);
    }

    return 0;
}

//对于debug请求，采用idl形式发送请求
int send_request_idl(int fd, thr_arg* arg)
{
    int pack_idl_buf_size = LINE_SIZE * 10;
    char buff[pack_idl_buf_size];        //imas_tester的buf采用的LINE_SIZE(1024)太小了，加上分层和debug的idl，就会导致buf不够了

    im_req_h& req_head = arg->req_header;
    feedas_feed::asp_req_t* idl_req = arg->idl_asp_req;

    try {

        //填写asp级别的请求

        //填写上层ui级别传递的请求
        idl_req->m_from_upper_ui()->set_version(req_head.ui_req.version);
        //idl_req->m_from_upper_ui()->set_magic(req_head.ui_req.magic);
        idl_req->m_from_upper_ui()->set_nova_title(g_conf.nova_title);
        idl_req->m_from_upper_ui()->set_query(req_head.ui_req.query);
        idl_req->m_from_upper_ui()->set_extend_query(req_head.ui_req.extend_query);
        idl_req->m_from_upper_ui()->set_ip(req_head.ui_req.ip);
        // ipv6 
        WRITE_LOG(UL_LOG_NOTICE, "req_head.ui_req.ip = %u", req_head.ui_req.ip);
        if (req_head.ui_req.ip == 0) {
            //只在ipv4为0的情况下设置ipv6
            uint8_t buf[16] = {0}; //define asp_if.idl
            WRITE_LOG(UL_LOG_NOTICE, "g_conf.user_ip_v6 = %s", g_conf.user_ip_v6);
            int iret =  inet_pton(AF_INET6, g_conf.user_ip_v6, buf);
            if (iret == 0) {
                WRITE_LOG(UL_LOG_FATAL, "ipv6:%s not in presentation format", g_conf.user_ip_v6);
            }
            if (iret < 0) {
                WRITE_LOG(UL_LOG_FATAL, "the af does not contain a valid address family");
            }
            if (iret > 0) {
                ::idl::vector<uint8_t>* v6_item = idl_req->m_from_upper_ui()->mutable_ipv6();
                if (v6_item == NULL) {
                    WRITE_LOG(UL_LOG_FATAL, "v6_item is null");
                    return -1;
                }
                bsl::string debug_str;
                for (uint32_t idx = 0; idx < 16; idx++) {
                    v6_item->push_back(buf[idx]);
                    debug_str.appendf("%u.", idl_req->m_from_upper_ui()->ipv6(idx));
                }
                // 从前往后16个uint8数字,以英文句号分割
                WRITE_LOG(UL_LOG_WARNING, "ipv6 in network byte order:%s", debug_str.c_str());
            }
        }
        //idl_req->m_from_upper_ui()->set_src_num(req_head.ui_req.src_num);
        idl_req->m_from_upper_ui()->set_page_no(req_head.ui_req.page_no);
        idl_req->m_from_upper_ui()->set_baidu_id(req_head.ui_req.baidu_id);
        idl_req->m_from_upper_ui()->set_sid_list(g_conf.sid_list);

        idl_req->m_from_upper_ui()->set_asyn_ads_pre_ppim_ads(g_conf.asyn_ads_pre_ppim_ads);
        idl_req->m_from_upper_ui()->set_asyn_ads_pre_im_ads(g_conf.asyn_ads_pre_im_ads);
        idl_req->m_from_upper_ui()->set_asyn_ads_ftitle(g_conf.asyn_ads_ftitle);
        idl_req->m_from_upper_ui()->set_asyn_ads_ftime(g_conf.asyn_ads_ftime);
        idl_req->m_from_upper_ui()->set_shown_info(g_conf.shown_info);
        idl_req->m_from_upper_ui()->set_url("", 0);   //debug构造的默认请求没有print字段
        idl_req->m_from_upper_ui()->set_refer("", 0);   //同上
        idl_req->m_from_upper_ui()->set_channel_id("", 0);   //同上
        idl_req->m_from_upper_ui()->set_s1(req_head.qid[0]);
        idl_req->m_from_upper_ui()->set_s2(req_head.qid[1]);
        idl_req->m_from_upper_ui()->set_internal(req_head.ui_req.flag.internal != 0);
        idl_req->m_from_upper_ui()->set_ui_template_name(req_head.ui_req.ui_template_name,
                strlen(req_head.ui_req.ui_template_name));
        //idl_req->m_from_upper_ui()->set_pre_ad_num_d(req_head.ui_req.pre_ad_num_d);
        //idl_req->m_from_upper_ui()->set_extend_req_print("", 0);
        idl_req->m_from_upper_ui()->set_ud_key("", 0);
        idl_req->m_from_upper_ui()->set_ud_value("", 0);
        idl_req->m_from_upper_ui()->set_query_source(req_head.ui_req.query_source);
        idl_req->m_from_upper_ui()->set_retry_num(req_head.ui_req.retry_num);
        idl_req->m_from_upper_ui()->set_passport_user_id(g_conf.passport);
        idl_req->m_from_upper_ui()->set_platform(g_conf.platform, strlen(g_conf.platform));
        //idl_req->m_from_upper_ui()->set_ui_exper_size(req_head.ui_exper_size);
        idl_req->m_from_upper_ui()->set_is_mode(g_conf.is_mode);
        idl_req->m_from_upper_ui()->set_isbd(g_conf.is_bd);
        idl_req->m_from_upper_ui()->set_pstg(g_conf.is_pstg);
        idl_req->m_from_upper_ui()->set_bes_level(g_conf.bes_level);
        idl_req->m_from_upper_ui()->set_lite_bes_level(g_conf.lite_bes_level);
        idl_req->m_from_upper_ui()->set_trochi_index(g_conf.trochi_index);
        ::idl::vector<uint32_t>* eid_list = idl_req->m_from_upper_ui()->mutable_ui_exper_id_list();
        for (unsigned int i = 0; i < req_head.ui_exper_size; i++) {
            eid_list->push_back(req_head.ui_exper_id[i]);
        }

        for (uint32_t i = 0; i < g_conf.commerce_zhixin_src_info_size; ++i) {
            feedas_feed::_asp_commerce_zhixin_source_t* p_zhixin_source = NULL;
            p_zhixin_source = idl_req->m_commerce_zhixin_list()->push_back();
            if (NULL == p_zhixin_source) {
                return -1;
            }
            p_zhixin_source->set_id(g_conf.commerce_zhixin_src_info[i].id);
            p_zhixin_source->set_pos(g_conf.commerce_zhixin_src_info[i].pos);
        }

        std::string error_str("");
        std::string json_str("");
        char trans_data_pb_buf[MAX_TRANS_DATA_PB_LEN];
        int trans_data_pb_len = 0;
        if (g_conf.general_trans_data[0] != '\0') {
            json_str = g_conf.general_trans_data;
            im::trans_data::GeneralTransData trans_data;
            if (!JsonToProtoMessage(json_str, &trans_data, &error_str)) {
                WRITE_LOG(UL_LOG_WARNING, "JsonToProtoMessage failed, error[%s]",
                        error_str.c_str());
                return -1;
            }

            trans_data_pb_len = trans_data.ByteSize();
            if ((uint32_t)trans_data_pb_len >= MAX_TRANS_DATA_PB_LEN) {
                WRITE_LOG(UL_LOG_WARNING, "trans_data_pb_len[%d] is too long",
                        trans_data_pb_len);
                return -1;
            }

            if (!trans_data.SerializeToArray(trans_data_pb_buf,
                        trans_data_pb_len)) {
                WRITE_LOG(UL_LOG_WARNING, "serialize general_trans_data failed");
                return -1;
            }
            WRITE_LOG(UL_LOG_WARNING, "silver");

        }
        idl_req->m_from_upper_ui()->set_general_trans_data(
                    (void*)trans_data_pb_buf, trans_data_pb_len);

        //填充additional_limit信息
        int addi_limit_pb_len = 0;
        std::string binary_str("");
        if (g_conf.additional_limit[0] != '\0') {
            json_str = g_conf.additional_limit;
            feed::tianlu::AdditionalLimit pb_additional_limit;
            if (!JsonToProtoMessage(json_str, &pb_additional_limit, &error_str)) {
                WRITE_LOG(UL_LOG_WARNING, 
                        "JsonToProtoMessage pb_additional_limit failed, error[%s]",
                        error_str.c_str());
                return -1;
            }
            WRITE_LOG(UL_LOG_WARNING, "pb_additional_limit:%s", 
                    pb_additional_limit.DebugString().c_str());
            addi_limit_pb_len = pb_additional_limit.ByteSize();
            if ((uint32_t)addi_limit_pb_len >= MAX_TRANS_DATA_PB_LEN) {
                WRITE_LOG(UL_LOG_WARNING, "addi_limit_pb_len[%d] is too long",
                        addi_limit_pb_len);
                return -1;
            }
            if (!pb_additional_limit.SerializeToString(&binary_str)) {
                WRITE_LOG(UL_LOG_WARNING, "serialize pb_additional_limit failed");
                return -1;
            }
        }
        idl_req->m_from_upper_ui()->set_additional_limit(binary_str.c_str(), 
                binary_str.size());

        //填充cold_boot_info信息
        int cold_boot_info_pb_len = 0;
        binary_str.clear();
        if (g_conf.cold_boot_info[0] != '\0') {
            json_str = g_conf.cold_boot_info;
            feed::com::ColdBootInfo pb_cold_boot_info;
            if (!JsonToProtoMessage(json_str, &pb_cold_boot_info, &error_str)) {
                WRITE_LOG(UL_LOG_WARNING,
                          "JsonToProtoMessage pb_cold_boot_info failed, error[%s]",
                          error_str.c_str());
                return -1;
            }
            WRITE_LOG(UL_LOG_WARNING, "pb_cold_boot_info:%s",
                      pb_cold_boot_info.DebugString().c_str());
            cold_boot_info_pb_len = pb_cold_boot_info.ByteSize();
            if ((uint32_t)cold_boot_info_pb_len >= MAX_TRANS_DATA_PB_LEN) {
                WRITE_LOG(UL_LOG_WARNING, "cold_boot_info_pb_len[%d] is too long",
                          cold_boot_info_pb_len);
                return -1;
            }
            if (!pb_cold_boot_info.SerializeToString(&binary_str)) {
                WRITE_LOG(UL_LOG_WARNING, "serialize pb_cold_boot_info failed");
                return -1;
            }
        }
        idl_req->m_from_upper_ui()->set_cold_boot_info(binary_str.c_str(),
                 binary_str.size());

        int adx_req_trans_pb_len = 0;
        binary_str.clear();
        if (g_conf.adx_req_trans[0] != '\0') {
            json_str = g_conf.adx_req_trans;
            adx_trans_data::InternalMultiBidRequest adx_trans_req;
            if (!JsonToProtoMessage(json_str, &adx_trans_req, &error_str)) {
                WRITE_LOG(UL_LOG_WARNING,
                          "JsonToProtoMessage adx_trans_req failed, error[%s]",
                          error_str.c_str());
                return -1;
            }
            WRITE_LOG(UL_LOG_WARNING, "adx_trans_req:%s",
                      adx_trans_req.DebugString().c_str());
            adx_req_trans_pb_len = adx_trans_req.ByteSize();
            if ((uint32_t)adx_req_trans_pb_len >= MAX_TRANS_DATA_PB_LEN) {
                WRITE_LOG(UL_LOG_WARNING, "adx_trans_req_pb_len[%d] is too long",
                          adx_req_trans_pb_len);
                return -1;
            }
            if (!adx_trans_req.SerializeToString(&binary_str)) {
                WRITE_LOG(UL_LOG_WARNING, "serialize adx_trans_req failed");
                return -1;
            }
        }
        idl_req->m_from_upper_ui()->set_adx_trans_req(binary_str.c_str(),
                 binary_str.size());
        //填充common_filter_trans_data信息
        binary_str.clear();
        if (g_conf.common_filter_trans_data[0] != '\0') {
            json_str = g_conf.common_filter_trans_data;
            feed::tianlu::CommonFilterTransData pb_common_filter_trans_data;
            if (!JsonToProtoMessage(json_str, &pb_common_filter_trans_data, &error_str)) {
                WRITE_LOG(UL_LOG_WARNING, 
                        "JsonToProtoMessage pb_common_filter_trans_data failed, error[%s]",
                        error_str.c_str());
                return -1;
            }
            WRITE_LOG(UL_LOG_WARNING, "pb_common_filter_trans_data[%s]", 
                    pb_common_filter_trans_data.ShortDebugString().c_str());
            if (pb_common_filter_trans_data.ByteSize() >= MAX_TRANS_DATA_PB_LEN) {
                WRITE_LOG(UL_LOG_WARNING, "common_filter_trans_data[%d] is too long",
                        pb_common_filter_trans_data.ByteSize());
                return -1;
            }
            if (!pb_common_filter_trans_data.SerializeToString(&binary_str)) {
                WRITE_LOG(UL_LOG_WARNING, "serialize pb_common_filter_trans_data failed");
                return -1;
            }
        }
        idl_req->m_from_upper_ui()->set_common_filter_trans_data(binary_str.c_str(), 
                binary_str.size());
        
        //填充bes_device_id_list信息
        if (g_conf.bes_device_id_list[0] != '\0') {
            // parse bes_device_id_list json
            rapidjson::Document doc;
            doc.Parse(g_conf.bes_device_id_list);
            WRITE_LOG(UL_LOG_WARNING, "response is [%s]", g_conf.bes_device_id_list);
            if (doc.HasParseError()) {
                WRITE_LOG(UL_LOG_WARNING, "failed to parse bes_device_id_list json '%s'", g_conf.bes_device_id_list);
                return -1;
            }
            if (! doc.IsArray()) {
                WRITE_LOG(UL_LOG_WARNING, "bes_device_id_list json '%s' is not a list.", g_conf.bes_device_id_list);
                return -1;
            }
            for (size_t dev_idx = 0; dev_idx < doc.Size(); ++dev_idx) {
                const rapidjson::Value &sub_device_id_info = doc[dev_idx];
                if (!(sub_device_id_info.IsObject() && sub_device_id_info.HasMember("id") 
                        && sub_device_id_info["id"].IsString())) {
                    WRITE_LOG(UL_LOG_WARNING, "bes_device_id_list[%llu] donot have member id.", dev_idx);
                    continue;
                }
                // feedas_feed::BesDeviceId* device_id_info = feedas_feed::BesDeviceId::create(p_mempool);
                feedas_feed::BesDeviceId* device_id_info = 
                    idl_req->m_from_upper_ui()->m_bes_device_id_list()->push_back();
                const char* id_ptr = sub_device_id_info["id"].GetString();
                size_t id_str_len = strlen(id_ptr);
                device_id_info->set_id(id_ptr, id_str_len);
                if (sub_device_id_info.HasMember("type") && sub_device_id_info["type"].IsInt()) {
                    device_id_info->set_type(sub_device_id_info["type"].GetInt());
                } else {
                    device_id_info->set_type(1); // 默认值：feedas_feed::IDTYPE_DEVICE_ID
                }
                if (sub_device_id_info.HasMember("crypto") && sub_device_id_info["crypto"].IsInt()) {
                    device_id_info->set_crypto(sub_device_id_info["crypto"].GetInt());
                } else {
                    device_id_info->set_crypto(1); // 默认值：feedas_feed::IDCRYPTOTYPE_PLAIN
                }
                if (sub_device_id_info.HasMember("source") && sub_device_id_info["source"].IsInt()) {
                    device_id_info->set_source(sub_device_id_info["source"].GetInt());
                } else {
                    device_id_info->set_source(1); // 默认值：feedas_feed::IDSOURCE_UPSTREAM
                }
                if (sub_device_id_info.HasMember("ori_type") && sub_device_id_info["ori_type"].IsInt()) {
                    device_id_info->set_ori_type(sub_device_id_info["ori_type"].GetInt());
                } else {
                    device_id_info->set_ori_type(2); // 默认值：feedas_feed::IDTYPE_OAID
                }
                // idl_req->m_from_upper_ui()->m_bes_device_id_list()->push_back(device_id_info);
            }
        }

        //填充style_candidates信息
        binary_str.clear();
        if (g_conf.style_candidates[0] != '\0') {
            json_str = g_conf.style_candidates;
            feed::feedas::style_optimization_request::StyleCandidates pb_style_candidates;
            if (!JsonToProtoMessage(json_str, &pb_style_candidates, &error_str)) {
                WRITE_LOG(UL_LOG_WARNING, 
                        "JsonToProtoMessage pb_style_candidates failed, error[%s]",
                        error_str.c_str());
                return -1;
            }
            WRITE_LOG(UL_LOG_WARNING, "pb_style_candidates[%s]", 
                    pb_style_candidates.ShortDebugString().c_str());
            if (pb_style_candidates.ByteSize() >= MAX_TRANS_DATA_PB_LEN) {
                WRITE_LOG(UL_LOG_WARNING, "style_candidates[%d] is too long",
                        pb_style_candidates.ByteSize());
                return -1;
            }
            if (!pb_style_candidates.SerializeToString(&binary_str)) {
                WRITE_LOG(UL_LOG_WARNING, "serialize pb_style_candidates failed");
                return -1;
            }
            WRITE_LOG(UL_LOG_WARNING, "style_candidates silver");
        }
        idl_req->m_from_upper_ui()->set_style_candidates(binary_str.c_str(), 
                binary_str.size());

        if (g_conf.cache_package[0] != '\0') {
            // parse cache_package json
            binary_str.clear();
            rapidjson::Document doc;
            doc.Parse(g_conf.cache_package);
            WRITE_LOG(UL_LOG_WARNING, "response is [%s]", g_conf.cache_package);
            if (doc.HasParseError()) {
                WRITE_LOG(UL_LOG_WARNING, "failed to parse cache_package json '%s'", g_conf.cache_package);
                return -1;
            }
            WRITE_LOG(UL_LOG_WARNING, "response is [%s]", g_conf.cache_package);
            if (! doc.IsArray()) {
                WRITE_LOG(UL_LOG_WARNING, "cache_package json '%s' is not a list.", g_conf.bes_device_id_list);
                return -1;
            }
            WRITE_LOG(UL_LOG_WARNING, "response is [%s]", g_conf.cache_package);
            const rapidjson::Value &cache_package_info = doc[0];
            if (!(cache_package_info.IsObject())) {
                return -1;
            }
            WRITE_LOG(UL_LOG_WARNING, "response is [%s]", g_conf.cache_package);
            feedas_feed::_bes_cache_package* cache_package = 
                    idl_req->m_from_upper_ui()->mutable_cache_package();
            if (cache_package_info.HasMember("req_succ") && cache_package_info["req_succ"].IsInt()) {
                cache_package->set_req_succ(cache_package_info["req_succ"].GetInt());
            } else {
                cache_package->set_req_succ(0); // 默认值：feedas_feed::IDTYPE_DEVICE_ID
            }
            if (cache_package_info.HasMember("multi_tu") && cache_package_info["multi_tu"].IsInt()) {
                cache_package->set_multi_tu(cache_package_info["multi_tu"].GetInt());
            } else {
                cache_package->set_multi_tu(0); // 默认值：feedas_feed::IDTYPE_DEVICE_ID
            }
        }

        //填充asp填充的请求
        idl_req->m_from_asp()->set_province(req_head.ui_req.province);
        idl_req->m_from_asp()->set_city(req_head.ui_req.city);
        idl_req->m_from_asp()->set_pre_ad_num_d(req_head.ui_req.pre_ad_num_d);
        if (req_head.ui_req.print_offset != MAX_U_INT_32) {     //有req_print字段，for wise
            idl_req->m_from_asp()->set_req_print(arg->print + req_head.ui_req.print_offset,
                    req_head.ui_req.print_len);
            WRITE_LOG(UL_LOG_DEBUG, "req_print:%s", idl_req->m_from_asp()->req_print());
        } else {
            idl_req->m_from_asp()->set_req_print("", 0);
        }

        if (req_head.ui_req.refer_offset != MAX_U_INT_32) {     //
            idl_req->m_from_upper_ui()->set_refer(arg->print + req_head.ui_req.refer_offset,
                    req_head.ui_req.refer_len);
            WRITE_LOG(UL_LOG_DEBUG, "refer:%s", idl_req->m_from_upper_ui()->refer());
        } else {
            ;//idl_req->m_from_upper_ui()->set_refer("",0);
        }

        if (req_head.ui_req.url_offset != MAX_U_INT_32) {
            idl_req->m_from_upper_ui()->set_url(arg->print + req_head.ui_req.url_offset,
                    req_head.ui_req.url_len);
            WRITE_LOG(UL_LOG_DEBUG, "ui_url:%s", idl_req->m_from_upper_ui()->url());
        } else {
            ;
        }

        idl_req->m_from_asp()->set_ps_new_ad_mid(req_head.ps_new_ad_mid);    //mid样式，imas不关心
        idl_req->m_from_asp()->set_flow_tag(req_head.flow_tag);

        idl_req->m_from_asp()->set_request_time(g_conf.request_time);
        idl_req->m_from_upper_ui()->set_trade_id(g_conf.trade_id);

        if (g_conf.as_ori_plat[0] != '\0') {
            idl_req->m_from_upper_ui()->set_as_ori_plat(g_conf.as_ori_plat);
        }
        

        // router mirror flow
        idl_req->m_from_asp()->set_router_mirror_flow(g_conf.is_router_mirror_flow);
        idl_req->m_from_asp()->set_router_mirror_ori_s1(g_conf.router_mirror_ori_s1);
        idl_req->m_from_asp()->set_router_mirror_ori_s2(g_conf.router_mirror_ori_s2);
        WRITE_LOG(UL_LOG_DEBUG, "is_mirror_flow[%d] ori_sid[%08x%08x]",
                g_conf.is_router_mirror_flow,
                g_conf.router_mirror_ori_s1,
                g_conf.router_mirror_ori_s2);

        idl_req->m_from_router()->set_flow_attr(g_conf.flow_attr);

        idl_req->m_from_asp()->set_open_debug_log(g_conf.open_debug_log);

        for (unsigned int i = 0; i < g_conf.us_result_size; i ++) {
            feedas_feed::us_result_t* p_us_res = idl_req->m_from_upper_ui()->m_us_result_list()->push_back();
            p_us_res->m_result_show()->set_target_url(g_conf.default_target_url[i]);
            WRITE_LOG(UL_LOG_DEBUG, "set one target_url: %s",
                    p_us_res->m_result_show()->target_url(0));

            if (i < g_conf.us_result_desc_size) {
                p_us_res->m_result_show()->set_desc(g_conf.default_target_desc[i]);
            }
            if (i < g_conf.us_result_title_size) {
                p_us_res->m_result_show()->set_title(g_conf.default_target_title[i]);
            }
            if (i < g_conf.us_result_url_sign_size) {
                uint64_t url_sign = 0;
                if (convert_to_uint64(g_conf.default_url_sign[i], &url_sign) < 0) {
                    url_sign = 0;
                }
                p_us_res->m_result_show()->set_url_sign(url_sign);
            }
            if (i < g_conf.us_result_stdstg_size) {
                uint32_t stdstg = 0;
                if (convert_to_uint32(g_conf.default_stdstg[i], &stdstg) < 0) {
                    stdstg = 0;
                }
                p_us_res->m_result_show()->set_stdstg((int32_t)stdstg);
            }
            //idl_req->m_from_upper_ui()->us_result_list(i).result_show().set_target_url(g_conf.default_target_url); //liangrenpeng pluto url trigger
        }

        // 加上从thr_arg里面解析得到的url , 这个值先在make_request的时候，解析出来。  lizhonghua
        if (arg->default_target_url_size > 0) {
            idl_req->m_from_upper_ui()->clear_us_result_list();
            for (uint32_t i = 0; i < arg->default_target_url_size; i++) {
                feedas_feed::us_result_t* p_us_res =
                    idl_req->m_from_upper_ui()->m_us_result_list()->push_back();
                p_us_res->m_result_show()->set_target_url(arg->default_target_url[i]);
                WRITE_LOG(UL_LOG_DEBUG, "set one target_url: %s",
                        p_us_res->m_result_show()->target_url(0));
            }
        }

        //填充src级别的请求
        for (int i = 0 ; i < req_head.ui_req.src_num ; i++) {
            feedas_feed::asp_src_t* p_curr_list = idl_req->mutable_src_list(i);
            im_req_t& req_src = arg->req_src_item[i];

            //from ui
            p_curr_list->m_from_upper_ui()->set_src_id(req_src.id);
            p_curr_list->m_from_upper_ui()->set_req_num(req_src.req_num);
            p_curr_list->m_from_upper_ui()->set_charge_name(req_src.charge_name);
            p_curr_list->m_from_upper_ui()->set_place_id(arg->place_id[i]);
            //p_curr_list->m_from_upper_ui()->set_ad_offset(req_src.ad_offset);
            p_curr_list->m_from_upper_ui()->set_noneed_im_flush(req_src.flag.noneed_im_flush != 0);

            //from strategy
            p_curr_list->m_from_strategy()->set_row_num(0);    //for test, need modify
            p_curr_list->m_from_strategy()->set_col_num(0); //
            p_curr_list->m_from_strategy()->set_template_name("", 0);

            //from template
            p_curr_list->m_from_template()->set_title_length(req_src.title_length);
            p_curr_list->m_from_template()->set_desc_length(req_src.desc_length);
            p_curr_list->m_from_template()->set_desc2_length(req_src.desc2_length);

            //from asp
            //有数据源的print, for wise
            if (req_src.print_offset != MAX_U_INT_32) {
                p_curr_list->m_from_asp()->set_src_print(arg->print + req_src.print_offset);
                WRITE_LOG(UL_LOG_DEBUG, "src %d src_print %s", req_src.id, p_curr_list->m_from_asp()->src_print());
            } else {
                p_curr_list->m_from_asp()->set_src_print("", 0);
            }
            p_curr_list->m_from_asp()->set_pre_ad_num(req_src.pre_ad_num.im_ad_num != 0);
            p_curr_list->m_from_asp()->set_region_match(req_src.flag.region_match);

        }

        //填充router的请求
        idl_req->m_from_router()->set_router_tag(g_conf.router_tag);
        idl_req->m_from_router()->set_epvq(g_conf.epvq);
        idl_req->m_from_router()->set_wepvq(g_conf.wepvq);
        idl_req->m_from_router()->set_epvq_level(g_conf.epvq_level);
        idl_req->m_from_router()->set_elastic_id(g_conf.elastic_id);
        idl_req->m_from_router()->set_elastic_ignore_downstream(g_conf.elastic_ignore_downstream);
        idl_req->m_from_router()->set_elastic_timeout(g_conf.elastic_timeout);

        idl_req->m_from_asp()->m_tianlu_ignore_info()->set_ignore_uas(g_conf.ignore_uas);
        idl_req->m_from_asp()->m_tianlu_ignore_info()->set_ignore_upin(g_conf.ignore_upin);
        idl_req->m_from_asp()->m_tianlu_ignore_info()->set_ignore_ums(g_conf.ignore_ums);
        idl_req->m_from_asp()->m_tianlu_ignore_info()->set_ignore_kaiwu(g_conf.ignore_kaiwu);
        idl_req->m_from_asp()->set_budget_bucket_id(g_conf.budget_bucket_id);
        idl_req->m_from_asp()->set_mri_trace_tag(g_conf.mri_trace_tag);

        idl_req->m_from_asp()->m_dmp_info()->set_edu(g_conf.adx_edu);
        ::idl::vector<uint64_t>* ei_query_item = idl_req->m_from_asp()->m_dmp_info()->mutable_ei_query();
        for (int i = 0; i < g_conf.adx_ei_query_num; i++) {
            ei_query_item->push_back(g_conf.adx_ei_query[i]);
        }
        ::idl::vector<feedas_feed::raw_data_info_t>* raw_data_list = idl_req->m_from_asp()->mutable_raw_data_list();
        for (int i = 0; i < g_conf.raw_data_list_num; i++) {
            ::feedas_feed::raw_data_info_t* raw_data_item = raw_data_list->push_back();
            raw_data_item->set_data_type(g_conf.data_type[i]);
            raw_data_item->set_is_splitted(g_conf.is_splitted[i]);
            raw_data_item->set_timestamp(g_conf.timestamp[i]);
            raw_data_item->set_raw_data(g_conf.raw_data[i]);
            raw_data_item->set_data_items(g_conf.data_items[i]);
        }
        uap::proto::dmp::UserFeature::UserProfile* user_profile =
            new(std::nothrow) uap::proto::dmp::UserFeature::UserProfile;
        if (!user_profile) {
            CFATAL_LOG("user_profile is null");
            return -1;
        }
        user_profile->set_profile_scope(uap::proto::dmp::UserFeature::UserProfile::LAL);
        uap::proto::dmp::UserFeature::UserProfile::ProfileTag* profile_tag0 = user_profile->add_profile_tags();
        if (!profile_tag0) {
            CFATAL_LOG("profiletag is null");
            return -1;
        }
        profile_tag0->set_tag_id(1123);
        profile_tag0->set_weight(1234);
        profile_tag0->set_timestamp(1666);


        uap::proto::dmp::UserFeature::UserProfile::ProfileTag* profile_tag = user_profile->add_profile_tags();
        if (!profile_tag) {
            CFATAL_LOG("profiletag is null");
            return -1;
        }
        profile_tag->set_tag_id(123);
        profile_tag->set_weight(234);
        profile_tag->set_timestamp(666);
        uap::proto::dmp::UserFeature::UserProfile::ProfileTag::OpenidProperty* openid_property = profile_tag->mutable_openid_property();
        if (!openid_property) {
            CFATAL_LOG("openid_property is null");
            return -1;
        }
        openid_property->set_user_class(2333);
        openid_property->set_url("www.baidu.com");
        openid_property->set_has_good(true);


        uap::proto::dmp::UserFeature::UserProfile::ProfileTag::OpenidProperty::PaProperty* pa_property =
            openid_property->add_pa_property_list();
        if (!pa_property) {
            CFATAL_LOG("pa_property is null");
            return -1;
        }
        pa_property->set_trade_id(uap::proto::dmp::UserFeature::UserProfile::ProfileTag::OpenidProperty::PaProperty::ECOM);
        pa_property->set_good_id(888);


        int user_profile_len = user_profile->ByteSize();
        char* user_profile_info_buf = new char[user_profile_len];
        user_profile->SerializeToArray(user_profile_info_buf, user_profile_len);
        idl_req->m_from_asp()->m_dmp_info()->set_user_profile_info_str((void*)user_profile_info_buf, user_profile_len);

        idl_req->m_from_asp()->m_content_feature_info()->set_sp_page_id(g_conf.sp_page_id);
        idl_req->m_from_asp()->m_content_feature_info()->set_sp_app_id(g_conf.sp_app_id);
        idl_req->m_from_asp()->m_content_feature_info()->set_sp_title(g_conf.sp_title);
        idl_req->m_from_asp()->m_content_feature_info()->set_sp_tags(g_conf.sp_tags);
        idl_req->m_from_asp()->m_content_feature_info()->set_sp_url(g_conf.sp_url);
        idl_req->m_from_asp()->m_content_feature_info()->set_sp_category(g_conf.sp_category);
        idl_req->m_from_asp()->m_content_feature_info()->set_sp_sub_category(g_conf.sp_sub_category);
        idl_req->m_from_asp()->m_content_feature_info()->set_sp_category_id(g_conf.sp_category_id);
        idl_req->m_from_asp()->m_content_feature_info()->set_sp_sub_category_id(g_conf.sp_sub_category_id);
        idl_req->m_from_asp()->m_content_feature_info()->set_sp_web_url(g_conf.sp_web_url);
        idl_req->m_from_asp()->m_content_feature_info()->set_sp_wd_title(g_conf.sp_wd_title);
        idl_req->m_from_asp()->m_content_feature_info()->set_sp_description(g_conf.sp_description);
        idl_req->m_from_asp()->m_content_feature_info()->set_sp_keywords(g_conf.sp_keywords);

        fengsui::InteractionData* inter_data = new(std::nothrow) fengsui::InteractionData;
        inter_data->set_span_id("feedas.router.asp");
        inter_data->set_search_id(1111);
        inter_data->set_search_timestamp(22222);
        inter_data->set_fengsui_open(true);
        std::string interaction_string("");
        inter_data->SerializeToString(&interaction_string);
        idl_req->m_from_router()->set_router_fengsui_info(interaction_string.c_str(), interaction_string.size());
    } catch (bsl::Exception& cre) {
        WRITE_LOG(UL_LOG_WARNING, "save req to idl exception:%s", cre.what());
        return -1;
    } catch (...) {
        WRITE_LOG(UL_LOG_WARNING, "save req to idl ERROR");
        return -1;
    }

    //构造itp控制头信息
    itp::req_writer_t<feedas_feed::asp_req_t>* req_writer = arg->asp_req_writer;


    //如果有分层请求，再设置分层信息
    if (g_conf.is_lvl_path) {
        if (arg->lvlexp_info == NULL ||
                req_writer->set_lvlexp(arg->lvlexp_info) < 0) {
            WRITE_LOG(UL_LOG_WARNING, "req_writer: set_lvlexp failed");
            return -1;
        }
    }

    if (g_conf.flow_header_size >= 0) { // set flow header in itp
        auto header = g_conf.versioned_flow_header->get();
        if (header) {
            auto s = header->serialize();
            req_writer->set_flow_header(s.data(), s.size());
        }
    } else {
        // set an empty flow header
        req_writer->set_flow_header("", 0);
    }

    //封装loginfo信息
    {
        try{
            feedas_feed::_asp_req_from_ui_t* from_ui = idl_req->m_from_upper_ui();
            im_log_info::im_log_info_t* log_info = arg->log_info;

            log_info->set_version(0);
            log_info->set_sid1(from_ui->s1());
            log_info->set_sid2(from_ui->s2());

            char code_query[1024];
            ctrstat_encode(code_query, sizeof(code_query), from_ui->query());
            log_info->set_query(code_query);

            char ip_str[32];
            ip_to_str(ntohl(from_ui->ip()), ip_str, sizeof(ip_str));
            log_info->set_ip(ip_str);

            log_info->set_upstream(g_conf.local_ip);
            log_info->set_baidu_id(from_ui->baidu_id());
            log_info->set_router_tag(g_conf.router_tag);

            if(g_conf.is_ovlexp_req) {
                char ovl_exp_buf[1024] = "";
                for(uint32_t i = 0; i < g_conf.ovlexp_info->exp_ids_size(); i++) {
                    char tmp_expid[32];
                    if(i > 0) {
                        snprintf(tmp_expid, sizeof(tmp_expid), "#%s",
                                g_conf.ovlexp_info->exp_ids(i));
                    } else {
                        snprintf(tmp_expid, sizeof(tmp_expid), "%s",
                                g_conf.ovlexp_info->exp_ids(i));
                    }
                    strcat(ovl_exp_buf, tmp_expid);
                }

                log_info->set_ovl(ovl_exp_buf);
            } else {
                log_info->set_ovl("");
            }

            arg->imlog_buf_size = log_info->save(arg->pack_imlog_buf,
                    sizeof(arg->pack_imlog_buf));

            WRITE_LOG(UL_LOG_DEBUG, "pack imlog buf success, size[%u]",
                    arg->imlog_buf_size);

        }catch(const bsl::Exception& cre) {
            WRITE_LOG(UL_LOG_WARNING, "pack imlog buf failed.%s", cre.what());
            return -1;
        }catch(...) {
            WRITE_LOG(UL_LOG_WARNING, "pack imlog buf failed");
            return -1;
        }
    }

    //如果有全流量分层请求，设置分层信息
    if (g_conf.is_ovlexp_req) {
        if (g_conf.ovlexp_info != NULL && req_writer->set_ovlexp(g_conf.ovlexp_info) < 0) {
            WRITE_LOG(UL_LOG_WARNING, "req_writer: set ovlexp failed");
            return -1;
        }
    }

    //debug请求，添加debug_req_t的buff
    if (g_conf.is_debug_req) {
        try {
            req_writer->set_flag(1);        //debug请求flag = 1

            //添加debug_req请求级别信息
            arg->debug_req->set_version(g_debug_info[0]);
            arg->debug_req->set_level(g_debug_info[1]);

            //同步debug平台和mixer/tools 所使用的mixer_tester
            char server_ip[MAX_IP_PORT_STRING_LEN] = {'\0'};
            uint32_t server_port;
            int ret = parse_debug_server_ip_port(server_ip, server_port);
            if (ret == 0) {
                arg->debug_req->set_out_of_band(true);
                arg->debug_req->set_server_ip(server_ip);
                arg->debug_req->set_server_port(server_port);
            }

            //添加debug过滤条件信息
            for (int i = 0; i < g_filter_num; i++) {
                arg->debug_req->mutable_filters(i)->set_ad_level(g_filter_info[i][0]);
                arg->debug_req->mutable_filters(i)->set_value(g_filter_info[i][1]);
            }

            // 添加debug模块选择信息
            for (size_t i = 0; i < g_debug_module_selections.size(); ++i) {
                arg->debug_req->mutable_module_name_constraints()->push_back()->set(
                        g_debug_module_selections[i].c_str());
            }

            //打包idl到buf中, 添加到itp的req中
            int idl_len = arg->debug_req->save(arg->pack_idl_buff);
            req_writer->set_debug_req(arg->pack_idl_cbuf, idl_len);

            //version & level
            debugpf_if::debug_req_t* p_debug_req = arg->debug_req;
            WRITE_LOG(UL_LOG_DEBUG, "pack_debug_req succ. pack_len[%d], version[%u], level[%u]", idl_len,
                    p_debug_req->version() , p_debug_req->level());
            for (int i = 0 ; i < g_filter_num && i < DEBUG_FILTER_COND_COUNT; i ++) {
                debugpf_if::filter_cond_t* p_filter_cond = p_debug_req->mutable_filters(i);
                WRITE_LOG(UL_LOG_DEBUG, "filter_cond[%d], ad_level[%u], value[%lu]", i, p_filter_cond->ad_level(),
                        p_filter_cond->value());
            }

        } catch (const bsl::Exception& cre) {
            WRITE_LOG(UL_LOG_WARNING, "req_writer: set_debug_req failed.%s",
                    cre.what());
            return -1;
        } catch (...) {
            WRITE_LOG(UL_LOG_WARNING, "set_debug_req ERROR");
            return -1;
        }
    }

    if (req_writer->set_cmd(feedas_feed::ASP_CMD_PS) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "req_writer: set_cmd_failed");
        return -1;
    }

    if(arg->imlog_buf_size == 0 ||
        req_writer->set_log_info_buf(arg->pack_imlog_buf,
            arg->imlog_buf_size) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "set imlog info fail, imlog_buf_size[%u]",
                arg->imlog_buf_size);
    }

    if (req_writer->set_user_data(idl_req) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "req_writer: set_user_data failed.");
        return -1;
    }

    if (req_writer->pack_data(buff, pack_idl_buf_size) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "req_writer: pack_data failed.");
        return -1;
    }

    nshead_t* nshead = (nshead_t*)buff;
    if (g_conf.is_debug_req) {
        nshead->id = DEBUG_MAGICNUM;        //debug请求
        snprintf(nshead->provider, sizeof(nshead->provider), "%s", "imas_debug");
    } else if (g_conf.is_idl_req) {
        nshead->id = feedas_feed::ASP_IDL_MAGICNUM;
        snprintf(nshead->provider, sizeof(nshead->provider), "%s", "asp_idl_req");
    } else {
        WRITE_LOG(UL_LOG_WARNING, "unkown req type");
        nshead->id = 0;
    }
    nshead->version = 0;


    int ret = 0;
    int send_len = sizeof(nshead_t) + nshead->body_len;
    if ((ret = ul_swriteo_ms_ex(fd, buff, send_len, g_conf.write_timeout)) != send_len) {
        WRITE_LOG(UL_LOG_WARNING, "write req error. ret=%d, error=%s", ret, strerror(errno));
        return -1;
    }

    WRITE_LOG(UL_LOG_DEBUG, "write idl request successfully. ret=%d", ret);
    return 0;

}

int send_request(int fd, thr_arg* arg)
{
    char buff[LINE_SIZE * 2];
    char* ptr = buff;

    //make router_pack
    if (g_conf.router_req != 0) {
        nshead_t ns_head;
        router_as_req_head_t router_head;
        bzero(&ns_head, sizeof(ns_head));
        bzero(&router_head, sizeof(router_head));

        ns_head.body_len = sizeof(router_as_req_head_t);
        ns_head.magic_num = NSHEAD_MAGICNUM;
        snprintf(router_head.tag_name, LINE_SIZE, "%s", g_conf.router_tag);

        memcpy(ptr, &ns_head, sizeof(nshead_t));
        ptr += sizeof(nshead_t);
        memcpy(ptr, &router_head, sizeof(router_as_req_head_t));
        ptr += sizeof(router_as_req_head_t);
    }

    //prepare lvl_exp_path

    int idl_len = 0;
    //必须带router头，且有-l选项才带分层请求,否则用as的默认值
    if (g_conf.router_req != 0 && g_conf.is_lvl_path != 0) {
        try {
            idl_len = arg->lvlexp_info->save(arg->pack_idl_buff);
        } catch (const bsl::Exception& cre) {
            WRITE_LOG(UL_LOG_WARNING, "idl save except:%s", cre.what());
            return -1;
        } catch (...) {
            WRITE_LOG(UL_LOG_WARNING, "idl save ERROR");
            return -1;
        }
    }
    //prepare asp request buffer
    int src_num = arg->req_header.ui_req.src_num;
    memcpy(ptr, &(arg->req_header), sizeof(im_req_h));
    memcpy(ptr + sizeof(im_req_h), arg->req_src_item, src_num * sizeof(im_req_t));
    int print_size = arg->print_len;
    memcpy(ptr + sizeof(im_req_h) + src_num * sizeof(im_req_t), arg->print, print_size);

    if (g_conf.router_req != 0 && g_conf.is_lvl_path != 0) {

        nshead_t* ns_head = (nshead_t*)buff;
        ns_head->reserved = idl_len;
        memcpy(ptr + sizeof(im_req_h) + (sizeof(im_req_t) * src_num) + print_size, arg->pack_idl_cbuf,
                idl_len);
    } else {                        //非router请求不添加lvl idl buffer, reserved为0
        idl_len = 0;
        nshead_t* ns_head = (nshead_t*)buff;
        ns_head->reserved = idl_len;
    }

    int buff_len = (ptr - buff) +        // nshead && router_head length
                   sizeof(im_req_h) +                // asp_req_header length
                   sizeof(im_req_t) * src_num        // asp_req_body lenght
                   + print_size
                   + idl_len;                        // lvlexp idl compack buffer length


    int ret = 0;
    if ((ret = ul_swriteo_ms_ex(fd, buff, buff_len, g_conf.write_timeout)) != buff_len) {
        WRITE_LOG(UL_LOG_WARNING, "write req error. ret=%d, error=%s", ret, strerror(errno));
        return -1;
    }

    WRITE_LOG(UL_LOG_DEBUG, "write request successfully. ret=%d", ret);
    return 0;
}

//读取debug请求的idl
int get_response_idl(int fd, thr_arg* arg)
{

    int ret = 0;
    timeval start, end;
    long time_elapse = 0;

    // get nshead
    nshead_t nshead;
    gettimeofday(&start, NULL);
    ret = ul_sreado_ms_ex(fd, &nshead, sizeof(nshead_t), g_conf.read_timeout);
    gettimeofday(&end, NULL);
    time_elapse = (end.tv_sec - start.tv_sec) * 1000 * 1000 + (end.tv_usec - start.tv_usec);

    if (ret != sizeof(nshead_t)) {
        WRITE_LOG(UL_LOG_WARNING, "failed to read nshead. [ret=%d, error=%s, time_elpased=%ld]",
                ret, strerror(errno), time_elapse);
        return -1;
    }

    if (nshead.magic_num != NSHEAD_MAGICNUM) {
        WRITE_LOG(UL_LOG_WARNING, "invalid nshead");
        return -1;
    }

    //返回的非debug请求
    if (!((g_conf.is_debug_req && nshead.id == DEBUG_MAGICNUM) ||
            (g_conf.is_idl_req && nshead.id == feedas_feed::ASP_IDL_MAGICNUM))) {
        WRITE_LOG(UL_LOG_WARNING, "return of imas is not debug_res or idl_res.");
        return -1;
    }

    int read_len = nshead.body_len;
    if (int(sizeof(arg->res_buffer)) < read_len) {
        WRITE_LOG(UL_LOG_FATAL, "read_len[%d] is bigger than res_buffer size[%lu]."
                , read_len, sizeof(arg->res_buffer));
        return -1;
    }
    //get content
    ret = ul_sreado_ms_ex(fd, arg->res_buffer, read_len, g_conf.read_timeout);
    gettimeofday(&end, NULL);
    time_elapse = (end.tv_sec - start.tv_sec) * 1000 * 1000 + (end.tv_usec - start.tv_usec);

    if (ret < 0) {
        WRITE_LOG(UL_LOG_WARNING,
                "read idl content from imas error! ret=%d, error=%s, timeout=%d, time_cost=%ld. ",
                ret, strerror(errno), g_conf.read_timeout, time_elapse);
        return -1;
    } else if (ret == 0) {
        WRITE_LOG(UL_LOG_WARNING, "read FIN pack / timeout. ret=%d, timeout=%d, time_eslaps=%ld",
                ret, g_conf.read_timeout, time_elapse);
        return 0;
    } else {
        WRITE_LOG(UL_LOG_DEBUG, "read header from imas succeed. ret=%d, time_cost=%ld. ",
                ret, time_elapse);
    }

    if (ret != read_len) {
        WRITE_LOG(UL_LOG_WARNING, "read idl response len error. [ret=%d, error=%s, expect=%d]",
                ret, strerror(errno), read_len);
        return -1;
    }

    itp::res_reader_t<feedas_feed::asp_res_t>* res_reader = arg->asp_res_reader;

    if (res_reader->load(&nshead, arg->res_buffer, nshead.body_len) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "res load data error");
        return -1;
    }

    if (itp::OK != res_reader->get_status()) {
        WRITE_LOG(UL_LOG_WARNING, "res reader get status error[%d]", res_reader->get_status());
        return -1;
    }

    if (g_conf.is_debug_req) {
        if (res_reader->get_flag() != 1) {
            WRITE_LOG(UL_LOG_WARNING, "res reader get flag[%u] not equal debug[1]", res_reader->get_flag());
            return -1;
        }

        //dump debug output filehere
        {
            unsigned int debug_res_binary_len = 0;
            const void* debug_res_binary = res_reader->get_debug_res(&debug_res_binary_len);
            if (debug_res_binary == NULL) {
                WRITE_LOG(UL_LOG_WARNING, "res reader get debug_res_binary is NULL");
                return -1;
            }

            ofstream fout(g_conf.debug_dump_file);
            if (D_DUMP_JSON(debug_res_binary, debug_res_binary_len, fout) < 0) {
                WRITE_LOG(UL_LOG_WARNING, "dump json failed.");
                fout.close();
                return -1;
            }
            fout.close();
        }
    }

    if (res_reader->unpack_user_data(arg->idl_asp_res) < 0) {
        WRITE_LOG(UL_LOG_WARNING, "unpack asp_res_idl failed.");
        return -1;
    }

    WRITE_LOG(UL_LOG_DEBUG, "get idl content from imas succ.");

    return 1;
}

int get_response(int fd, thr_arg* arg)
{
    timeval start, end;
    int ret = 0;
    long time_elapse = 0;

    // get router_header
    if (g_conf.router_req != 0) {
        nshead_t ns_head;
        router_as_res_head_t router_head;
        int ret_code = ul_sreado_ms_ex(fd, &ns_head, sizeof(nshead_t), g_conf.read_timeout);
        ret_code += ul_sreado_ms_ex(fd, &router_head, sizeof(router_as_res_head_t), g_conf.read_timeout);
        if (ret_code != sizeof(nshead_t) + sizeof(router_as_res_head_t)) {
            WRITE_LOG(UL_LOG_WARNING, "failed to read ns_head && router_head. [ret=%d, error=%s]", ret_code,
                    strerror(errno));
            return -1;
        }

        if (ns_head.magic_num != NSHEAD_MAGICNUM) {
            WRITE_LOG(UL_LOG_FATAL, "invalid nshead. ");
            return -1;
        }

        // read is_ok field
        arg->is_ok = router_head.flag.is_valid;
    }

    // get asp_response

    // get header
    gettimeofday(&start, NULL);
    ret = ul_sreado_ms_ex(fd, &(arg->res_header_buff), sizeof(im_res_h), g_conf.read_timeout);
    gettimeofday(&end, NULL);
    time_elapse = (end.tv_sec - start.tv_sec) * 1000 * 1000 + (end.tv_usec - start.tv_usec);

    if (ret < 0) {
        WRITE_LOG(UL_LOG_WARNING,
                "read header from imas error! ret=%d, error=%s, timeout=%d, time_cost=%ld. ",
                ret, strerror(errno), g_conf.read_timeout, time_elapse);
        return -1;
    } else if (ret == 0) {
        WRITE_LOG(UL_LOG_WARNING, "read FIN pack / timeout. ret=%d, timeout=%d, time_eslaps=%ld",
                ret, g_conf.read_timeout, time_elapse);
        return 0;
    } else {
        WRITE_LOG(UL_LOG_DEBUG, "read header from imas succeed. ret=%d, time_cost=%ld. ",
                ret, time_elapse);
    }

    // get content
    int len = arg->res_header_buff.res_len;
    gettimeofday(&start, NULL);
    if (int(sizeof(arg->res_buffer)) < len) {
        WRITE_LOG(UL_LOG_FATAL, "res_header_buff.res_len is bigger than res_buffer size.");
        return -1;
    }
    ret = ul_sreado_ms_ex(fd, arg->res_buffer, len, g_conf.read_timeout);
    gettimeofday(&end, NULL);
    time_elapse = (end.tv_sec - start.tv_sec) * 1000 * 1000 + (end.tv_usec - start.tv_usec);

    if (ret != len) {
        WRITE_LOG(UL_LOG_WARNING, "read body from imas error! ret=%d, len=%d, error=%s. time_cost=%ld",
                ret, len, strerror(errno), time_elapse);
        return -1;
    } else {
        WRITE_LOG(UL_LOG_DEBUG, "read content from imas succeed. len=%d, time_cost=%ld",
                len, time_elapse);
        return 1;
    }
}

int parse_response_idl(thr_arg* arg)
{
    int ad_num = 0;
    try {
        feedas_feed::asp_res_t* idl_res = arg->idl_asp_res;

        //填写返回的is_valid
        if (idl_res->has_router_res()) {
            arg->is_ok = idl_res->m_router_res()->is_valid();
        }

        //填充返回query级别请求
        //
        arg->res_header.src_num = idl_res->src_list().size();
        // snprintf(arg->res_header.addinfo, LINE_SIZE, "%s", idl_res->res_print());

        try {
            std::string res_print_str("");
            uint32_t field_size = 0;
            idl_res->im_res_field_pb(&field_size);
            res_print_str.append((char*)idl_res->im_res_field_pb(), field_size);
            b2log::ImResField* im_res_print = new(std::nothrow) b2log::ImResField;
            im_res_print->ParseFromString(res_print_str);
            snprintf(arg->res_header.addinfo, IMAS_LINE_SIZE, "%s", im_res_print->DebugString().c_str());
            for (int i = 0; i < IMAS_LINE_SIZE; i++) {
                if (arg->res_header.addinfo[i] == '\n') {
                    arg->res_header.addinfo[i] = '\t';
                }
            }
        } catch (...) {
            WRITE_LOG(UL_LOG_WARNING, "parse im_res_field_pb fail");
        }

        arg->res_header.time_stamp = idl_res->time_sign();

        //填充src级别信息
        for (int i = 0; i < arg->res_header.src_num && i < MAX_SRC_NUM; i++) {

            feedas_feed::asp_src_res_t curr_src = idl_res->src_list(i);
            ad_num += curr_src.ad_list().size();

            arg->src_items[i].res_num = curr_src.ad_list().size();
            arg->src_items[i].src_id = curr_src.src_id();
            snprintf(arg->src_items[i].spres, LINE_SIZE, "%s", curr_src.src_print());
            //arg->src_items[i].flush_strategy = curr_src.flush_strategy();

            for (int j = 0; j < arg->src_items[i].res_num && j < MAX_RES_NUM; j++) {
                feedas_feed::asp_ad_res_t curr_ad = curr_src.ad_list(j);

                //填充ad log信息
                feedas_feed::_asp_ad_res_log_print_t curr_ad_prt = curr_ad.log_print();
                if (curr_ad_prt.has_ad_id64()) {
                    arg->res_items[i][j].ad_id =  curr_ad_prt.ad_id64();
                } else {
                    arg->res_items[i][j].ad_id = (uint64_t)curr_ad_prt.ad_id();
                }
                arg->res_items[i][j].user_id = curr_ad_prt.ad_owner();
                arg->res_items[i][j].price = curr_ad_prt.ad_price();
                snprintf(arg->res_items[i][j].term, LINE_SIZE, "%s", curr_ad_prt.match_word());

                try {
                    std::string ad_print_str("");
                    uint32_t field_size = 0;
                    if (curr_ad_prt.has_im_ad_res_field_pb()) {
                        curr_ad_prt.im_ad_res_field_pb(&field_size);
                        ad_print_str.append((char*)curr_ad_prt.im_ad_res_field_pb(), field_size);
                        b2log::ImAdResField* im_ad_print = new(std::nothrow) b2log::ImAdResField;
                        im_ad_print->ParseFromString(ad_print_str);
                        std::string apres = im_ad_print->DebugString();
                        for (uint32_t idx = 0; idx < apres.length(); idx++) {
                            if (apres[idx] == '\n') {
                                apres[idx] = '\t';
                            }
                        }
                        snprintf(arg->res_items[i][j].addinfo, IMAS_LINE_SIZE*2, "%s", apres.c_str());
                    } else {
                        WRITE_LOG(UL_LOG_WARNING, "curr_ad_prt has no im_ad_res_field_pb");
                    }
                } catch (...) {
                    WRITE_LOG(UL_LOG_WARNING, "parse im_ad_print fail");
                }

                //snprintf(arg->res_items[i][j].addinfo, LINE_SIZE, "%s", curr_ad_prt.ad_print());

                snprintf(arg->res_items[i][j].apres2, LINE_SIZE, "%s", curr_ad_prt.ad_print2());

                //填充ad control信息
                feedas_feed::_asp_ad_res_control_t curr_ad_ctrl = curr_ad.control();
                arg->res_items[i][j].need_set_filesize = curr_ad_ctrl.need_set_filesize();
                arg->res_items[i][j].ad_type = curr_ad_ctrl.ad_type();
                arg->res_items[i][j].rank = curr_ad_ctrl.rank();
                //arg->res_items[i][j].im_flushed = curr_ad_ctrl.im_flushed();

                //填充show信息
                feedas_feed::_asp_ad_res_show_t curr_ad_show = curr_ad.ad_show();
                snprintf(arg->res_items[i][j].title, LINE_SIZE, "%s", curr_ad_show.title());
                snprintf(arg->res_items[i][j].desc1, LINE_SIZE, "%s", curr_ad_show.desc1());
                snprintf(arg->res_items[i][j].desc2, LINE_SIZE, "%s", curr_ad_show.desc2());
                snprintf(arg->res_items[i][j].encoded_link, LINE_SIZE, "%s", curr_ad_show.url());
                snprintf(arg->res_items[i][j].show_url, LINE_SIZE, "%s", curr_ad_show.show_url());
                snprintf(arg->res_items[i][j].k_info, LINE_SIZE, "%s", curr_ad_show.ex_url());
                snprintf(arg->res_items[i][j].newstyle, MAX_NEWSTYLE_LEN, "%s", curr_ad_show.newstyle());


                arg->res_items[i][j].sub_product_type = curr_ad_show.sub_product_type();
            }
        }

    } catch (bsl::Exception& cre) {
        WRITE_LOG(UL_LOG_WARNING, "parse idl response failed, %s", cre.what());
        return -1;
    } catch (...) {
        WRITE_LOG(UL_LOG_WARNING, "parse idl response failed!");
        return -1;
    }
    return ad_num;
}


int parse_response(thr_arg* arg)
{
    im_res_h* result_header = &(arg->res_header_buff);
    im_res_src_t* result_src_item = (im_res_src_t*)(arg->res_buffer);
    char* result_content = arg->res_buffer;

    arg->res_header.src_num = min((u_int16)result_header->src_num, (u_int16)MAX_SRC_NUM);
    if (result_header->print_offset == (u_int32) - 1) {
        arg->res_header.addinfo[0] = '\0';
    } else {
        snprintf(arg->res_header.addinfo, LINE_SIZE, "%s", result_header->print_offset + result_content);
    }
    arg->res_header.time_stamp = result_header->time_sign;

    int ad_num = 0;
    for (int i = 0; i < result_header->src_num && i < MAX_SRC_NUM; i++) {
        ///
        ad_num += arg->src_items[i].res_num;

        ///
        arg->src_items[i].res_num = result_src_item[i].ad_num;
        arg->src_items[i].src_id = result_src_item[i].src_id;
        snprintf(arg->src_items[i].spres, LINE_SIZE, "%s", result_src_item[i].print_offset + result_content);
        arg->src_items[i].flush_strategy = result_src_item[i].flag.flush_strategy;        // TODO:

        im_res_ad_t* result_ad_item =
            (im_res_ad_t*)(arg->res_buffer + result_src_item[i].ad_offset);
        for (int j = 0; j < result_src_item[i].ad_num && j < MAX_RES_NUM; j++) {
            arg->res_items[i][j].ad_id = result_ad_item[j].ad_id;
            arg->res_items[i][j].user_id = result_ad_item[j].ad_owner;
            arg->res_items[i][j].price = result_ad_item[j].ad_price;
            arg->res_items[i][j].need_set_filesize = result_ad_item[j].flag.need_set_filesize;
            snprintf(arg->res_items[i][j].term, LINE_SIZE, "%s",
                    result_ad_item[j].flush_offset + result_content);
            snprintf(arg->res_items[i][j].title, LINE_SIZE, "%s",
                    result_content + result_ad_item[j].title_offset);
            snprintf(arg->res_items[i][j].desc1, LINE_SIZE, "%s",
                    result_content + result_ad_item[j].desc1_offset);
            if (result_ad_item[j].desc2_offset != 0) { //(u_int_16)(-1))
                snprintf(arg->res_items[i][j].desc2, LINE_SIZE, "%s",
                        result_content + result_ad_item[j].desc2_offset);
            } else {
                arg->res_items[i][j].desc2[0] = '\0';
            }
            snprintf(arg->res_items[i][j].encoded_link, LINE_SIZE, "%s",
                    result_content + result_ad_item[j].url_offset);
            snprintf(arg->res_items[i][j].show_url, LINE_SIZE, "%s",
                    result_content + result_ad_item[j].show_url_offset);
            snprintf(arg->res_items[i][j].addinfo, LINE_SIZE, "%s",
                    result_content + result_ad_item[j].print_offset);
            snprintf(arg->res_items[i][j].apres2, LINE_SIZE, "%s",
                    result_content + result_ad_item[j].print2_offset);
            snprintf(arg->res_items[i][j].k_info, LINE_SIZE, "%s",
                    result_content + result_ad_item[j].ex_info.ex_url_offset);
            snprintf(arg->res_items[i][j].newstyle, MAX_NEWSTYLE_LEN, "%s",
                    result_content + result_ad_item[j].newstyle_offset);

            arg->res_items[i][j].ad_type = result_ad_item[j].ad_type;                    // TODO:
            arg->res_items[i][j].im_flushed = result_ad_item[j].flag.im_flushed;
            arg->res_items[i][j].rank = result_ad_item[j].rank;
            arg->res_items[i][j].sub_product_type = result_ad_item[j].sub_product_type;
        }
    }

    return ad_num;
}

int post_processing(thr_arg* arg)
{
    FILE* fp = stdout;

    // have to lock (multi_thread writing)
    ul_pthread_mutex_lock(&(g_conf._mutex));

    //sn
    fprintf(fp, "sign: %x %x\n", arg->req_header.qid[0], arg->req_header.qid[1]);
    //eid mid
    char eid_str[LINE_SIZE] = "";
    fprintf(fp, "eid: %s\n", array_items_to_string(arg->req_header.ui_exper_size,
            arg->req_header.ui_exper_id, eid_str, sizeof(eid_str), "%u", '_'));  /**<eid printout>*/
    fprintf(fp, "mid: %u\n", arg->req_header.ps_new_ad_mid);   /**<mid printout>*/
    // origin query
    char tmp_line[LINE_SIZE] = "";
    fprintf(fp, "org_query : %s\n", arg->query);
    fprintf(fp, "encoded_query : %s\n", ctrstat_encode(tmp_line, LINE_SIZE, arg->query));
    fprintf(fp, "ext_query : %s\n", arg->extend_query);

    // sign
    u_int32 sign1, sign2;
    creat_sign_fs64(arg->query, strlen(arg->query), &sign1, &sign2);
    fprintf(fp, "sign : %llu\n\n", convert_sign_ll64(sign1, sign2));

    // header
    fprintf(fp, "src_num : %d\n", arg->res_header.src_num);
    fprintf(fp, "addinfo : %s\n", arg->res_header.addinfo);
    fprintf(fp, "time_stamp : %u\n", arg->res_header.time_stamp);
    fprintf(fp, "as_isvalid : %d\n\n", arg->is_ok);
    fprintf(fp, "\n\n%s\n\n", HEADER_SPLITLINE);    // 分隔符，业务需要

    // content
    for (int i = 0; i < arg->res_header.src_num; i++) {
        fprintf(fp, "====src[%d]([src_id: %d][res_num: %d][spres: %s][flush_strategy: %d])====\n\n",
                i, arg->src_items[i].src_id, arg->src_items[i].res_num, arg->src_items[i].spres,
                arg->src_items[i].flush_strategy);

        for (int j = 0; j < arg->src_items[i].res_num; j++) {
            res_item_t* result_item = &(arg->res_items[i][j]);

            fprintf(fp, "\t=========adv[%d]=========\n", j);
            fprintf(fp, "\tad_id: %lu\n", result_item->ad_id);
            fprintf(fp, "\tuser_id: %u\n", result_item->user_id);
            fprintf(fp, "\tprice: %u\n" , result_item->price);
            fprintf(fp, "\tflush_term: %s\n", result_item->term);
            fprintf(fp, "\tneed_set_filesize: %u\n", result_item->need_set_filesize);
            fprintf(fp, "\ttitle: %s\n", result_item->title);
            fprintf(fp, "\tdesc1: %s\n", result_item->desc1);
            fprintf(fp, "\tdesc2: %s\n", result_item->desc2);
            fprintf(fp, "\tencodedurl: %s\n", result_item->encoded_link);
            fprintf(fp, "\tshowurl: %s\n", result_item->show_url);
            fprintf(fp, "\tapres: %s\n", result_item->addinfo);
            fprintf(fp, "\tapres2: %s\n", result_item->apres2);
            fprintf(fp, "\tk_info: %s\n", result_item->k_info);
            fprintf(fp, "\tnew_style: %s\n", result_item->newstyle);
            fprintf(fp, "\tad_type: %d\n", result_item->ad_type);
            fprintf(fp, "\tim_flushed: %d\n", result_item->im_flushed);
            fprintf(fp, "\trank: %d\n", result_item->rank);
            fprintf(fp, "\tsub_product_type: %d\n", result_item->sub_product_type);
            fprintf(fp, "%s", "\n");
        }
    }
    fprintf(fp, "\n\n%s\n\n", RESULT_SPLITLINE);
    fprintf(fp, "%s\n", RESULT_ENDLINE);
    fflush(fp);

    // summery
    if (g_conf.fp_summery) {
        // connection summery
        g_conn_summery.request_sent += (arg->is_req_send ? 1 : 0);
        g_conn_summery.response_recv += (arg->is_ret_recv ? 1 : 0);

        // result summery
        for (int src_idx = 0; src_idx < arg->res_header.src_num && src_idx < MAX_SRC_NUM; src_idx++) {
            //  是否有飘红广告
            g_res_summery[src_idx].flush_qry_flag = 0;

            // query 数量
            g_res_summery[src_idx].query_cnt++;

            // 记录各数据源的srcid
            g_res_summery[src_idx].srcid = arg->src_items[src_idx].src_id;

            // 记录有结果的请求数
            if (arg->src_items[src_idx].res_num > 0) {
                g_res_summery[src_idx].resquery_cnt++;
            }

            // 记录总的广告条数
            g_res_summery[src_idx].adv_cnt += arg->src_items[src_idx].res_num;

            result_summery_t* sum_p = &g_res_summery[src_idx];
            uint32_t field_value[MAX_RES_NUM][MAX_FIELD_NUM];
            for (int i = 0; i < arg->src_items[src_idx].res_num; i++) {
                char temp_str[LINE_SIZE];
                strncpy(temp_str, arg->res_items[src_idx][i].addinfo, LINE_SIZE);
                char* str = temp_str;
                char* ptr = strsep(&str, "_");
                int tok_idx = 0;
                while (ptr != NULL) {
                    for (int j = 0; j < sum_p->field_num; j++) {
                        if (tok_idx == sum_p->apres_field_p[j].field_slot) {
                            field_value[i][j] = strtol(ptr, NULL, 10);
                        }
                    }
                    if (BID_SLOT == tok_idx) { //bid值必须统计
                        arg->res_items[src_idx][i].bid =  strtol(ptr, NULL, 10);
                    }
                    if (TITLEFLUSHLEN_SLOT == tok_idx) { //飘红长度必须统计
                        arg->res_items[src_idx][i].title_flushlen =  strtol(ptr, NULL, 10);
                    }
                    if (DESCFLUSHLEN_SLOT == tok_idx) { //飘红长度必须统计
                        arg->res_items[src_idx][i].desc_flushlen =  strtol(ptr, NULL, 10);
                    }
                    ptr = strsep(&str, "_");
                    tok_idx++;
                }

            }
            // 记录rank1的广告的sum价格、数量 ...
            if (arg->src_items[src_idx].res_num > 0) {
                // 记录rank1的广告的sum价格、数量
                sum_p->psum_rank1 += arg->res_items[src_idx][0].price;
                sum_p->bsum_rank1 += arg->res_items[src_idx][0].bid;
                sum_p->cnt_rank1++;
                sum_p->psum_rank123 += arg->res_items[src_idx][0].price;
                sum_p->bsum_rank123 += arg->res_items[src_idx][0].bid;
                sum_p->cnt_rank123++;
                for (int j = 0; j < sum_p->field_num; j++) {
                    int value = field_value[0][j];
                    sum_p->apres_field_p[j].field_sum_value_rk1 += value;
                    sum_p->apres_field_p[j].field_sum_value_rk123 += value;
                }
            }

            // 记录rank2的广告的sum价格、数量 ...
            if (arg->src_items[src_idx].res_num > 1) {
                sum_p->psum_rank2 += arg->res_items[src_idx][1].price;
                sum_p->bsum_rank2 += arg->res_items[src_idx][1].bid;
                sum_p->cnt_rank2++;
                sum_p->psum_rank123 += arg->res_items[src_idx][1].price;
                sum_p->bsum_rank123 += arg->res_items[src_idx][1].bid;
                sum_p->cnt_rank123++;
                for (int j = 0; j < sum_p->field_num; j++) {
                    int value = field_value[1][j];
                    sum_p->apres_field_p[j].field_sum_value_rk2 += value;
                    sum_p->apres_field_p[j].field_sum_value_rk123 += value;
                }
            }

            // 记录rank3的广告的sum价格、数量 ...
            if (arg->src_items[src_idx].res_num > 2) {
                sum_p->psum_rank3 += arg->res_items[src_idx][2].price;
                sum_p->bsum_rank3 += arg->res_items[src_idx][2].bid;
                sum_p->cnt_rank3++;
                sum_p->psum_rank123 += arg->res_items[src_idx][2].price;
                sum_p->bsum_rank123 += arg->res_items[src_idx][2].bid;
                sum_p->cnt_rank123++;
                for (int j = 0; j < sum_p->field_num; j++) {
                    int value = field_value[2][j];
                    sum_p->apres_field_p[j].field_sum_value_rk3 += value;
                    sum_p->apres_field_p[j].field_sum_value_rk123 += value;
                }
            }

            // 记录所有广告的sum价格
            for (int i = 0; i < arg->src_items[src_idx].res_num; i++) {
                sum_p->psum += arg->res_items[src_idx][i].price;
                sum_p->bsum += arg->res_items[src_idx][i].bid;
                for (int j = 0; j < sum_p->field_num; j++) {
                    sum_p->apres_field_p[j].field_sum_value_all += field_value[i][j];
                }
                if (arg->res_items[src_idx][i].title_flushlen > 0
                        || arg->res_items[src_idx][i].desc_flushlen > 0) {
                    g_res_summery[src_idx].flush_adv_cnt++;
                    g_res_summery[src_idx].flush_qry_flag = 1;
                }
            }
            if (1 == g_res_summery[src_idx].flush_qry_flag) {
                g_res_summery[src_idx].flush_qry_cnt++;
            }
            // 记录结果广告数在[1,3]区间内的query数量
            if (arg->src_items[src_idx].res_num > 0 && arg->src_items[src_idx].res_num <= 3) {
                g_res_summery[src_idx].little_cnt++;
            }
            // 记录结果广告数在[4,6]区间内的query数量
            else if (arg->src_items[src_idx].res_num >= 4 && arg->src_items[src_idx].res_num <= 6) {
                g_res_summery[src_idx].medium_cnt++;
            }
            // 记录结果广告数在[7,x]区间内的query数量
            else if (arg->src_items[src_idx].res_num >= 7) {
                g_res_summery[src_idx].large_cnt++;
            }
        }
    }

    // unlock
    ul_pthread_mutex_unlock(&(g_conf._mutex));

    return 0;
}

int get_conn(int* fd)
{
    if ((*fd = ul_tcpconnecto_ms(g_conf.conn_ip, g_conf.conn_port, g_conf.conn_timeout)) < 0) {
        return -1;
    }

    int on = 1;
    int flags = fcntl(*fd, F_GETFL, 0);
    fcntl(*fd, F_SETFL, flags | O_NONBLOCK);
    setsockopt(*fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on));

    return 0;
}

int ret_conn(int fd)
{
    return close(fd);
}

void* imastester_core(void*)
{
    ul_openlog_r("working_thread", &(g_conf.log_stat));
    thr_arg* arg = new thr_arg;
    //在初始化后必须先调用该函数
    if (arg->init_idl_class() < 0) {
        WRITE_LOG(UL_LOG_FATAL, "init xcompack for idl class & compack failed");
        return NULL;
    }
    int fd = -1;
    int err = 0;
    int ret_send = 0;


    char line[LINE_SIZE];
    while (true) {
        if (!g_conf.reader.get_line(line, LINE_SIZE)) {
            if (g_conf.is_daemon_mode) {
                fprintf(stderr, "======%s======\n", g_conf.daemon_waiting_symbol);
                fflush(stderr);
                sleep(1);
                continue;
            } else {
                break;
            }
        }

        ret_send = 0;

        WRITE_LOG(UL_LOG_DEBUG, "req_type:conf_default_idl[%d],is_debug_req[%d],is_idl_req[%d]",
                g_conf.default_idl_req, g_conf.is_debug_req, g_conf.is_idl_req);

        arg->clear();
        if (make_request(line, arg) < 0)
        { continue; }

        if (get_conn(&fd) < 0) {
            arg->is_req_send = false;
            arg->is_ret_recv = false;
            WRITE_LOG(UL_LOG_WARNING, "Unable to get connection, line=%s, err=%d, %m\n", line, err);

            goto POST_PROCESSING;
        }

        if (g_conf.is_debug_req || g_conf.is_idl_req) {
            ret_send = send_request_idl(fd, arg);
        } else {
            ret_send = send_request(fd, arg);
        }

        if (ret_send < 0) {
            arg->is_req_send = false;
            arg->is_ret_recv = false;
            WRITE_LOG(UL_LOG_WARNING, "Unable to send request, query=%s, %m", arg->query);
            ret_conn(fd);

            goto POST_PROCESSING;
        }

        if (g_conf.is_debug_req || g_conf.is_idl_req) {
            err = get_response_idl(fd, arg);
        } else {
            err = get_response(fd, arg);
        }

        if (err <= 0) {
            arg->is_ret_recv = false;
            WRITE_LOG(UL_LOG_WARNING, "Unable to get response, query=%s, %m\n", arg->query);
            ret_conn(fd);

            goto POST_PROCESSING;
        }

        ret_conn(fd);

POST_PROCESSING:
        // extract all info from buffer
        if (g_conf.is_debug_req || g_conf.is_idl_req) {
            parse_response_idl(arg);
        } else {
            parse_response(arg);
        }

        // do processing.
        post_processing(arg);
    }
    delete arg;
    ul_closelog_r(0);
    return NULL;
}

void rebuild_conn()
{
    thr_arg* arg = new thr_arg;
    int fd = -1;
    int err = 0;

    for (int i = 0; i < g_conf.max_test_times; i++) {
        arg->clear();
        make_request(g_conf.test_query, arg);

        if (get_conn(&fd) < 0) {
            arg->is_req_send = false;
            arg->is_ret_recv = false;
            WRITE_LOG(UL_LOG_WARNING, "Unable to get connection, err=%d, %m\n", err);

            goto POST_PROCESSING;
        }

        if (send_request(fd, arg) < 0) {
            arg->is_req_send = false;
            arg->is_ret_recv = false;
            WRITE_LOG(UL_LOG_WARNING, "Unable to send request, query=%s, %m", arg->query);
            ret_conn(fd);

            goto POST_PROCESSING;
        }

        err = get_response(fd, arg);
        if (err <= 0) {
            arg->is_ret_recv = false;
            WRITE_LOG(UL_LOG_WARNING, "Unable to get response, query=%s, %m\n", arg->query);
            ret_conn(fd);

            goto POST_PROCESSING;
        }

        ret_conn(fd);

POST_PROCESSING:
        // extract all info from buffer
        printf("(%d)%d ", i, parse_response(arg));
    }
    delete arg;
}

int main(int argc, char* argv[])
{
    char opt = 0;

    bzero(&g_conf, sizeof(g_conf));
    g_conf.is_idl_req = true;
    snprintf(g_conf.conf_name, PATH_SIZE, "%s", CONF_FILE);

    while ((opt = getopt(argc, argv, "c:i:p:g:l:e:f:m:o:avthlds:xr:n:q:y:")) != -1) {
        switch (opt) {
            case 'c':
                snprintf(g_conf.conf_name, PATH_SIZE, "%s", optarg);
                break;
            case 'v':
                print_info();
                return 1;
            case 'h':
                print_help();
                return 1;
            case 'i':
                snprintf(g_conf.conn_ip, PATH_SIZE, "%s", optarg);
                break;
            case 'p':
                g_conf.conn_port = atoi(optarg);
                break;
            case 's':
                snprintf(g_conf.summery_file, PATH_SIZE, "%s", optarg);
                break;
            case 't':
                g_conf.is_test_mode = true;
                break;
            case 'd':
                g_conf.is_daemon_mode = true;
                break;
            case 'l':
                snprintf(g_conf.lvl_exp_path_str, PATH_SIZE, "%s", optarg);
                g_conf.is_lvl_path = 1;
                break;
            case 'e':
                snprintf(g_conf.ovlexp_str_info, PATH_SIZE, "%s", optarg);
                g_conf.is_ovlexp_req = true;
                break;
            case 'g':
                snprintf(g_conf.debug_req_info, LINE_SIZE, "%s", optarg);
                g_conf.is_debug_req = 1;
                break;
            case 'f':
                snprintf(g_conf.debug_filter_str, LINE_SIZE, "%s", optarg);
                break;
            case 'm':
                snprintf(g_conf.debug_modules_str, LINE_SIZE, "%s", optarg);
                break;
            case 'o':
                snprintf(g_conf.debug_dump_file, PATH_SIZE, "%s", optarg);
                break;
            case 'x':
                g_conf.is_detect_req = 1;
                break;
            case 'r':
                snprintf(g_conf.req_print, sizeof(g_conf.req_print), "%s", optarg);
                break;
            case 'a':
                g_conf.is_idl_req = false;
                break;
            case 'q':
                snprintf(g_conf.search_id, sizeof(g_conf.search_id), "%s", optarg);
                break;
            case 'n':
                snprintf(g_conf.debug_server_ip_port, sizeof(g_conf.debug_server_ip_port),
                        "%s", optarg);
                break;
            case 'y':
                if (!strcmp(optarg, "1") || !strcmp(optarg, " 1")){
                    g_conf.open_debug_log = true;
                } else {
                    g_conf.open_debug_log = false;
                }
                break;
            default:
                print_help();
                return 0;
        }
    }

    // ignore the PIPE broken signal
    signal(SIGPIPE, SIG_IGN);

    // init
    if (init() < 0) {
        WRITE_LOG(UL_LOG_WARNING, "Can't init. ");
        uninit();
        return -1;
    }

    // input command line debug
    char command_line[LINE_SIZE];
    uint32_t start_idx = 0;
    for (int i = 0; i < argc; i++) {
        snprintf(command_line + start_idx, sizeof(command_line) - start_idx, "%s ", argv[i]);
        start_idx = strlen(command_line);
        if (start_idx >= sizeof(command_line) - 1) {
            WRITE_LOG(UL_LOG_WARNING, "command line over length, truncate it to %d", LINE_SIZE);
            break;
        }
    }
    WRITE_LOG(UL_LOG_DEBUG, "command line: %s", command_line);

    // notification
    fprintf(stderr, "======%s======\n\n", g_conf.program_started_symbol);
    fflush(stderr);

    if (!g_conf.is_test_mode) {
        // start thread
        pthread_t* workingthr_array = (pthread_t*)malloc(sizeof(pthread_t*)*g_conf.thread_num);
        for (int i = 0; i < g_conf.thread_num; i++) {
            ul_pthread_create(&(workingthr_array[i]), NULL, imastester_core, NULL);
        }

        // join
        for (int i = 0; i < g_conf.thread_num; i++) {
            ul_pthread_join(workingthr_array[i], NULL);
        }
        free(workingthr_array);
    } else {
        rebuild_conn();
    }

    // uninit
    uninit();

    return 0;
}

/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
