#ifndef IMAS_DEF_H_INCLUDED
#define IMAS_DEF_H_INCLUDED

/*
 *	这个文件将来也要push到im-lib中。
 */

//#define MAX_BUFF_SIZE       (64 * 4 * 1024) // 64 * 4K buffer 长度
#define EMPTY_STRING	""
#define MAX_SRCID_RANGE	4096
#define MAX_TAG_LEN		32
#define MAX_UINT_STR_LEN        40
#define MAX_ASP_LOG_LEN 12288  // 12k
#define MAX_ASP_PRES_LEN (4096 * 6)  //增加session

#define IMAS_STRPOOL2_CAP   (2048 * 4 * 1024) // 2048*4 K strpool2 线程字符串池

#define AS_BS_REQ_VERSION	1
#define AS_BS_RES_VERSION	1
#define AS_BS_REQ_NEW_VERSION	2
#define AS_BS_RES_NEW_VERSION	2
#define CS_REQ_NEW_VERSION 2
static const uint32_t AS_CS_IF_VERSION = 1;  /**< 与ns-garden一样定义为1 >*/ 
static const uint32_t NETWORK_B_MASK = 0xFFFF0000;

#define HTML_SPEC_LT_SYM	"&lt;"
#define HTML_SPEC_GT_SYM	"&gt;"
#define HTML_SPEC_AND_SYM	"&amp;"
#define SPEC_LT_SYM	"<"
#define SPEC_GT_SYM	">"
#define SPEC_AND_SYM	"&"
// @brief url中各通配符标识
#define URL_WILDCARD_QUERY      "{query}" // for nks ads
#define URL_WILDCARD_KW         "{keywordid}"
#define URL_WILDCARD_IDEA       "{creative}"
#define URL_WILDCARD_TYPE       "{mediatype}"
#define URL_WILDCARD_DOM        "{placement}"
#define URL_WILDCARD_WMATCH     "{wmatch}"
#define URL_WILDCARD_ABTEST     "{abtest}"
#define URL_FC_MEDIA_TYPE       "1"
#define URL_WILDCARD_WOS        "{pa_wos}"  // for nks ads
#define URL_WILDCARD_WNETTYPE   "{pa_wnettype}" // for nks ads
#define DYNAMIC_IDEA_TAG        "{dongtai}"
#define URL_WILDCARD_MATCHTYPE  "{matchtype}"
#define URL_WILDCARD_ADPOSITION "{adposition}"
#define URL_WILDCARD_PAGENUM    "{pagenum}"

#define PC_PP_POSITION      "cl"
#define PC_PPIM_POSITION    "clg"
#define PC_IM_POSITION      "cr"
#define WISE_PPIM_POSITION  "mt"
#define WISE_IM_POSITION    "mb"

#define DEBUG_MAGICNUM 359		//DEBUG 5个字母的ascii码求和

// 定义imas中常用的字符串数组长度 替换ullib库中不可控的LINE_SIZE [add by zouyang]
#define IMAS_LINE_SIZE 2048

// 定义文字链广告mt
#define TEXT_ADV_MT_ID 888

const static double PLUTO_URLS_CORRE_DEFAULT_Q = -1000; // pluto urls相关性默认值

const static uint32_t PC_DYNAMIC_IDEA_WORD_STYLENO = 2032;
const static uint32_t ATTRIBUTE_STYLE_MTID         = 2039;
const static uint32_t WISE_ATTRIBUTE_STYLE_MTID    = 2046;
const static uint32_t PC_DYNAMIC_TAG_STYLE_MTID    = 2042;  // pc tag子链样式
const static uint32_t WISE_DYNAMIC_TAG_STYLE_MTID  = 2043;  // wise tag子链样式
static const uint32_t MT_NAVIGATION_PA = 3011;     // pa的导航新样式广告的mtid
static const uint32_t MT_PIC_NAVIGATION_PA = 3015;     // 图文+导航mtid
static const uint32_t MT_WISE_NAVIGATION_PA = 3017;    // 无线导航
static const uint32_t MT_WISE_UP_PLA = 3121;           // 无线多客户pla 单图
static const uint32_t MT_LEFT_PLA = 3116;              // pc多客户pla 单图
static const uint32_t MT_WISE_BOARD_PLA = 3210;        // 无线面板多客户pla 单图
static const uint32_t MT_LEFT_MULTI_PLA = 3120;        // pc单客户pla 多图
static const uint32_t MT_HOT_PLA = 3124;               // pc热点橱窗
static const uint32_t MT_WISE_MULTI_PLA = 3138;        // 无线单客户pla 多图
static const uint32_t MT_WISE_UP_LIST_PLA = 3221;      // 无线图文列表(3121数组)
static const uint32_t MT_WISE_BOARD_MULTI_PLA = 3211;  // 无线面板单客户pla 多图
static const uint32_t MT_LEFT_PLA_ARRAY = 31161;       // 3116数组 虚拟mt

const static char DYNAMIC_JSON_BEGIN[] = "{\"item\":[";
const static char DYNAMIC_JSON_END[] = "],\"mt\":2032}";
const static char ATTRIBUTE_JSON_BEGIN[] = "{\"item\":[";
const static char ATTRIBUTE_JSON_END[] = "],\"mt\":2039}";

static const char URL_FTITLE[] = "ftitle=";
static const char URL_STITLE[] = "stitle=";
static const char URL_FTIME[] = "ftime=";
static const char URL_FURL[] = "furl=";
static const char URL_DELIM = '&';
static const char URL_FURL_DELIM = ':';
static const char URL_RLIST[] = "rlist=";
static const char URL_RLIST_DELIM = ',';
static const char URL_RLIST_FTIME_DELIM = '@';
static const char URL_ADID[] = "adid=";

const static char PS_CTR_Q[] = "/asq/ps/ctr/predict"; 
const static char BID_CTR_Q[] = "/asq/bid/ctr/predict";
const static char WISE_CTR_Q[] = "/asq/wise/ctr";
const static char CTR_PERSONAL_Q_NAME[] = "personal_q";

enum {
    PC_TOP_SLOTS_SRC = 0,
    WISE_TOP_SLOTS_SRC = 1,
};
  
#endif

/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
