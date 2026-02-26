/***************************************************************************
 * 
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file /home/fangyanwu/work_dir/feedas_bcloud/app/ecom/feed/feedas/include/feedas_utils.c
 * @author fangyanwu(com@baidu.com)
 * @date 2016/12/02 09:17:49
 * @brief 
 *  
 **/

#include "control_header.idl.h"
#include "feedas_utils.h"
#include "common_data_struct.h"
#include "base/string_splitter.h"
#include "feedas_adv_data.h"
#include "ul_sign.h"
#include <uln_sign_murmur.h>
#include <base/string_printf.h>
#include <base/strings/string_piece.h>
#include <base/strings/string_util.h>
#include "random"
#include "ul_ccode.h"
#include "uconv.h"
#include "feedas_dict.h"
#include "feedas_thread_data.h"
#include "url_parameter.h"
#include "time.h"
#include "feedas_lib_md5.h"
#include "pb_to_json.h"

namespace feed {
namespace feedas {

//ovlexp路径参数所在模块
static const char* OVLEXP_PATH_MODULE_NAME = "platform";

//gauss分布的最大循环次数
static uint32_t MAX_CIRCLE_TIMES = 100000;
static const uint32_t MAX_MEG_LIST_SIZE = 1000;

//gama分布最小阈值
static double D_MIN = 1e-8;

const char* product_id_to_string(uint64_t product_id) {
    switch (product_id) {
    case PRODUCT_ID_DEFAULT: 
        return "default";
    case PRODUCT_ID_FEED_ALL:
        return "feed";
    case PRODUCT_ID_FEED_SHOUBAI:
        return "feed_shoubai";
    case PRODUCT_ID_FEED_WAP:
        return "feed_wap";
    case PRODUCT_ID_FEED_SHOUBAI_PB:
        return "feed_shoubai_pb";
    case PRODUCT_ID_FEED_SHOUBAI_SHIPIN_PB:
        return "feed_shoubai_shipin_pb";
    case PRODUCT_ID_PA_ALL:
        return "pamixer";
    case PRODUCT_ID_PA_SHOUBAI:
        return "pamixer_shoubai";
    case PRODUCT_ID_PA_WAP:
        return "pamixer_wap";
    case PRODUCT_ID_PA_SHOUBAI_PB:
        return "pamixer_shoubai_pb";
    case PRODUCT_ID_PA_SHOUBAI_SHIPIN_PB:
        return "pamixer_shoubai_shipin_pb";
    case PRODUCT_ID_APP_TIEBA_FRS:
        return "app_tieba_frs";
    case PRODUCT_ID_APP_TIEBA_PB:
        return "app_tieba_pb";
    case PRODUCT_ID_WAP_TIEBA_FRS:
        return "wap_tieba_frs";
    case PRODUCT_ID_WAP_TIEBA_PB:
        return "wap_tieba_pb";
    case PRODUCT_ID_FEED_BROWSER:
        return "feed_browser";
    case PRODUCT_ID_PC_TIEBA_FRS:
        return "pc_tieba_frs";
    case PRODUCT_ID_PC_TIEBA_PB:
        return "pc_tieba_pb";
    case PRODUCT_ID_APP_TIEBA_HOME:
        return "app_tieba_home";
    case PRODUCT_ID_FEED_WAP_TUJI:
        return "feed_wap_tuji";
    case PRODUCT_ID_APP_HUICHUAN:
        return "feed_app_huichuan";
    case PRODUCT_ID_WAP_HUICHUAN:
        return "feed_wap_huichuan";
    case PRODUCT_ID_GD_ALL:
        return "geed";
    case PRODUCT_ID_GD_SHOUBAI:
        return "geed_shoubai";
    case PRODUCT_ID_GD_WAP:
        return "geed_wap";
    case PRODUCT_ID_GD_SHOUBAI_PB:
        return "geed_shoubai_pb";
    case PRODUCT_ID_GD_APP_TIEBA_FRS:
        return "geed_app_tieba_frs";
    case PRODUCT_ID_GD_APP_TIEBA_PB:
        return "geed_app_tieba_pb";
    case PRODUCT_ID_GD_WAP_TIEBA_FRS:
        return "geed_wap_tieba_frs";
    case PRODUCT_ID_GD_WAP_TIEBA_PB:
        return "geed_wap_tieba_pb";
    case PRODUCT_ID_GD_BROWSER:
        return "geed_browser";
    case PRODUCT_ID_GD_PC_TIEBA_FRS:
        return "geed_pc_tieba_frs";
    case PRODUCT_ID_GD_PC_TIEBA_PB:
        return "geed_pc_tieba_pb";
    case PRODUCT_ID_GD_SHOUBAI_SHIPIN_PB:
        return "geed_shoubai_shipin_pb";
    case PRODUCT_ID_GD_APP_TIEBA_HOME:
        return "geed_app_tieba_home";
    }
    CWARNING_LOG("unknown product_id[%lu]", product_id);
    return "unknown";
}

const char* get_ip(int fd, char* ipstr, size_t len) 
{
    if (INET_ADDRSTRLEN > len) {
        return "";
    }

    in_addr in;
    sockaddr_in addr;
    socklen_t addr_len = sizeof(sockaddr_in);
    int ret = ul_getpeername(fd, (sockaddr*)&addr, &addr_len);
    if (ret < 0) {
        CWARNING_LOG("getpeername failed, errno=%m");
        return "";
    }
    in.s_addr = addr.sin_addr.s_addr;
    if (inet_ntop(AF_INET, &in, ipstr, INET_ADDRSTRLEN) != NULL) {
        //在ipstr末尾加0，保证字符串打印等
        ipstr[INET_ADDRSTRLEN - 1] = 0;
        return ipstr;
    } else {
        CWARNING_LOG("get ip failed, errno=%m");
        return "";
    }
}


uint64_t get_us_time()
{
    struct timeval current_time_t;
    gettimeofday(&current_time_t, NULL);
    uint64_t us_time = static_cast<uint64_t>(current_time_t.tv_sec * 1000 * 1000
            + current_time_t.tv_usec);
    return us_time;
}

static unsigned _crc_32_tab[] = {
    0x00000000L, 0x77073096L, 0xee0e612cL, 0x990951baL, 0x076dc419L,
    0x706af48fL, 0xe963a535L, 0x9e6495a3L, 0x0edb8832L, 0x79dcb8a4L,
    0xe0d5e91eL, 0x97d2d988L, 0x09b64c2bL, 0x7eb17cbdL, 0xe7b82d07L,
    0x90bf1d91L, 0x1db71064L, 0x6ab020f2L, 0xf3b97148L, 0x84be41deL,
    0x1adad47dL, 0x6ddde4ebL, 0xf4d4b551L, 0x83d385c7L, 0x136c9856L,
    0x646ba8c0L, 0xfd62f97aL, 0x8a65c9ecL, 0x14015c4fL, 0x63066cd9L,
    0xfa0f3d63L, 0x8d080df5L, 0x3b6e20c8L, 0x4c69105eL, 0xd56041e4L,
    0xa2677172L, 0x3c03e4d1L, 0x4b04d447L, 0xd20d85fdL, 0xa50ab56bL,
    0x35b5a8faL, 0x42b2986cL, 0xdbbbc9d6L, 0xacbcf940L, 0x32d86ce3L,
    0x45df5c75L, 0xdcd60dcfL, 0xabd13d59L, 0x26d930acL, 0x51de003aL,
    0xc8d75180L, 0xbfd06116L, 0x21b4f4b5L, 0x56b3c423L, 0xcfba9599L,
    0xb8bda50fL, 0x2802b89eL, 0x5f058808L, 0xc60cd9b2L, 0xb10be924L,
    0x2f6f7c87L, 0x58684c11L, 0xc1611dabL, 0xb6662d3dL, 0x76dc4190L,
    0x01db7106L, 0x98d220bcL, 0xefd5102aL, 0x71b18589L, 0x06b6b51fL,
    0x9fbfe4a5L, 0xe8b8d433L, 0x7807c9a2L, 0x0f00f934L, 0x9609a88eL,
    0xe10e9818L, 0x7f6a0dbbL, 0x086d3d2dL, 0x91646c97L, 0xe6635c01L,
    0x6b6b51f4L, 0x1c6c6162L, 0x856530d8L, 0xf262004eL, 0x6c0695edL,
    0x1b01a57bL, 0x8208f4c1L, 0xf50fc457L, 0x65b0d9c6L, 0x12b7e950L,
    0x8bbeb8eaL, 0xfcb9887cL, 0x62dd1ddfL, 0x15da2d49L, 0x8cd37cf3L,
    0xfbd44c65L, 0x4db26158L, 0x3ab551ceL, 0xa3bc0074L, 0xd4bb30e2L,
    0x4adfa541L, 0x3dd895d7L, 0xa4d1c46dL, 0xd3d6f4fbL, 0x4369e96aL,
    0x346ed9fcL, 0xad678846L, 0xda60b8d0L, 0x44042d73L, 0x33031de5L,
    0xaa0a4c5fL, 0xdd0d7cc9L, 0x5005713cL, 0x270241aaL, 0xbe0b1010L,
    0xc90c2086L, 0x5768b525L, 0x206f85b3L, 0xb966d409L, 0xce61e49fL,
    0x5edef90eL, 0x29d9c998L, 0xb0d09822L, 0xc7d7a8b4L, 0x59b33d17L,
    0x2eb40d81L, 0xb7bd5c3bL, 0xc0ba6cadL, 0xedb88320L, 0x9abfb3b6L,
    0x03b6e20cL, 0x74b1d29aL, 0xead54739L, 0x9dd277afL, 0x04db2615L,
    0x73dc1683L, 0xe3630b12L, 0x94643b84L, 0x0d6d6a3eL, 0x7a6a5aa8L,
    0xe40ecf0bL, 0x9309ff9dL, 0x0a00ae27L, 0x7d079eb1L, 0xf00f9344L,
    0x8708a3d2L, 0x1e01f268L, 0x6906c2feL, 0xf762575dL, 0x806567cbL,
    0x196c3671L, 0x6e6b06e7L, 0xfed41b76L, 0x89d32be0L, 0x10da7a5aL,
    0x67dd4accL, 0xf9b9df6fL, 0x8ebeeff9L, 0x17b7be43L, 0x60b08ed5L,
    0xd6d6a3e8L, 0xa1d1937eL, 0x38d8c2c4L, 0x4fdff252L, 0xd1bb67f1L,
    0xa6bc5767L, 0x3fb506ddL, 0x48b2364bL, 0xd80d2bdaL, 0xaf0a1b4cL,
    0x36034af6L, 0x41047a60L, 0xdf60efc3L, 0xa867df55L, 0x316e8eefL,
    0x4669be79L, 0xcb61b38cL, 0xbc66831aL, 0x256fd2a0L, 0x5268e236L,
    0xcc0c7795L, 0xbb0b4703L, 0x220216b9L, 0x5505262fL, 0xc5ba3bbeL,
    0xb2bd0b28L, 0x2bb45a92L, 0x5cb36a04L, 0xc2d7ffa7L, 0xb5d0cf31L,
    0x2cd99e8bL, 0x5bdeae1dL, 0x9b64c2b0L, 0xec63f226L, 0x756aa39cL,
    0x026d930aL, 0x9c0906a9L, 0xeb0e363fL, 0x72076785L, 0x05005713L,
    0x95bf4a82L, 0xe2b87a14L, 0x7bb12baeL, 0x0cb61b38L, 0x92d28e9bL,
    0xe5d5be0dL, 0x7cdcefb7L, 0x0bdbdf21L, 0x86d3d2d4L, 0xf1d4e242L,
    0x68ddb3f8L, 0x1fda836eL, 0x81be16cdL, 0xf6b9265bL, 0x6fb077e1L,
    0x18b74777L, 0x88085ae6L, 0xff0f6a70L, 0x66063bcaL, 0x11010b5cL,
    0x8f659effL, 0xf862ae69L, 0x616bffd3L, 0x166ccf45L, 0xa00ae278L,
    0xd70dd2eeL, 0x4e048354L, 0x3903b3c2L, 0xa7672661L, 0xd06016f7L,
    0x4969474dL, 0x3e6e77dbL, 0xaed16a4aL, 0xd9d65adcL, 0x40df0b66L,
    0x37d83bf0L, 0xa9bcae53L, 0xdebb9ec5L, 0x47b2cf7fL, 0x30b5ffe9L,
    0xbdbdf21cL, 0xcabac28aL, 0x53b39330L, 0x24b4a3a6L, 0xbad03605L,
    0xcdd70693L, 0x54de5729L, 0x23d967bfL, 0xb3667a2eL, 0xc4614ab8L,
    0x5d681b02L, 0x2a6f2b94L, 0xb40bbe37L, 0xc30c8ea1L, 0x5a05df1bL,
    0x2d02ef8dL
};

uint32_t rcv_url_crc32(char* s, int len)
{
    register unsigned c;
    unsigned crc = (unsigned) 0xffffffffUL;

    if (s == NULL) {
        c = 0xffffffffUL;
    } else {
        c = crc;
        if (len > 0) {
            do {
                c = _crc_32_tab[((int) c ^ (*s++)) & 0xff] ^ (c >> 8);
            } while ((--len) > 0);
        }
    }
    crc = c;

    return c ^ 0xffffffffUL;
}

u_int_16 url_crc32(char* s, int len) {
    register unsigned c = 0;
    unsigned int crc = (unsigned int) 0xffffffffU;
    u_int_32 res = 0;

    if (s == NULL) {
        c = 0xffffffffU;
    } else {
        c = crc;
        if (len > 0) {
            do {
                c = _crc_32_tab[((int) c ^ (*s++)) & 0xff] ^ (c >> 8);
            } while ((--len) > 0);
        }
    }
    crc = c;
    res = c ^ 0xffffffffU;
    return (u_int_16)((res >> 16) ^ res);
}

int _strcmp(const void* l, const void* r)
{
    if (l == NULL || *(const char**)l == NULL) {
        return -1;
    } else if (r == NULL || *(const char**)r == NULL) {
        return 1;
    } else {
        return strcmp(*(const char**)l, *(const char**)r);
    }
}

std::string format_timestamp(uint64_t ts) {
    time_t t;
    struct tm *p;
    t = ts;
    p = gmtime(&t);
    char s[100];
    strftime(s, sizeof(s), "%Y%m%d-%H:%M:%S", p);

    return std::string(s);
}

float get_duration(timeval st, timeval ed) {
    float time_use = (ed.tv_sec - st.tv_sec) * 1000000 
            + (ed.tv_usec - st.tv_usec);
    return time_use;
}

int cat_all_expids(const control_header::ovlexp_t* ovlexp, 
        char* outbuf, size_t size, char split_char)
{

    if (ovlexp == NULL || outbuf == NULL) {
        CWARNING_LOG("null-ptr error.");
        return -1;
    }

    try {
        const int expid_num = ovlexp->exp_ids_size();
        if (expid_num <= 0) {
            CDEBUG_LOG("no exp_ids in ovlexp.");
            *outbuf = '\0';
            return 0;
        }

        static const int MAX_EXPID_NUM = 1024;
        const char* expids[MAX_EXPID_NUM];

        if (expid_num > MAX_EXPID_NUM) {
            CWARNING_LOG("too many expids(%d).", expid_num);
            return -1;
        }
        for (int p = 0; p < expid_num; ++p) {
            expids[p] = ovlexp->exp_ids(p);
        }

        qsort(expids, expid_num, sizeof(expids[0]), _strcmp);

        int outidx = 0;
        for (int i = 0; i < expid_num - 1; ++i) {
            if (expids[i] == NULL) {
                CWARNING_LOG("exp_ids null_ptr error");
                return -1;
            }
            int len = snprintf(outbuf + outidx, size - outidx, "%s%c", expids[i], split_char);

            if (len < 0 || len >= size - outidx) {
                CWARNING_LOG("cat_expid snprintf error");
                return -1;
            }
            outidx += len;
        }

        int len = snprintf(outbuf + outidx, size - outidx, "%s", expids[expid_num - 1]);

        if (len < 0 || len >= size - outidx) {
            CWARNING_LOG("cat_expid snprintf error");
            return -1;
        }
        return 0;
    } catch (bsl::Exception& e) {
        CWARNING_LOG("bsl exception:%s", e.what());
        return -1;
    }
    return 0;
}

const char* get_exp_route(control_header::lvlexp_t* lvlexp_info, const char* plat_name) {
     
    size_t routes_size = lvlexp_info->routes_size();
    for (size_t idx = 0; idx < routes_size; ++idx) {
        const  control_header::route_t& route_info = lvlexp_info->routes(idx); 
        if (strcmp(route_info.communication_name(), plat_name) == 0) {
            return route_info.expect_route_path();
        }
    }
    return NULL;
}

const char* get_exp_route(control_header::ovlexp_t* ovlexp_info, const char* plat_name) {
    if (ovlexp_info == NULL || plat_name == NULL) {
        CWARNING_LOG("ovlexp_info or plat_name is null");
        return NULL;
    }

    size_t module_params_size = ovlexp_info->module_params_size();
    for (size_t idx = 0; idx < module_params_size; ++idx) {
        const control_header::module_param_t& module_param_info = ovlexp_info->module_params(idx);

        if (strncmp(module_param_info.module_name(), OVLEXP_PATH_MODULE_NAME,
                    strlen(OVLEXP_PATH_MODULE_NAME)) == 0) {
            size_t params_size = module_param_info.params_size();
            for (size_t p_idx = 0; p_idx < params_size; ++p_idx) {
                const control_header::ovlexp_param_t& ovlexp_param_info =
                    module_param_info.params(p_idx);
                if (strncmp(ovlexp_param_info.name(), plat_name, strlen(plat_name)) == 0) {
                    CDEBUG_LOG("plat_name[%s] get ovlexp route[%s]",
                            plat_name, ovlexp_param_info.value());
                    return ovlexp_param_info.value();
                }
            }
        }
    }

    return NULL;
}

const char* get_exp_route(control_header::ovlexp_t* ovlexp_info, const char* plat_name,
        const char* model_name) {
    if (ovlexp_info == NULL || plat_name == NULL || model_name == NULL) {
        CWARNING_LOG("ovlexp_info , plat_name or model_name is null");
        return NULL;
    }

    size_t module_params_size = ovlexp_info->module_params_size();
    for (size_t idx = 0; idx < module_params_size; ++idx) {
        const control_header::module_param_t& module_param_info = ovlexp_info->module_params(idx);

        if (strncmp(module_param_info.module_name(), model_name,
                    strlen(model_name)) == 0) {
            size_t params_size = module_param_info.params_size();
            for (size_t p_idx = 0; p_idx < params_size; ++p_idx) {
                const control_header::ovlexp_param_t& ovlexp_param_info =
                    module_param_info.params(p_idx);
                if (strncmp(ovlexp_param_info.name(), plat_name, strlen(plat_name)) == 0) {
                    CDEBUG_LOG("plat_name[%s] get ovlexp route[%s]",
                            plat_name, ovlexp_param_info.value());
                    return ovlexp_param_info.value();
                }
            }
        }
    }

    return NULL;
}

// 判断空字符串
const char* null_str(char* s) {
    return s ? s : "";
}

void record_predictor_request(std::map<std::string, uint32_t>& predictor_records,
        std::string q_name,
        uint32_t adv_num) {
    if (predictor_records.find(q_name) == predictor_records.end()) {
        predictor_records[q_name] = adv_num;
    } else {
        predictor_records[q_name] += adv_num;
    }
}

int remove_end_half_chinese_char(char* p_str)
{
    if (NULL == p_str) {
        CDEBUG_LOG("p_str is null.");
        return -1;
    }

    unsigned char* str = reinterpret_cast<unsigned char*>(p_str);
    int str_pos = 0;
    int end_pos = -1;

    while ('\0' != str[str_pos]) {
        //非半个汉字
        if (!is_first_half_chinese(str[str_pos])) {
            end_pos = -1;
            str_pos++;
            continue;
        }
        //半个汉字，正常
        if ('\0' != str[str_pos + 1] && !is_bad_half_chinese(str[str_pos], str[str_pos + 1])) {
            end_pos = -1;
            str_pos += 2;
            continue;
        }
        //半个汉字，异常
        if (end_pos == -1) {
            end_pos = str_pos;
        }
        str_pos++;
    }

    if (end_pos != -1) {
        str[end_pos] = '\0';
        str_pos = end_pos;
    }
    return str_pos;
}

bool is_first_half_chinese(unsigned char ch)
{
    return (ch >= 0x81 && ch <= 0xfe);
}

bool is_second_half_chinese(unsigned char ch)
{
    return (ch >= 0x40 && ch <= 0xfe && ch != 0x7f);
}

bool is_bad_half_chinese(unsigned char ch0, unsigned char ch1)
{
    if (is_first_half_chinese(ch0)) {
        if (!is_second_half_chinese(ch1)) {
            return true;
        }
    }
    return false;
}

const char *hex2string(const unsigned char *src, size_t src_len, char *dest, size_t dest_len) {
    static const char CHARMAP[] = "0123456789abcdef";
    if ((src_len << 1) >= dest_len) {
        return nullptr;
    }
    size_t j = 0;
    for (size_t i = 0; i < src_len && j + 1 < dest_len; ++i) {
        unsigned char v = src[i];
        dest[j] = CHARMAP[(v >> 4) & 0x0F];
        dest[++j] = CHARMAP[v & 0x0F];
        ++j;
    }
    dest[j] = '\0';
    return dest;
}
//HMAC_SHA256加密算法
bool gen_hmac_sha256(const std::string& data, const std::string& key, std::string &out) {
    unsigned char md[EVP_MAX_MD_SIZE];
    unsigned int md_len = 0;
    void *ret = HMAC(EVP_sha256(),
        (const unsigned char *) key.c_str(), key.size(),
        (const unsigned char *) data.c_str(), data.size(),
        md, &md_len);
    if (ret) {
        char dest[EVP_MAX_MD_SIZE * 2 + 2];
        out.clear();
        out = hex2string(md, md_len, dest, sizeof(dest));
        return true;
    }
    return false;
}
//rsa算法加密
bool gen_RSA_str(const std::string& data, const std::string& private_key, std::string &out) {
    CDEBUG_LOG("RSA encrypt input: [%s]", data.c_str());
    BIO *keybio = BIO_new_mem_buf((unsigned char *)private_key.c_str(), -1); 
    RSA* rsa = RSA_new();
    rsa = PEM_read_bio_RSAPrivateKey(keybio, &rsa, NULL, NULL);
    if (!rsa) {
        BIO_free_all(keybio);
        CDEBUG_LOG("PEM_read_bio_RSAPrivateKey fail");
        return false;
    }
    int len = RSA_size(rsa);  
    char *encryptedText = (char *)malloc(len + 1);  
    memset(encryptedText, 0, len + 1);  
    
    //加密
    int ret = RSA_private_encrypt(data.length(), (const unsigned char*)data.c_str(), 
            (unsigned char*)encryptedText, rsa, RSA_PKCS1_PADDING);  
    if (ret<0) {
        CDEBUG_LOG("encryptedText fail");
        return false;
    }
    std::string rsa_res = std::string(encryptedText, ret);  
    free(encryptedText);  
    BIO_free_all(keybio);  
    RSA_free(rsa);           
    CDEBUG_LOG("RSA_private_sign success rsa_res[%s]", rsa_res.c_str());
     //base64_encode
    std::string base64_encoded_res = "";
    base::Base64Encode(rsa_res, &base64_encoded_res);
    CDEBUG_LOG("sha256withRSA final base64_encoded_res[%s]", base64_encoded_res.c_str());   
    out = base64_encoded_res;
    return true;
}

// 计算组合数C[n, m], m,n不要太大
int cal_c_m_n(int n, int m) {
    if (n < m || n <= 0 || m < 0) {
        return 0;
    }
    if (m > n / 2) { //根据组合公式，可以减少枚举量 
        m = n - m;
    }
    int a = 1, b = 1;
    for (int i = 1; i <= m; i++)//顺序进行m次运算 
    {
        a *= n + 1 - i;//计算前i项运算结果的分子a和分母 b 
        b *= i;
        if (b == 0) {
            return -1;
        }
        if (a % b == 0)
        {
            a /= b;
            b = 1;
        }
    }
    if (b == 0) {
        return -1;
    }
    return a / b;
}

// 均匀随机产生[a,b)范围内的n个不同随机数
int gen_random_num_inrange(
        int n, 
        int a, 
        int b,
        std::vector<int32_t> & result) {
    if (n <= 0 || a < 0 || b <= 0 || (a + n) > b) {
        CDEBUG_LOG("input invalid argv n [%d], a [%d], b[%d]", n, a, b);
        return -1;
    }
    CDEBUG_LOG("input n [%d], a [%d], b[%d]", n, a, b);
    result.clear();
    int right = b;   
    while (n) {
        int rand_val = rand() % (right - a) + a; //生成[a,b)的随机数
        if (FLAGS_bda_test) {
            int rand_data = floor(1.0 / 3 * (right - a));
            rand_val = rand_data % (right -a) + a; 
        }
        vector<int32_t>::iterator it = find(result.begin(), result.end(), rand_val);
        if (it != result.end()) { // 出现重复随机数
            int idx = it - result.begin();
            CDEBUG_LOG("ori random val [%d] have appeared", rand_val);
            rand_val = b - idx - 1;
            CDEBUG_LOG("replaced by [%d]", rand_val);
        }
        if (rand_val < a || rand_val >= b) {
            CDEBUG_LOG("generate illegal rand_val [%d] in range [%d, %d)", rand_val, a, b);
            return -1;
        }
        result.push_back(rand_val);
        n--;
        right--;
    }
    sort(result.begin(), result.end()); 
    return 0;
}

//只要当前bsl::big_str包含config_str的里的用逗号分隔的任何一项就返回true
bool is_contain_config_strings(const bsl::string& big_str, const std::string& config_str, char split_params = ',') {
    if (big_str.empty() || config_str.empty()) {
        return false;
    }
    try {
        const char* the_string_to_split = config_str.c_str();
        base::StringPiece big_str_piece(big_str.c_str());

        for (base::StringSplitter s(the_string_to_split, split_params); s; ++s) {
            base::StringPiece str(s.field(), s.length());
            
            if (big_str_piece.find(str) != base::StringPiece::npos) {
                CDEBUG_LOG("big_str:%s contains %s of config_str:%s", 
                    big_str.c_str(), str.as_string().c_str(), config_str.c_str());
                return true;
            } else {
                CDEBUG_LOG("big_str:%s not contains %s of config_str:%s", 
                    big_str.c_str(), str.as_string().c_str(), config_str.c_str());
            }
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }
    return false;
}

//只要当前std::big_str包含config_str的里的用逗号分隔的任何一项就返回true
bool is_contain_config_strings(const std::string& big_str, const std::string& config_str, char split_params = ',') {
    if (big_str.empty() || config_str.empty()) {
        return false;
    }
    try {
        const char* the_string_to_split = config_str.c_str();
        base::StringPiece big_str_piece(big_str);

        for (base::StringSplitter s(the_string_to_split, split_params); s; ++s) {
            base::StringPiece str(s.field(), s.length());
            
            if (big_str_piece.find(str) != base::StringPiece::npos) {
                CDEBUG_LOG("big_str:%s contains %s of config_str:%s", 
                    big_str.c_str(), str.as_string().c_str(), config_str.c_str());
                return true;
            } else {
                CDEBUG_LOG("big_str:%s not contains %s of config_str:%s", 
                    big_str.c_str(), str.as_string().c_str(), config_str.c_str());
            }
        }
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }
    return false;
}

//只要当前char* big_str包含config_str的里的用逗号分隔的任何一项就返回true
bool is_contain_config_strings(const char* big_str, const std::string& config_str, char split_params = ',') {
    if (big_str == NULL || config_str.empty()) {
        return false;
    }
    try {
        const char* the_string_to_split = config_str.c_str();
        base::StringPiece big_str_piece(big_str);

        for (base::StringSplitter s(the_string_to_split, split_params); s; ++s) {
            base::StringPiece str(s.field(), s.length());
            
            if (big_str_piece.find(str) != base::StringPiece::npos) {
                CDEBUG_LOG("big_str:%s contains %s of config_str:%s", 
                    big_str, str.as_string().c_str(), config_str.c_str());
                return true;
            } else {
                CDEBUG_LOG("big_str:%s not contains %s of config_str:%s", 
                    big_str, str.as_string().c_str(), config_str.c_str());
            }
        }
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }
    return false;
}
bool is_contain_prog_mt(const std::string& mt) {
    if (is_src_in_config(mt, PROGRAM_IDEA_STYLENO) || is_src_in_config(mt, PROGRAM_IDEA_DOWNLOAD_STYLENO)) {
        CDEBUG_LOG("mt_id[%s] contain prog mt", mt.c_str());
        return true;
    }
    CDEBUG_LOG("mt_id[%s] not contain prog mt", mt.c_str());
    return false;
}

bool is_string_in_config(const std::string& str, const char* c_str) {
    if (c_str == NULL || str.empty()) {
        return false;
    }
    try {
        const char* the_string_to_split = str.c_str();
        base::StringPiece c_str_piece(c_str);

        for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
            base::StringPiece config_str(s.field(), s.length());
            
            if (config_str == c_str_piece) {
                CDEBUG_LOG("c_str:%s is in str:%s", c_str, str.c_str());
                return true;
            }
        }
        CDEBUG_LOG("c_str:%s is not in str:%s", c_str, str.c_str());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }
    return false;
}

bool is_src_in_config(const std::string& src_list, int src_id) {
    CDEBUG_LOG("is_src_in_config : %s, src_id[%d]", src_list.c_str(), src_id);
    if (src_list.empty()) {
        CDEBUG_LOG("in param src_list is empty");
        return false;
    }

    const char* the_string_to_split = src_list.c_str();
    for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
        uint32_t config_src_id = 0;
        if (s.to_uint(&config_src_id) != 0) {
            CWARNING_LOG("Fail to parse src list:%s", the_string_to_split);
            continue;
        }
        if (config_src_id == src_id) {
            CDEBUG_LOG("config_src_id[%u], src_id[%u], true", config_src_id, src_id);
            return true;
        } else {
            CDEBUG_LOG("config_src_id[%u], src_id[%u], not equal", config_src_id, src_id);
        }
    }
    return false;
}

bool is_valid_device_id(const char* device_id) {
    if (device_id == nullptr) {
        CWARNING_LOG("device_id is null.");
        return false;
    }

    if (device_id[0] == '\0') {
        CDEBUG_LOG("device_id is empty.");
        return false;
    }

    bool is_containing_only_dashes_and_zeros = std::all_of(
            device_id, device_id + strlen(device_id), 
            [](const char& c) {return c == '0' || c == '-';});
    if (is_containing_only_dashes_and_zeros) {
        CDEBUG_LOG("device_id[%s] is invalid.", device_id);
        return false;
    }
    return true;
}

bool is_meg_in_config(const std::string& meg_list, uint32_t meg_id) {
    CDEBUG_LOG("is_meg_in_config : %s, meg_id[%d]", meg_list.c_str(), meg_id);
    if (meg_list.empty()) {
        CDEBUG_LOG("in param meg_list is empty");
        return false;
    }
    const char* the_string_to_split = meg_list.c_str();
    uint32_t index = 0;
    for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
        uint32_t config_meg_id = 0;
        if (s.to_uint(&config_meg_id) != 0) {
            CDEBUG_LOG("Fail to parse meg list:%s", the_string_to_split);
            continue;
        } 
        CDEBUG_LOG("index[%u], element[%u]", index, config_meg_id);
        if (config_meg_id == meg_id || 
            config_meg_id == (meg_id / 100) || 
            config_meg_id == (meg_id / 10000)) {
            CDEBUG_LOG("config_meg_id[%d], meg_id[%d], true", config_meg_id, meg_id);
            return true;
        } else {
            CDEBUG_LOG("config_meg_id[%d], meg_id[%d], not equal", config_meg_id, meg_id);
        }
        ++index;
    }
    return false;
}

bool is_mt_in_config(const std::string& mt_list, int mt_id) {
    CDEBUG_LOG("is_mt_in_config : %s, mt_id[%d]", mt_list.c_str(), mt_id);
    if (mt_list.empty()) {
        return false;
    }
    const char* the_string_to_split = mt_list.c_str();
    for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
        int config_mt_id = 0;
        if (s.to_int(&config_mt_id) != 0) {
            CWARNING_LOG("Fail to parse mt list:%s", the_string_to_split);
            continue;
        }
        if (config_mt_id == mt_id) {
            CDEBUG_LOG("config_mt_id[%d], mt_id[%d], true", config_mt_id, mt_id);
            return true;
        } else {
            CDEBUG_LOG("config_mt_id[%d], mt_id[%d], not equal", config_mt_id, mt_id);
        }
    }
    CDEBUG_LOG("mt_id[%d] not in conf_mt_list[%s]", mt_id, mt_list.c_str());
    return false;
}

bool parse_string_into_int_set(const std::string& para, std::set<int>& value) {
    CDEBUG_LOG("parse_string_into_int_set : %s", para.c_str());
    if (para.empty()) {
        CDEBUG_LOG("parameter is empty");
        return false;
    }
    try {
        const char* the_string_to_split = para.c_str();
        int idx = 0;
        for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
            int cur_value = 0;
            if (s.to_int(&cur_value) != 0) {
                CDEBUG_LOG("Fail to parse int list:%s", the_string_to_split);
                continue;
            }
            value.insert(cur_value);
            CDEBUG_LOG("index[%d], element[%s] converted to %d", 
                idx, std::string(s.field(), s.length()).c_str(), cur_value);
            idx += 1;
        }
    } catch (...) {
        CWARNING_LOG("parse_string_into_int_set %s gets exception", para.c_str());
        return false;
    }
    return false;
}
bool parse_string_into_uint_set(const std::string& para, std::set<uint32_t>& value) {
    CDEBUG_LOG("parse_string_into_uint_set : %s", para.c_str());
    if (para.empty()) {
        CDEBUG_LOG("parameter is empty");
        return false;
    }
    try {
        const char* the_string_to_split = para.c_str();
        int idx = 0;
        for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
            uint32_t cur_value = 0;
            if (s.to_uint(&cur_value) != 0) {
                CDEBUG_LOG("Fail to parse int list:%s", the_string_to_split);
                continue;
            }
            value.insert(cur_value);
            CDEBUG_LOG("index[%d], element[%s] converted to %u", 
                idx, std::string(s.field(), s.length()).c_str(), cur_value);
            idx += 1;
        }
    } catch (...) {
        CWARNING_LOG("parse_string_into_uint_set %s gets exception", para.c_str());
        return false;
    }
    return true;
}
bool parse_string_into_uint_unordered_set(const std::string& para, std::unordered_set<uint32_t>& value) {
    CDEBUG_LOG("parse_string_into_uint_set : %s", para.c_str());
    if (para.empty()) {
        CDEBUG_LOG("parameter is empty");
        return false;
    }
    try {
        const char* the_string_to_split = para.c_str();
        int idx = 0;
        for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
            uint32_t cur_value = 0;
            if (s.to_uint(&cur_value) != 0) {
                CDEBUG_LOG("Fail to parse int list:%s", the_string_to_split);
                continue;
            }
            value.emplace(cur_value);
            CDEBUG_LOG("index[%d], element[%s] converted to %u", 
                idx, std::string(s.field(), s.length()).c_str(), cur_value);
            idx += 1;
        }
    } catch (...) {
        CWARNING_LOG("parse_string_into_uint_set %s gets exception", para.c_str());
        return false;
    }
    return true;
}
bool parse_string_into_uint64_set(const std::string& params, std::set<uint64_t>& value) {
    if (params.empty()) {
        return false;
    }
    try {
        const char* the_string_to_split = params.c_str();
        int idx = 0;
        for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
            uint64_t cur_value = 0;
            if (s.to_ulong(&cur_value) != 0) {
                continue;
            }
            value.emplace(cur_value);
            idx += 1;
        }
    } catch (...) {
        return false;
    }
    return true;
}
bool parse_string_into_int_vector(const std::string& para, std::vector<uint32_t>& value) {
    CDEBUG_LOG("parse_string_into_int_set : %s", para.c_str());
    if (para.empty()) {
        CDEBUG_LOG("parameter is empty");
        return false;
    }
    try {
        const char* the_string_to_split = para.c_str();
        int idx = 0;
        for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
            int cur_value = 0;
            if (s.to_int(&cur_value) != 0) {
                CDEBUG_LOG("Fail to parse int list:%s", the_string_to_split);
                continue;
            }
            value.push_back(cur_value);
            CDEBUG_LOG("index[%d], element[%s] converted to %d", 
                idx, std::string(s.field(), s.length()).c_str(), cur_value);
            idx += 1;
        }
    } catch (...) {
        CWARNING_LOG("parse_string_into_int_vector %s gets exception", para.c_str());
        return false;
    }
    return true;
}

bool parse_string_into_uint64_vector(const std::string& para, std::vector<uint64_t>& value) {
    CDEBUG_LOG("parse_string_into_int_set : %s", para.c_str());
    if (para.empty()) {
        CDEBUG_LOG("parameter is empty");
        return false;
    }
    try {
        const char* the_string_to_split = para.c_str();
        int idx = 0;
        for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
            uint64_t cur_value = 0;
            if (s.to_ulong(&cur_value) != 0) {
                CDEBUG_LOG("Fail to parse int list:%s", the_string_to_split);
                continue;
            }
            value.push_back(cur_value);
            CDEBUG_LOG("index[%d], element[%s] converted to %lu", 
                idx, std::string(s.field(), s.length()).c_str(), cur_value);
            idx += 1;
        }
    } catch (...) {
        CWARNING_LOG("parse_string_into_uint64_vector %s gets exception", para.c_str());
        return false;
    }
    return true;
}

bool parse_common_str_into_uint64_vector(const char* the_string_to_split, std::vector<uint64_t>& value) {
    if (the_string_to_split == NULL) {
        CDEBUG_LOG("parameter is empty");
        return false;
    }
    CDEBUG_LOG("parse_string_into_int_set : %s", the_string_to_split);
    try {
        int idx = 0;
        for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
            uint64_t cur_value = 0;
            if (s.to_ulong(&cur_value) != 0) {
                CDEBUG_LOG("Fail to parse int list:%s", the_string_to_split);
                continue;
            }
            value.push_back(cur_value);
            CDEBUG_LOG("index[%d], element[%s] converted to %lu", 
                idx, std::string(s.field(), s.length()).c_str(), cur_value);
            idx += 1;
        }
    } catch (...) {
        CWARNING_LOG("parse_common_str_into_uint64_vector %s gets exception", the_string_to_split);
        return false;
    }
    return true;
}

bool parse_string_into_string_vector(const std::string& para, std::vector<std::string>& value) {
    CDEBUG_LOG("parse_string_into_string_set : %s", para.c_str());
    if (para.empty()) {
        CDEBUG_LOG("parameter is empty");
        return false;
    }
    try {
        const char* the_string_to_split = para.c_str();
        int idx = 0;
        for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
            value.emplace_back(s.field(), s.length());
            CDEBUG_LOG("parse_string_into_string_set index[%d], element[%s]", idx, value.back().c_str());
            idx += 1;
        }
    } catch (...) {
        CWARNING_LOG("parse_string_into_string_vector %s gets exception", para.c_str());
        return false;
    }
    return true;
}

bool parse_string_into_string_set(const std::string& para, std::set<std::string>& value) {
    CDEBUG_LOG("parse_string_into_string_set : %s", para.c_str());
    if (para.empty()) {
        CDEBUG_LOG("parameter is empty");
        return false;
    }
    try {
        const char* the_string_to_split = para.c_str();
        for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
            value.emplace(s.field(), s.length());
        }
    } catch (...) {
        CWARNING_LOG("parse_string_into_string_set %s gets exception", para.c_str());
        return false;
    }
    return true;
}

bool parse_string_into_string_vector_any_split_params(
        const std::string& para, std::vector<std::string>& value, char split_params) {
    CDEBUG_LOG("parse_string_into_string_set : %s", para.c_str());
    if (para.empty()) {
        CDEBUG_LOG("parameter is empty");
        return false;
    }
    try {
        const char* the_string_to_split = para.c_str();
        int idx = 0;
        for (base::StringSplitter s(the_string_to_split, split_params); s; ++s) {
            value.emplace_back(s.field(), s.length());
            CDEBUG_LOG("parse_string_into_string_set index[%d], element[%s]", idx, value.back().c_str());
            idx += 1;
        }
    } catch (...) {
        CWARNING_LOG("parse_string_into_string_vector %s gets exception", para.c_str());
        return false;
    }
    return true;
}

bool parse_string_into_double_vector(const std::string& para, std::vector<double>& value) {
    CDEBUG_LOG("parse_string_into_double_vec : %s", para.c_str());
    if (para.empty()) {
        CDEBUG_LOG("parameter is empty");
        return false;
    }
    try {
        const char* the_string_to_split = para.c_str();
        int idx = 0;
        for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
            double cur_value = 0;
            if (s.to_double(&cur_value) != 0) {
                CDEBUG_LOG("Fail to parse double list:%s", the_string_to_split);
                continue;
            }
            value.push_back(cur_value);
            CDEBUG_LOG("index[%d], element[%s], converted to %.2f", 
                idx, std::string(s.field(), s.length()).c_str(), cur_value);
            idx += 1;
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("parse_string_into_double_vec %s gets exception", para.c_str());
        return false;
    }
    return true;
}
bool parse_uint32_vector_into_string_withindex(const std::vector<uint32_t>& para, bsl::string& value) {
    value.clear();
    if (para.size() == 0) {
        CDEBUG_LOG("parse uint32_vector_into_string para size is 0, not need to parse");
        return true;
    }
    for (uint32_t i = 0; i < para.size(); ++i){
        if (i == 0) {
            value.appendf("%u_%u", i + 1, para[i]);
        } else {
            value.appendf(",%u_%u", i + 1, para[i]);
        }
    }
    CDEBUG_LOG("parse uint32_vector_into_string get result[%s]", value.c_str());
    return true;
}
bool parse_uint64_vector_into_string(const std::vector<uint64_t>& para, bsl::string& value) {
    value.clear();
    if (para.size() == 0) {
        CDEBUG_LOG("parse uint64_vector_into_string para size is 0, not need to parse");
        return true;
    }
    for (uint32_t i = 0; i < para.size(); ++i){
        if (i == 0) {
            value.appendf("%lu", para[i]);
        } else {
            value.appendf(",%lu", para[i]);
        }
    }
    CDEBUG_LOG("parse uint64_vector_into_string get result[%s]", value.c_str());
    return true;
}
bool parse_string_into_float_vector(const std::string& para, std::vector<float>& value) {
    CDEBUG_LOG("parse_string_into_double_vec : %s", para.c_str());
    if (para.empty()) {
        CDEBUG_LOG("parameter is empty");
        return false;
    }
    try {
        const char* the_string_to_split = para.c_str();
        int idx = 0;
        for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
            float cur_value = 0;
            if (s.to_float(&cur_value) != 0) {
                CDEBUG_LOG("Fail to parse double list:%s", the_string_to_split);
                continue;
            }
            value.push_back(cur_value);
            CDEBUG_LOG("index[%d], element[%s], converted to %.2f", 
                idx, std::string(s.field(), s.length()).c_str(), cur_value);
            idx += 1;
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("parse_string_into_double_vec %s gets exception", para.c_str());
        return false;
    }
    return true;
}

bool is_intvalue_in_config(const std::string& intvalue_list, uint32_t intvalue) {
    CDEBUG_LOG("is_intvalue_in_config : %s, intvalue[%d]", intvalue_list.c_str(), intvalue);
    if (intvalue_list.empty()) {
        CDEBUG_LOG("in param intvalue_list is empty");
        return false;
    }
    const char* the_string_to_split = intvalue_list.c_str();
    for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
        int config_intvalue = 0;
        if (s.to_int(&config_intvalue) != 0) {
            CDEBUG_LOG("Fail to parse int list:%s", the_string_to_split);
            continue;
        } 
        if (config_intvalue == intvalue) {
            CDEBUG_LOG("config_intvalue[%d], intvalue[%d], equal", config_intvalue, intvalue);
            return true;
        } else {
            CDEBUG_LOG("config_intvalue[%d], intvalue[%d], not equal", config_intvalue, intvalue);
        }
    }
    return false;
}


bool build_mt_config(std::vector<int> & mt_vector, const std::string& mt_list) {
    mt_vector.clear();
    if (mt_list.empty()) {
        return true;
    }
    try {
        const char* the_string_to_split = mt_list.c_str();
        for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
            int config_mt_id = 0;
            if (s.to_int(&config_mt_id) != 0) {
                CWARNING_LOG("Fail to parse mt list:%s", the_string_to_split);
                continue;
            }
            mt_vector.push_back(config_mt_id);
        }
    } AS_EXCEPT_CATCH(false)
    return true; 
}

bool is_mt_in_config(const std::vector<int> & mt_vector, int mt_id) {
    for (size_t i = 0; i < mt_vector.size(); ++i) {
        if (mt_vector[i] == mt_id) {
            return true;
        }
    }
    return false;
}

bool is_mt_in_config(const std::vector<uint32_t> & mt_vector, int mt_id) {
    for (size_t i = 0; i < mt_vector.size(); ++i) {
        if (mt_vector[i] == mt_id) {
            return true;
        }
    }
    return false;
}

bool is_mt_in_config(const std::vector<std::string> & mt_vector, int mt_id) {
    std::string mt_id_str = base::string_printf("%d", mt_id);
    for (size_t i = 0; i < mt_vector.size(); ++i) {
        if (mt_vector[i] == mt_id_str) {
            return true;
        }
    }
    return false;
}

uint32_t get_mt_id_by_image_type(uint32_t image_type) {
    if (image_type == BES_MT_TRANSFORM_IMAGE_TYPE_BIG) {
        return SB_WAP_BIG_PIC_STYLENO;
    } else if (image_type == BES_MT_TRANSFORM_IMAGE_TYPE_BANNER1 ||
            image_type == BES_MT_TRANSFORM_IMAGE_TYPE_BANNER2 ||
            image_type == BES_MT_TRANSFORM_IMAGE_TYPE_BANNER3) {
        return BES_BANNER;
    }
    return 0;
}

bool is_filter_id_in_config(const std::string& filter_id_list, uint32_t filter_id) {
    CDEBUG_LOG("is_filter_id_in_config : %s, filter_id[%d]", filter_id_list.c_str(), filter_id);
    if (filter_id_list.empty()) {
        CDEBUG_LOG("in param filter_mt_list is empty");
        return false;
    }
    const char* the_string_to_split = filter_id_list.c_str();
    for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
        uint32_t config_filter_id = 0;
        if (s.to_uint(&config_filter_id) != 0) {
            CWARNING_LOG("Fail to parse filter list:%s", the_string_to_split);
            continue;
        }
        if (config_filter_id == filter_id) {
            CDEBUG_LOG("config_filter_id[%u], filter_id[%u], true", config_filter_id, filter_id);
            return true;
        } else {
            CDEBUG_LOG("config_filter_id[%u], filter_id[%u], not equal", config_filter_id, filter_id);
        }
    }
    CDEBUG_LOG("filter_id[%u] not in conf_filter_list[%s]", filter_id, filter_id_list.c_str());
    return false;
}

bool is_match_type_in_config(const std::string& match_type_list, int match_type) {
    CDEBUG_LOG("is_match_type_in_config : %s, match_type[%d]", match_type_list.c_str(), match_type);
    if (match_type_list.empty()) {
        CDEBUG_LOG("in param match_type_list is empty");
        return false;
    }
    const char* the_string_to_split = match_type_list.c_str();
    for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
        int config_match_type = 0;
        if (s.to_int(&config_match_type) != 0) {
            CWARNING_LOG("Fail to parse match_type list:%s", the_string_to_split);
            continue;
        }
        if (config_match_type == match_type) {
            CDEBUG_LOG("config_match_type[%d], match_type[%d], true", config_match_type, match_type);
            return true;
        } else {
            CDEBUG_LOG("config_match_type[%d], match_type[%d], not equal", config_match_type, match_type);
        }
    }
    CDEBUG_LOG("match_type[%d] not in conf_match_type_list[%s]", match_type, match_type_list.c_str());
    return false;
}

//判断一条广告为竖版视频样式
bool is_vertical_video_mt(uint32_t mt_id) {
    if (mt_id == SB_ERECT_VIDEO_SYTLENO || mt_id == SB_ERECT_VIDEO_DOWNLOAD_STYLENO) {
        return true;
    } 
    return false;
}

//判断一条广告为横版视频样式
bool is_horizontal_video_mt(uint32_t mt_id) {
    if (mt_id == SB_WAP_BIG_PIC_VIDEO_STYLENO || mt_id == APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO) {
        return true;
    } 
    return false;
}

//判断一个程序化物料为竖版视频物料
bool is_prog_vertical_video_materiel(uint32_t etype) {
    if (etype == VIDEO_ERECT) {
        return true;
    }
    return false;
}
bool check_bt_format(const char* bt_str) {
    if (strlen(bt_str) != BT_STR_LEN) {
        return false;
    }
    for (int i = 0; i < BT_STR_LEN; ++i) {
        if (bt_str[i] < '0' || bt_str[i] > '9') {
            return false;
        }
    }
    return true;
}
bool check_ut_format(const char* ut_str) {
    if (strlen(ut_str) != UT_STR_LEN || ut_str[UT_STR_FRONT_LEN] != '.') {
        return false;
    }
    for (int i = 0; i < UT_STR_LEN; ++i) {
        if (i == UT_STR_FRONT_LEN) {
            continue;
        }
        if (ut_str[i] < '0' || ut_str[i] > '9') {
            return false;
        }
    }
    return true;
}

int replace_char_str(char* s,char replace_from,char replace_to) {
    if (s == nullptr) {
        return -1;
    }
    for (int i=0; s[i]!='\0'; ++i) {
        if (s[i] == replace_from) {
            s[i] = replace_to;
        }
    }
    return 0;
}

void load_str_to_set(std::unordered_set<uint32_t>* desc, const char* str, char split_params) {
    if (str != nullptr && str[0] != '\0') {
        for (base::StringSplitter s(str, split_params, base::SKIP_EMPTY_FIELD); bool(s); ++s) {
            uint32_t num = 0;
            if (s.to_int(&num) != -1) {
                desc->insert(num);
            }
        }
    }   
}

extern char BES_ADV_MEDIAID_DICT[];
char REPLACE_MEDIA_ID_SET[] = "replace_media_id_set";
uint64_t set_media_id_by_userid(
    advt_data_t& adv_data,
    uint64_t cur_media_id,
    uint32_t wosid,
    float rand_prob) {

    uint32_t user_id = adv_data.user_id;
    char* tu = adv_data.chargelog.tu;

    uint64_t media_id_replaced = cur_media_id;

    if (g_switches_on(skip_media_package) && adv_data.skip_media_package > 0) {
        auto res_ptr = ReplaceMediaIdSet::seek(adv_data.skip_media_package);
        if (res_ptr != nullptr && res_ptr->media_id_size() > 0) {
            uint32_t size = res_ptr->media_id_size();
            uint32_t idx = FLAGS_bda_test ? 0 : (std::rand() % res_ptr->media_id_size());
            adv_data.replaced_media_id = res_ptr->media_id(idx);
            adv_data.check_media_id = true;

            CDEBUG_LOG("userid[%u] new media_id[%u]", 
                    adv_data.user_id, adv_data.replaced_media_id);
            return adv_data.replaced_media_id;
        }
    }

    std::tuple<uint32_t, uint32_t, uint64_t, char*> keys[] = {
        {wosid, user_id, cur_media_id, tu},
        {wosid, user_id, cur_media_id, "*"},
        {0, user_id, cur_media_id, tu},
        {0, user_id, cur_media_id, "*"},
        {0, user_id, 0, tu},
    };


    
    feed::feedas::new_dict::z::BesAdvMediaIDDict::V* result = NULL;;
    if (BesAdvMediaIDDict::seek_any(keys, [&](const auto* item) {
            result = item;
            return true;
        })
    ) {

        std::vector<uint64_t> media_id_list;
        std::vector<float> prob_list;
        parse_string_into_uint64_vector(result->media_id_list().c_str(), media_id_list);
        parse_string_into_float_vector(result->probability_list().c_str(), prob_list);
        float curm_prob = 0;
        int media_id_size = media_id_list.size();
        for (int i = 0; i < prob_list.size(); i++) { 
            curm_prob += prob_list[i];
            if (curm_prob > rand_prob && i < media_id_size) {
                media_id_replaced = media_id_list[i];
                adv_data.replaced_media_id = media_id_replaced;
                CDEBUG_LOG("media_id log: userid[%u]"
                            " cur_media_id[%lu] media_id[%lu]",
                            user_id, cur_media_id, media_id_replaced
                            );
                break;
                
            }
        }

    }
    adv_data.check_media_id = true;
    return media_id_replaced;
    
}

// 判断闪投 电商店铺广告,跳过csid判断
bool is_pass_poster_csid_check(int ad_type) {
    if (ad_type == PA_PRODUCT_AD_TYPE
        || ad_type == PA_CAMPAIGN_AD_TYPE
        || ad_type == PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE
        || ad_type == PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE
        || ad_type == STORE_PRODUCT_AD_TYPE) {
            return true;
    }  
    return false;
}

bool is_sub_domain(const std::string & father, const std::string & child) {
    if (father.empty() || child.empty()) {
        return false;
    }

    CDEBUG_LOG("is_sub_domain, father[%s] child[%s]", father.c_str(), child.c_str());
    char site[MAX_SITE_LEN];
    site[0] = 0;
    if (NULL == ul_get_site_ex(child.c_str(), site, MAX_SITE_LEN)) {
        return false;
    }
    size_t site_len = strnlen(site, MAX_SITE_LEN);

    char pattern[MAX_SITE_LEN];
    pattern[0] = 0;
    if (NULL == ul_get_site_ex(father.c_str(), pattern, MAX_SITE_LEN)) {
        return false;
    }
    size_t pattern_len = strnlen(pattern, MAX_SITE_LEN);

    // 参考child比pattern短，则site不是pattern的子域。返回false
    if (site_len < pattern_len) {
        CDEBUG_LOG("is_sub_domain,false,father[%s] child[%s]", father.c_str(), child.c_str());
        return false;
    }

    size_t pos = site_len - pattern_len;
    if (0 == strncasecmp(site + pos, pattern, pattern_len) &&
            (0 == pos || '.' == site[pos - 1])) {
        // 如果site以pattern结尾，则做如下判断
        // 1. site与pattern等长，说明两者相等，认为site为pattern子域；
        // 2. site比pattern长，需要判断结尾之前的字符是否"."。若为"."，则认为
        //  site是pattern的子域；否则认为两者是不同的域。
        CDEBUG_LOG("is_sub_domain,true,father[%s] child[%s]", father.c_str(), child.c_str());
        return true;
    }

    return false;
}

int uln_get_site(const char *url, char *buf, size_t buf_len) {
    if (NULL == url || NULL == buf) {
        return -1;
    }
    uln_url_t url_info;
    uln_parse_url_without_check(url, &url_info);
    return uln_get_url_segment(&url_info, SEG_URL_HOST, buf, buf_len);
}

int compare_app_version_prefex(const char* l, const char* r){
    if (l == NULL || r == NULL || *l == '\0' || *r == '\0'){
        return 0;
    }
    
    //用flag记录字符比较结果,若碰到数字段长的优先按数据长的
    int flag = 0;
    while (1){ 
        if (*l == '\0') {
            if (*r == '\0' || *r == '.') {
                return flag;
            } else {
                return -1; //版本长优先字符比较 
            }
        } else if (*r == '\0') {
            if (*l == '.') {
                return flag;
            } else {
                return 1;
            }
        } else if (*l == '.' && *r != '.') {
            return -1;
        } else if (*l != '.' && *r == '.') {
            return 1;
        } else if (*l == '.' && *r == '.') {
            if (flag !=0) {
                return flag; 
            } else if (*(l+1) == '\0' || *(r+1) == '\0') {
                return 0;
            }
        }

        if (flag == 0) {
            if (*l > *r) {
                    flag = 1;
            }  else if (*l < *r) {
                    flag = -1;
            }
        }
        l++;
        r++;
    }
}

int trans2lower(const char *ori_str, rt_string_t & lower_str)
{
    if (nullptr == ori_str) {
        return -1;
    }
    int len = strlen(ori_str);
    for (int i = 0; i < len; i++) {
        char tmp = ori_str[i];
        if (tmp >= 'A' && tmp <= 'Z') {
            tmp = tmp - 'A' + 'a';
        }
        lower_str.append("%c", tmp);
    }
    return 0;
}

cm::Mobile_AppFlowType get_feedbes_acctype(const char *sdk_v)
{
    if (NULL == sdk_v) {
        return cm::Mobile_AppFlowType_UNKNOWN_SRC;
    }
    char tmp_buf[chargelog_field_t::MAX_CHARGELOG_FIELD_LEN] = {0};
    rt_string_t lower_sdk_v(tmp_buf, sizeof(tmp_buf));
    trans2lower(sdk_v, lower_sdk_v);
    bsl::string lower_sdk_v_str = lower_sdk_v.c_str();
    if (lower_sdk_v_str.find("android") != bsl::string::npos) {
        return cm::Mobile_AppFlowType_ANDROID_SDK;
    } else if (lower_sdk_v_str.find("ios") != bsl::string::npos) {
        return cm::Mobile_AppFlowType_IOS_SDK;
    } else if (lower_sdk_v_str.find("api") != bsl::string::npos) {
        return cm::Mobile_AppFlowType_API;
    } else if (lower_sdk_v_str.find("wap") != bsl::string::npos) { 
        return cm::Mobile_AppFlowType_WAP;
    }
    return cm::Mobile_AppFlowType_UNKNOWN_SRC;
}

bool is_hex_char(const char c) {
    if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
        return true;
    }
    return false;
}
// 从配置读入的转义字符不生效，对16进制ascii码进行转义 eg. \x20转空格 
int convert_hex_ascii_str(const std::string& str, std::string& output) {
    if (str.empty()) {
        return -1;
    }
    output.clear();
    int i = 0;
    while (i < str.length()) {
        if (i + 4 > str.length()) {
            output.append(1, str[i]);
            ++i;
        } else if (str[i] == '\\' && str[i + 1] == 'x' 
                && is_hex_char(str[i + 2]) && is_hex_char(str[i + 3])) {
            char buf[3] = {str[i + 2], str[i + 3], '\0'};
            long int value = strtol(buf, NULL, 16);
            output.append(1, value);
            i += 4;
        } else {
            output.append(1, str[i]);
            ++i;
        }
    }
    return 0;
}

double vector_dot(const std::vector<double>* vec1, const std::vector<double>* vec2) {
    if (!vec1 || !vec2) {
        return 0.0;
    }
    const vector<double>& v1 = *vec1;
    const vector<double>& v2 = *vec2;
    if (v1.size() == 0 || v2.size() == 0 || v1.size() != v2.size()){
        return 0.0;
    }
    double vec_dot = 0.0;
    double res1 = 0.0;
    double res2 = 0.0;

    for (uint32_t i = 0; i < v1.size(); i++) {
        res1 += v1[i] * v1[i];
        res2 += v2[i] * v2[i];
        vec_dot += v1[i] * v2[i];
    }
    double v1_len = sqrt(res1);
    double v2_len = sqrt(res2);
    if (fabs(v1_len) < 1e-6  || fabs(v2_len) < 1e-6) {
        return 0.0;
    }
    return vec_dot / (v1_len * v2_len);
}

uint64_t csid_to_uint64(const std::string& pic_csid) {
    if (pic_csid.empty() || pic_csid == "-") {
        return 0;
    }
    std::vector<std::string> pic_csid_vector;
    boost::split(pic_csid_vector, pic_csid, boost::is_any_of(","));
    if (pic_csid_vector.size() < 2) {
        return 0;
    }
    uint64_t csid = 0;
    uint32_t pic_csid_0 = 0;
    uint32_t pic_csid_1 = 0;
    try {
        pic_csid_0 = boost::lexical_cast<uint32_t>(pic_csid_vector[0]);
        pic_csid_1 = boost::lexical_cast<uint32_t>(pic_csid_vector[1]);
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return 0;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return 0;
    } catch (...) {
        CWARNING_LOG("other except");
        return 0;
    } 
    csid = (static_cast<uint64_t>(pic_csid_0) << 32) | pic_csid_1;
    return csid;
}

std::string csid_to_uint64_str(const std::string& pic_csid) {
    std::string csid_str = "0";
    if (pic_csid.empty() || pic_csid == "-") {
        return csid_str;
    }
    std::vector<std::string> pic_csid_vector;
    boost::split(pic_csid_vector, pic_csid, boost::is_any_of(","));
    if (pic_csid_vector.size() < 2) {
        return csid_str;
    }
    try {
        uint32_t pic_csid_0 = boost::lexical_cast<uint32_t>(pic_csid_vector[0]);
        uint32_t pic_csid_1 = boost::lexical_cast<uint32_t>(pic_csid_vector[1]);
        uint64_t csid = (static_cast<uint64_t>(pic_csid_0) << 32) | pic_csid_1;
        csid_str = boost::lexical_cast<std::string>(csid);
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return csid_str;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return csid_str;
    } catch (...) {
        CWARNING_LOG("other except");
        return csid_str;
    } 
    return csid_str;
}

void get_transtype_feedroiq_dnn_model_mapping(std::map<uint32_t, int>& transtype_model_id_dict) {
    CDEBUG_LOG("get_transtype_feedroiq_dnn_model_mapping");
    std::string transtype_list = "";
    transtype_list = PD()->global_params_conf->feedroiq_dnn_form_transtype_list();
    CDEBUG_LOG("transtype_list=%s", transtype_list.c_str());
    int feedroiq_dnn_form_model_id = PD()->global_params_conf->feedroiq_dnn_form_model_id();
    CDEBUG_LOG("feedroiq_dnn_form_model_id=%d", feedroiq_dnn_form_model_id);
    generate_transtype_model_id_mapping(feedroiq_dnn_form_model_id, transtype_list, 
                                                        transtype_model_id_dict);

    transtype_list = PD()->global_params_conf->feedroiq_dnn_activate_transtype_list();
    int feedroiq_dnn_activate_model_id = PD()->global_params_conf->feedroiq_dnn_activate_model_id();
    generate_transtype_model_id_mapping(feedroiq_dnn_activate_model_id, transtype_list, 
                                                        transtype_model_id_dict);

    if (g_switches_on(add_feedroiq_ecommerce)) {
        transtype_list = PD()->global_params_conf->feedroiq_dnn_ecommerce_transtype_list();
        int feedroiq_dnn_ecommerce_model_id = PD()->global_params_conf->feedroiq_dnn_ecommerce_model_id();
        generate_transtype_model_id_mapping(feedroiq_dnn_ecommerce_model_id, transtype_list, 
                                                            transtype_model_id_dict);
    }

    if (g_switches_on(add_feedroiq_paytype)) {
        transtype_list = PD()->global_params_conf->feedroiq_dnn_paytype_transtype_list();
        int feedroiq_dnn_paytype_model_id = PD()->global_params_conf->feedroiq_dnn_paytype_model_id();
        generate_transtype_model_id_mapping(feedroiq_dnn_paytype_model_id, transtype_list, 
                                                            transtype_model_id_dict);
    }

    if (g_switches_on(enable_feedpayroiq) && !g_switches_on(enable_feedpayroiq_new)) {
        transtype_list = PD()->global_params_conf->feedpayroiq_transtype_list();
        int feedpayroiq_model_id = PD()->global_params_conf->feedpayroiq_model_id();
        generate_transtype_model_id_mapping(feedpayroiq_model_id, transtype_list, 
                                                            transtype_model_id_dict);
    }

    return;
}

void roiq_predict_transtype_map(std::map<uint32_t, uint32_t>& predict_transtype_mapping_dict) {
    CDEBUG_LOG("roiq_predict_transtype_map");
    std::string roiq_predict_transtype_map_key = "";
    std::string roiq_predict_transtype_map_val = "";
    std::vector<uint32_t> map_key_list;
    std::vector<uint32_t> map_val_list;
    roiq_predict_transtype_map_key = PD()->global_params_conf->roiq_predict_transtype_map_key();
    roiq_predict_transtype_map_val = PD()->global_params_conf->roiq_predict_transtype_map_val();
    parse_string_to_list(roiq_predict_transtype_map_key, map_key_list);   
    parse_string_to_list(roiq_predict_transtype_map_val, map_val_list);   
    if (map_key_list.size() != map_val_list.size()) {
        CFATAL_LOG("roiq predict transtype map dict size error");
        return;
    }
    for (size_t i = 0; i < map_key_list.size(); ++i) {
        predict_transtype_mapping_dict[map_key_list[i]] = map_val_list[i];
        CDEBUG_LOG("predict_transtype_mapping_dict key[%u] val[%u]", map_key_list[i], map_val_list[i]);
    }
    return;
}

void wx_roiq_predict_mode2transtype_map(std::map<uint32_t, uint32_t>& predict_m2t_mapping_dict) {
    CDEBUG_LOG("wx_roiq_predict_mode2transtype_map");
    const std::string& wx_roiq_pred_gamemode_map_key = PD()->global_params_conf->wx_roiq_pred_gamemode_map_key();
    const std::string& wx_roiq_pred_transtype_map_val = PD()->global_params_conf->wx_roiq_pred_transtype_map_val();
    std::vector<uint32_t> map_key_list;
    std::vector<uint32_t> map_val_list;
    parse_string_to_list(wx_roiq_pred_gamemode_map_key, map_key_list);
    parse_string_to_list(wx_roiq_pred_transtype_map_val, map_val_list);
    if (map_key_list.size() != map_val_list.size()) {
        CDEBUG_LOG("wx_roiq predict map conf size error");
        return;
    }
    for (size_t i = 0; i < map_key_list.size(); ++i) {
        predict_m2t_mapping_dict[map_key_list[i]] = map_val_list[i];
        CDEBUG_LOG("predict_m2t_mapping_dict key[%u] val[%u]", map_key_list[i], map_val_list[i]);
    }
    return;
}

void get_transtype_model_id_mapping(std::map<uint32_t, int>& transtype_model_id_dict) {
    CDEBUG_LOG("get_transtype_model_id_mapping");
    std::string transtype_list = "";
    transtype_list = PD()->global_params_conf->feedroiq_general_transtype_list();
    CDEBUG_LOG("transtype_list=%s", transtype_list.c_str());
    int feedroiq_general_model_id = PD()->global_params_conf->feedroiq_general_model_id();
    CDEBUG_LOG("model_id=%d", feedroiq_general_model_id);
    generate_transtype_model_id_mapping(feedroiq_general_model_id, transtype_list, 
                                                        transtype_model_id_dict);

    transtype_list = PD()->global_params_conf->feedroiq_form_transtype_list();
    int feedroiq_form_model_id = PD()->global_params_conf->feedroiq_form_model_id();
    generate_transtype_model_id_mapping(feedroiq_form_model_id, transtype_list, 
                                                        transtype_model_id_dict);

    transtype_list = PD()->global_params_conf->feedroiq_activate_transtype_list();
    int feedroiq_activate_model_id = PD()->global_params_conf->feedroiq_activate_model_id();
    generate_transtype_model_id_mapping(feedroiq_activate_model_id, transtype_list, 
                                                        transtype_model_id_dict);

    std::map<uint32_t, int>::iterator iter = transtype_model_id_dict.begin();
    for (; iter != transtype_model_id_dict.end(); iter++) {
        CDEBUG_LOG("transtype=%d mapped to model_id=%d", iter->first, iter->second);
    }
    return;
}

void generate_transtype_model_id_mapping(int model_id, std::string& transtype_list, 
                                    std::map<uint32_t, int>& transtype_model_id_dict) {
    CDEBUG_LOG("generate_transtype_model_id_mapping: %s, %d", transtype_list.c_str(), model_id);
    if (transtype_list.empty()) {
        CDEBUG_LOG("in param transtype_list is empty");
        return;
    }
    try {
        const char* the_string_to_split = transtype_list.c_str();
        uint32_t index = 0;
        for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
            uint32_t transtype = 0;
            if (s.to_uint(&transtype) != 0) {
                CWARNING_LOG("Fail to parse transtype list:%s", the_string_to_split);
                continue;
            }
            CDEBUG_LOG("index[%u], transtype[%u]", index, transtype);
            transtype_model_id_dict[transtype] = model_id;
            ++index;
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return ;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return ;
    } catch (...) {
        CWARNING_LOG("other except");
        return ;
    }
    return;
}

bool is_trans_type_need_bs_bid(const std::string& trans_type_list, uint32_t trans_type) {
    CDEBUG_LOG("is_trans_type_need_bs_bid : %s, trans_type[%d]", trans_type_list.c_str(), trans_type);
    if (trans_type_list.empty()) {
        CDEBUG_LOG("in param trans_type_list is empty");
        return false;
    }
    const char* the_string_to_split = trans_type_list.c_str();
    uint32_t index = 0;
    for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
        int config_trans_type = 0;
        if (s.to_int(&config_trans_type) != 0) {
            CDEBUG_LOG("Fail to pase trans_type list:%s", the_string_to_split);
            continue;
        }
        CDEBUG_LOG("index[%u], element[%d]", index, config_trans_type);
        if (config_trans_type == trans_type) {
            CDEBUG_LOG("config_trans_type[%d], trans_type[%d], equal", config_trans_type, trans_type);
            return true;
        } else {
            CDEBUG_LOG("config_trans_type[%d], trans_type[%d], not equal", config_trans_type, trans_type);
        }
        ++index;
    }
    return false;
}

bool is_size_info_in_config(const std::vector<std::pair<uint32_t, uint32_t> > & size_config,
        std::pair<uint32_t, uint32_t> & size_info) {
    for (size_t i = 0; i < size_config.size(); ++i) {
        if (size_config[i].first == size_info.first
                && size_config[i].second == size_info.second) {
            return true;
        }
    }
    return false;
}

std::vector<std::string> vectors_intersection(std::vector<std::string> v1, std::vector<std::string> v2) {
    std::vector<std::string> v;
    std::sort(v1.begin(), v1.end());
    std::sort(v2.begin(), v2.end());
    std::set_intersection(v1.begin(), v1.end(), v2.begin(), v2.end(), std::back_inserter(v));//求交集 
    return v;
}

// 生成一个服从期望为0，方差为1的标准高斯分布的随机值
double gauss () {
    double normal_var = 0;
    int count = 0;
    int max_circle_times = MAX_CIRCLE_TIMES;
    if (FLAGS_bda_test) {
        return 0;
    }
    while (count <= max_circle_times) {
        double uniform_var1 = uniform();
        double uniform_var2 = uniform();
        double tmp_v1 = 2 * uniform_var1 - 1;
        double tmp_v2 = 2 * uniform_var2 - 1;
        double tmp_s = tmp_v1 * tmp_v1 + tmp_v2 * tmp_v2;
        if (tmp_s <= 1 && fabs(tmp_s) > FLT_EPSILON) {
            normal_var = sqrt(-2. * log(tmp_s) / tmp_s) * tmp_v1;
            CDEBUG_LOG("the random variable[%.3f] is generated which obey gauss distribution", normal_var);
            return normal_var;
        }
        ++count;
    }
    CDEBUG_LOG("no suitable variable value was found in gauss generator");
    return normal_var;
}

// 从[0,size)随机选取一个值
int get_random_index(uint32_t size) {
    if (size <= 0) {
        CDEBUG_LOG("the size is error, return");
        return 0;
    }
    struct timeval cur_time;
    gettimeofday(&cur_time, NULL);
    uint32_t seed = static_cast<uint32_t>(cur_time.tv_usec);
    uint32_t random_num = rand_r(&seed);
    uint32_t select_idx = random_num % size;
    if (FLAGS_bda_test) {
        select_idx = 0;
    }
    if (g_switches_on(process_mt_random_pic_cts)) {
        select_idx = 0;
    }
    CDEBUG_LOG("the random_num [%u], select_idx[%u]",  random_num, select_idx);
    return select_idx;
}

// 生成一个服从均匀分布的随机值
double uniform () {
    int precision = 1000; // 精度
    struct timeval cur_time;
    gettimeofday(&cur_time, NULL);
    uint32_t seed = static_cast<uint32_t>(cur_time.tv_usec);
    uint32_t random_num = rand_r(&seed);
    double uniform_val = random_num % precision / (double)precision;
    CDEBUG_LOG("the random variable[%.3f] is generated which obey uniform distribution", uniform_val);
    if (FLAGS_bda_test) {
        return 0;
    }
    return uniform_val;
}

// 生成一个服从gamma分布的随机值
double gamma(uint64_t alpha) {
    double tmp_d = alpha - 1. / 3.;
    if (g_switches_on(fix_pointer_problem)) {
        if (IS_ZERO(tmp_d)) {
            CFATAL_LOG("tmp_d is 0");
            return 0;
        }
    }
    double tmp_c = 1. / sqrt(9. * tmp_d);
    double gamma_val = 0;
    int count = 0;
    int max_circle_times = MAX_CIRCLE_TIMES;
    while (count < max_circle_times) {
        double tmp_x = 0;
        double tmp_v = 0;
        int v_cnt = 0;
        do {
            tmp_x = gauss();
            tmp_v = 1. + tmp_c * tmp_x;
            v_cnt++;
        } while (tmp_v <= 0. && v_cnt < max_circle_times);

        if (tmp_v <= 0) {
            return 0;
        }
        tmp_v = tmp_v * tmp_v * tmp_v;
        double tmp_u = 0;
        tmp_u = uniform();
        if (tmp_u < 1. - 0.0331 * (tmp_x * tmp_x) * (tmp_x * tmp_x) ||
                ( tmp_u > D_MIN  &&
                log(tmp_u) < 0.5 * tmp_x * tmp_x + tmp_d * (1. - tmp_v + log(tmp_v)))) {
            gamma_val = tmp_d * tmp_v;
            CDEBUG_LOG("the random variable[%.3f] is generated which obey gamma distribution", gamma_val);
            return gamma_val;
        }
        ++count;
    }
    CDEBUG_LOG("no suitable variable value was found in gamma generator");
    CDEBUG_LOG("the random variable[%.3f] is generated which obey gamma distribution", gamma_val);
    return gamma_val;
}

// 生成一个服从beta分布的随机值
double beta(uint64_t eshow, uint64_t click) {
    uint64_t win = click;
    uint64_t lose = eshow - click;
    if (lose <= 0) {
        return 1.0;
    }
    double win_gamma_val = gamma(win);
    double lose_gamma_val = gamma(lose);
    if (fabs(win_gamma_val + lose_gamma_val) < FLT_EPSILON) {
        return 0;
    }
    double beta_val = win_gamma_val / (win_gamma_val + lose_gamma_val);
    CDEBUG_LOG("the random variable[%.3f] is generated which obey beta distribution", beta_val);
    return beta_val;
}

int encode_one_hot(uint32_t val, std::string val_list, std::vector<uint32_t>& vec) {
    std::vector<uint32_t> val_list_vec;
    val_list_vec.clear();
    if (parse_string_into_int_vector(val_list, val_list_vec)) {
        vec.resize(val_list_vec.size() + 1);
        uint32_t i = 0;
        for (; i < val_list_vec.size(); i++) {
            if (val_list_vec[i] == val) {
                break;
            }
        }
        if (i == val_list_vec.size()) {
            vec[0] = 1;
        } else {
            vec[i + 1] = 1;
        }
    }
    return 0;
}
double sigmoid(double val) {
    return 1.0 / (1.0 + exp( -1.0 * val));
}

double relu(double val) {
    return std::max(0.0, val);
}

double normal() {
    double val = 0.0;
    if (FLAGS_bda_test) {
        return 0;
    }
    std::random_device rd;
    std::mt19937 gen(rd());                //生成器设置种子，种子由真随机数序列生成
    std::normal_distribution<> dis(0,1);   //分布器设置所需的分布函数
    val = dis(gen);                       //生成服从分布器的随机数
    CDEBUG_LOG("the random variable[%.3f] is generated which obey normal distribution", val);
    return val;
}

// creat sign from cstring
uint64_t get_creat_sign64(const char* buf) {
    if (!buf) {
        return 0;
    }
    uint32_t sign_tmp[2];
    creat_sign_fs64(const_cast<char*>(buf), strlen(buf), &sign_tmp[0], &sign_tmp[1]);
    return ((uint64_t)sign_tmp[0] << 32) | sign_tmp[1];
}

uint32_t get_cur_day() {
    struct tm *p;
    time_t timep;
    time(&timep);
    p = gmtime(&timep);
    return p->tm_yday;
}


int toupper(char *s) {
    if (s == NULL) {
        return -1;
    }
    int len = strlen(s);
    for (int i = 0; i < len; i++) {
        if (s[i] >= 'a' && s[i] <= 'z') {
            s[i] -= 32;
        }
    }
    return 0;
}

bool parse_string_to_list(const std::string& raw_str, std::vector<uint32_t>& res) {
    if (raw_str.empty()) {
        CDEBUG_LOG("raw_str is empty");
        return false;
    }
    try {
        const char* str_to_split = raw_str.c_str();
        for (base::StringSplitter s(str_to_split, ','); s; ++s) {
            uint32_t cur_value = 0;
            if (s.to_uint(&cur_value) != 0) {
                CDEBUG_LOG("Fail to pass uint list:%s", str_to_split);
                continue;
            }
            res.push_back(cur_value);
            CDEBUG_LOG("cur_str[%s] convert to value[%u]",
                std::string(s.field(), s.length()).c_str(), cur_value);
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (...) {
        CWARNING_LOG("parse_string_to_list %s gets exception",
            raw_str.c_str());
        return false;
    }
    return true;
}

int add_params_to_url(bsl::string& url, const char* params) {
    if (params == NULL || params[0] == '\0') {
        return -1;
    }
    if (g_switches_on(url_params_hash)) {
        size_t hash_pos = url.find('#');
        if (hash_pos == bsl::string::npos) {
            size_t pos = url.find('?');
            if (pos == bsl::string::npos) {
                url.appendf("?");
            } else if (pos != url.length() - 1) {
                url.appendf("&");
            }
            url.appendf("%s", params);
        } else {
            bsl::string hash_str = url.substr(hash_pos);
            bsl::string query_str = url.substr(0, hash_pos);
            size_t pos = query_str.find('?');
            if (pos == bsl::string::npos) {
                query_str.appendf("?");
            } else if (pos != query_str.length() - 1) {
                query_str.appendf("&");
            }
            query_str.appendf("%s%s", params, hash_str.c_str());
            url = query_str;
        }
    } else {
        size_t pos = url.find('?');
        if (pos == bsl::string::npos) {
            url.appendf("?");
        } else if (pos != url.length() - 1) {
            url.appendf("&");
        }
        url.appendf("%s", params);
    }
    return 0;
}

int add_params_to_url(std::string& url, const std::string params) {
    if (params == "") {
        return -1;
    }
    if (g_switches_on(url_params_hash)) {
        size_t hash_pos = url.find('#');
        if (hash_pos == std::string::npos) {
            size_t pos = url.find('?');
            if (pos == std::string::npos) {
                url += "?";
            } else if (pos != url.length() - 1) {
                url += "&";
            }
            url += params;
        } else {
            std::string hash_str = url.substr(hash_pos);
            std::string query_str = url.substr(0, hash_pos);
            size_t pos = query_str.find('?');
            if (pos == std::string::npos) {
                query_str += "?";
            } else if (pos != query_str.length() - 1) {
                query_str += "&";
            }
            query_str += params;
            url = query_str + hash_str;
        }
    } else {
       size_t pos = url.find('?');
        if (pos == std::string::npos) {
            url += "?";
        } else if (pos != url.length() - 1) {
            url += "&";
        }
        url += params;
    }
    return 0;
}

int string_split(std::vector<std::string>& elements, const char *split_str, char sep, bool allow_empty_field) {
    if (split_str == NULL || split_str[0] == '\0') {
        return -1;
    }
    base::EmptyFieldAction action = base::SKIP_EMPTY_FIELD;
    if (allow_empty_field) {
        action = base::ALLOW_EMPTY_FIELD;
    }
    for (base::StringSplitter s(split_str, sep, action); s; ++s) {
        elements.push_back(std::string(s.field(), s.length()));
    }
    return 0;
}

//统计gbk字符串长度
int gbk_str_length(const std::string str_gbk)
{
    int gbk_strlen_num = 0;  //gbk字符串中英文字符个数
    for (int str_idx = 0; str_idx < str_gbk.length(); ) {
        //判断是否gbk中文字符（两字节，低位0x81~0xFE，高位0x40~0xFE）
        if ((unsigned char)str_gbk[str_idx] >= 0x81
                && (unsigned char)str_gbk[str_idx] <= 0xFE
                && str_idx + 1 < str_gbk.length()
                && (unsigned char)str_gbk[str_idx + 1] >= 0x40
                && (unsigned char)str_gbk[str_idx + 1] <= 0xFE) {
            str_idx += 2;
        } else {
            //情况一：本字节gbk编码有误，算一个字符
            //情况二：本字节为ascii编码
            str_idx++;
        }
        gbk_strlen_num++;  //中英文字符计数
    }
    return gbk_strlen_num;
}

std::string gbk_to_utf8(const std::string &src) {
    if (src.empty()) {
        return src;
    }
    int len_src = src.length() + 1;
    int len_des = len_src * 2 + 1;
    char c_src[len_src];
    char c_des[len_des];
    memset(c_src, 0, len_src);
    memset(c_des, 0, len_des);
    snprintf(c_src, len_src, "%s", src.c_str());
    char* p_src = c_src;
    char* p_des = c_des;
    if (ul_gbk_to_utf8(p_des, len_des, p_src) == 0) {
        CWARNING_LOG("gbk_to_utf8 failed! src is :%s", src.c_str());
        return src;
    }
    return c_des;
}

//按要求使用trunc_replace_num个“.”符截断gbk字符串超出trunc_top_num的部分的
std::string gbk_str_trunc(const std::string str_gbk, uint32_t trunc_top_num, int trunc_replace_num) {
    int gbk_strlen_num = 0;  //gbk字符串中英文字符个数
    int trunc_pos = 0;  //存储截断位置
    //防止配置出错，替换长度trunc_replace_num小于0情况
    trunc_replace_num = trunc_replace_num < 0 ? 0 : trunc_replace_num;
    //防止配置错误：最高限trunc_top_num小于等于替换长度trunc_replace_num（如：长于2个字符，则使用5个.替换）
    trunc_replace_num = trunc_top_num <= trunc_replace_num ? 0 : trunc_replace_num;  //只截断，不替换

    for (int str_idx = 0; str_idx < str_gbk.length(); ) {
        //判断是否gbk中文字符（两字节，低位0x81~0xFE，高位0x40~0xFE）
        if ((unsigned char)str_gbk[str_idx] >= 0x81
                && (unsigned char)str_gbk[str_idx] <= 0xFE
                && str_idx + 1 < str_gbk.length()
                && (unsigned char)str_gbk[str_idx + 1] >= 0x40
                && (unsigned char)str_gbk[str_idx + 1] <= 0xFE) {
            str_idx += 2;

        } else {
            //情况一：本字节gbk编码有误，算一个字符
            //情况二：本字节为ascii编码
            str_idx++;
        }
        gbk_strlen_num++;  //中英文字符计数
        if (gbk_strlen_num == trunc_top_num - trunc_replace_num) {
            trunc_pos = str_idx;  //当有可能产生截断时，提前记录位置
        }
    }
    std::string str_gbk_trunc = str_gbk;
    if (gbk_strlen_num > trunc_top_num) {
        str_gbk_trunc.erase(trunc_pos, str_gbk_trunc.length() - trunc_pos);
        str_gbk_trunc.append(trunc_replace_num, '.');
    }

    return str_gbk_trunc;
}

const im::fugue::ItemGroup* advlist_to_item_group(adv_list_t* advlist) {
    im::fugue::ItemGroup* group = im::fugue::ItemGroup::create(advlist->size());
    for (adv_list_t::iterator it = advlist->begin(); it != advlist->end(); ++it) {
        advt_data_t* adv = *it;
        if (adv == NULL) {
            continue;
        }
        group->add_item(adv);
    }
    CDEBUG_LOG("advlist to item group count[%u]", group->count());
    return group;
}

uint32_t get_mt_from_etype(bool is_program_download_mt, uint32_t etype) {
    CDEBUG_LOG("get_mt_from_etype [%u]", etype);
    if (etype == PIC_SET || etype == MULTI_PIC) {
        return is_program_download_mt? APP_DOWNLOAD_MULTI_PIC_STYLENO : SB_WAP_MULTI_PIC_STYLENO;
    }
    if (etype == SMALL_PIC) {
        return is_program_download_mt? APP_DOWNLOAD_SMALL_PIC_STYLENO : SB_WAP_SINGLE_PIC_STYLENO;
    }
    if (etype == BIG_PIC) {
        return is_program_download_mt? APP_DOWNLOAD_LARGE_PIC_STYLENO : SB_WAP_BIG_PIC_STYLENO;
    }
    if (etype == VIDEO_NORMAL) {
        return is_program_download_mt? APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO : SB_WAP_BIG_PIC_VIDEO_STYLENO;
    }
    if (etype == VIDEO_ERECT) {
        return is_program_download_mt? SB_ERECT_VIDEO_DOWNLOAD_STYLENO : SB_ERECT_VIDEO_SYTLENO;
    }
    if (g_switches_on(animation_style)) {
        if (etype == ANIMATION_PIC1) {
            return ANIMATION_PIC_STYLE1;
        } 
        if (etype == ANIMATION_PIC2) {
            return ANIMATION_PIC_STYLE2;
        }
        if (etype == ANIMATION_PIC3) {
            return ANIMATION_PIC_STYLE3;
        }
    }
    return 0;
}

uint32_t get_etype_from_mt(uint32_t mt_id) {
    CDEBUG_LOG("get_etype_from_mt [%u]", mt_id);
    if (mt_id == APP_DOWNLOAD_MULTI_PIC_STYLENO || mt_id == SB_WAP_MULTI_PIC_STYLENO) {
        return PIC_SET;
    }
    if (mt_id == APP_DOWNLOAD_SMALL_PIC_STYLENO || mt_id == SB_WAP_SINGLE_PIC_STYLENO) {
        return SMALL_PIC;
    }
    if (mt_id == APP_DOWNLOAD_LARGE_PIC_STYLENO || mt_id == SB_WAP_BIG_PIC_STYLENO) {
        return BIG_PIC;
    }
    if (mt_id == APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO || mt_id == SB_WAP_BIG_PIC_VIDEO_STYLENO) {
        return VIDEO_NORMAL;
    }
    if (mt_id == SB_ERECT_VIDEO_DOWNLOAD_STYLENO || mt_id == SB_ERECT_VIDEO_SYTLENO) {
        return VIDEO_ERECT;
    }
    if (mt_id == ANIMATION_PIC_STYLE1) {
        return ANIMATION_PIC1;
    }
    if (mt_id = ANIMATION_PIC_STYLE2) {
        return ANIMATION_PIC2;
    }
    if (mt_id = ANIMATION_PIC_STYLE3) {
        return ANIMATION_PIC3;
    }
    if (mt_id == SB_WAP_MULTI_PIC_CHUCHUANG_STYLENO) {
        return DISPLAY_WINDOW;
    }
    return 0;
}

bool is_feed_ad_type(int ad_type) {
    if (BAICHUAN_AD_TYPE1 == ad_type ||
        BAICHUAN_AD_TYPE2 == ad_type ||
        BAICHUAN_FC_AD_TYPE == ad_type ||
        BAICHUAN_FC_PROXY_AD_TYPE == ad_type) {
        return true;
    }
    return false;
}

bool is_pa_ad_type(int ad_type) {
    if (PA_CAMPAIGN_AD_TYPE == ad_type ||
        PA_PRODUCT_AD_TYPE == ad_type) {
        return true;
    }
    return false;
}

bool is_store_ad_type(int ad_type) {
    if (STORE_PRODUCT_AD_TYPE == ad_type) {
        return true;
    }
    return false;
}

bool is_estore_ad_type(int ad_type) {
    if (PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE == ad_type ||
        PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE == ad_type) {
        return true;
    }
    return false;
}

bool is_gd_ad_type(int ad_type) {
    if (GD_PRODUCT_AD_TYPE == ad_type) {
        return true;
    }
    return false;
}

int string_copy(char* dest, int dest_len, const char* src, int src_len) {
    if (dest == NULL || src == NULL) {
        return -1;
    }
    if (src_len < 0 || dest_len < 0) {
        return -1;
    }
    if (src_len >= dest_len) {
        return -1;
    }
    memcpy(dest, src, src_len);
    dest[src_len] = '\0';

    return src_len;
}

int string_copy(char* dest, int dest_len, const char* src) {
    if (dest == NULL || src == NULL || dest_len < 0) {
        return -1;
    }
    int src_len = strlen(src);
    return string_copy(dest, dest_len, src, src_len);
}

// murmurhash sign64
uint64_t create_sign64(const void* src, int len) {
    long long unsigned sign = 0;
    uln_sign_murmur2_64(static_cast<const char*>(src), len, &sign);
    return (uint64_t)sign;
}

uint64_t create_sign64(const void* src) {
    return create_sign64(src, strlen(static_cast<const char*>(src)));
}

uint64_t create_sign64(const std::string& src) {
    return create_sign64(src.c_str(), src.size());
}

// 获得特征的签名，用于特征去重
// 签名函数使用 creat_sign_fs64，与上下游保持一致
uint64_t create_sign_fs64(const std::string& src) {
    uint64_t sign = 0;
    uint32_t len = 0;
    uint32_t high = 0;
    uint32_t low = 0;
    creat_sign_fs64(const_cast<char*>(src.c_str()), src.size(), &high, &low);
    sign = high;
    sign = ((sign << 32) | low);
    return sign;
}

uint64_t create_sign_fs64(const std::string& src1, uint64_t src2) {
    uint64_t sign = 0;
    uint32_t len = 0;
    uint32_t high = 0;
    uint32_t low = 0;

    std::string comp_str;
    base::string_printf(&comp_str, "%s_%llu", src1.c_str(), src2);
    creat_sign_fs64(const_cast<char*>(comp_str.c_str()), comp_str.size(), &high, &low);

    sign = high;
    sign = ((sign << 32) | low);
    return sign;
}

uint64_t create_sign_fs64(uint64_t src1, uint64_t src2) {
    uint64_t sign = 0;
    uint32_t len = 0;
    uint32_t high = 0;
    uint32_t low = 0;

    std::string comp_str;
    base::string_printf(&comp_str, "%llu_%llu", src1, src2);
    creat_sign_fs64(const_cast<char*>(comp_str.c_str()), comp_str.size(), &high, &low);

    sign = high;
    sign = ((sign << 32) | low);
    return sign;
}

uint64_t create_sign_fs64(const std::string& src1, uint64_t src2, uint64_t src3) {
    uint64_t sign = 0;
    uint32_t len = 0;
    uint32_t high = 0;
    uint32_t low = 0;

    std::string comp_str;
    base::string_printf(&comp_str, "%s_%llu_%llu", src1.c_str(), src2, src3);
    creat_sign_fs64(const_cast<char*>(comp_str.c_str()), comp_str.size(), &high, &low);

    sign = high;
    sign = ((sign << 32) | low);
    return sign;

}

bool tag_priority_compare(pair<uint64_t, uint32_t> const & left, pair<uint64_t, uint32_t> const & right) {
    
    // tag_priority from low to high
    return left.second < right.second;
}

// 小写变大写
void CharToUpperASCII(char* str) {
    if (str == NULL) {
        return;
    }
    for (int i = 0; str[i] != '\0'; i++) {
        str[i] = base::ToUpperASCII(str[i]);
    }
}

// 大写变小写
void CharToLowerASCII(char* str) {
    if (str == NULL) {
        return;
    }
    for (int i = 0; str[i] != '\0'; i++) {
        str[i] = base::ToLowerASCII(str[i]);
    }
}

int json_escape(const char* src, int src_len, char* dest, int dest_len) {
    if (src == NULL || dest == NULL) {
        return -1;
    }
    int expect_len = 0;
    for (int src_i = 0; src_i < src_len; ++src_i) {
        if (src[src_i] == '"' || src[src_i] == '\\'
                || src[src_i] == '\b' || src[src_i] == '\f'
                || src[src_i] == '\n' || src[src_i] == '\r' || src[src_i] == '\t') {
            ++expect_len;
        }
        ++expect_len;
    }

    if (expect_len + 1 > dest_len) {
        return -1;
    }

    int dest_i = 0;
    for (int src_i = 0; src_i < src_len; ++src_i) {
        switch (src[src_i]) {
            case '"':
            case '\\':
                dest[dest_i++] = '\\';
                dest[dest_i++] = src[src_i];
                break;
            case '\b':
                dest[dest_i++] = '\\';
                dest[dest_i++] = 'b';
                break;
            case '\f':
                dest[dest_i++] = '\\';
                dest[dest_i++] = 'f';
                break;
            case '\n':
                dest[dest_i++] = '\\';
                dest[dest_i++] = 'n';
                break;
            case '\r':
                dest[dest_i++] = '\\';
                dest[dest_i++] = 'r';
                break;
            case '\t':
                dest[dest_i++] = '\\';
                dest[dest_i++] = 't';
                break;
            default:
                dest[dest_i++] = src[src_i];
        }
    }
    dest[dest_i] = '\0';

    return dest_i;
}

int json_decode(char* src, char replace_from, char replace_to) {
    if (src == NULL) {
        return -1;
    }
    char* dest = src;
    int dest_i = 0;
    for (int src_i = 0; src[src_i] != '\0'; ++src_i) {
        if (src[src_i] != '\\') {
            if (src[src_i] == replace_from) {
                dest[dest_i++] = replace_to;
            } else {
                dest[dest_i++] = src[src_i];
            }
            continue;
        }
        if (src[++src_i] == '\0') {
            break;
        }
        switch (src[src_i]) {
            case '"':
                dest[dest_i++] = '"';
                break;
            case '\\':
                dest[dest_i++] = '\\';
                break;
            case '/': // json也会转义该字符
                dest[dest_i++] = '/';
                break;
            case 'b':
                dest[dest_i++] = '\b';
                break;
            case 'f':
                dest[dest_i++] = '\f';
                break;
            case 'n':
                dest[dest_i++] = '\n';
                break;
            case 'r':
                dest[dest_i++] = '\r';
                break;
            case 't':
                dest[dest_i++] = '\t';
                break;
            default:
                dest[dest_i++] = '\\';
                dest[dest_i++] = src[src_i];
        }
    }
    dest[dest_i] = '\0';

    return dest_i;
}

int url_encode(const char* src, int src_len, char* dest, int dest_len) {
    if (src == NULL || dest == NULL) {
        return -1;
    }
    int expect_len = 0;
    unsigned char c = 0;
    for (int src_i = 0; src_i < src_len; ++src_i) {
        c = src[src_i];
        if ((c < '0' && c != ' ')
                || (c < 'A' && c > '9')
                || (c > 'Z' && c < 'a')
                || (c > 'z')) {
            expect_len += 3;
        } else {
            expect_len += 1;
        }
    }

    if (expect_len + 1 > dest_len) {
        return -1;
    }

    unsigned char * hexc = (unsigned char *)"0123456789ABCDEF";

    int dest_i = 0;
    for (int src_i = 0; src_i < src_len; ++src_i) {
        c = src[src_i];
        if (c == ' ') {
            dest[dest_i++] = '+';
        } else if ((c < '0')
                || (c < 'A' && c > '9')
                || (c > 'Z' && c < 'a')
                || (c > 'z')) {
            dest[dest_i++] = '%';
            dest[dest_i++] = hexc[c >> 4];
            dest[dest_i++] = hexc[c & 15];
        } else {
            dest[dest_i++] = c;
        }
    }
    dest[dest_i] = '\0';

    return dest_i;
}

int url_escape(const char* src, int src_len, char* dest, int dest_len) {
    if (src == NULL || dest == NULL) {
        return -1;
    }
    int expect_len = 0;
    unsigned char c = 0;
    for (int src_i = 0; src_i < src_len; ++src_i) {
        c = src[src_i];
        if ((c < '0' && c != '-' && c != '.' && c != ' ')
                || (c < 'A' && c > '9')
                || (c > 'Z' && c < 'a' && c != '_')
                || (c > 'z')) {
            expect_len += 3;
        } else {
            expect_len += 1;
        }
    }

    if (expect_len + 1 > dest_len) {
        return -1;
    }

    unsigned char * hexc = (unsigned char *)"0123456789ABCDEF";

    int dest_i = 0;
    for (int src_i = 0; src_i < src_len; ++src_i) {
        c = src[src_i];
        if (c == ' ') {
            dest[dest_i++] = '+';
        } else if ((c < '0' && c != '-' && c != '.')
                || (c < 'A' && c > '9')
                || (c > 'Z' && c < 'a' && c != '_')
                || (c > 'z')) {
            dest[dest_i++] = '%';
            dest[dest_i++] = hexc[c >> 4];
            dest[dest_i++] = hexc[c & 15];
        } else {
            dest[dest_i++] = c;
        }
    }
    dest[dest_i] = '\0';

    return dest_i;
}

int url_unescape(const char* src, char* desc, int desc_len) {
    if (src == NULL || desc == NULL) {
        return -1;
    }
    char a = '0';
    char b = '0';
    int cp_len = 0;
    if ((src == NULL) || (desc == NULL) || (desc_len <= 0)) {
        return -1;
    }
    while (*src) {
        if ((*src == '%') && ((a = src[1]) && (b = src[2])) &&
            (isxdigit(a) && isxdigit(b))) {
            if (a >= 'a') {
                a -= 'a'-'A';
            }
            if (a >= 'A') {
                a -= ('A' - 10);
            } else {
                a -= '0';
            }
            if (b >= 'a') {
                b -= 'a'-'A';
            }
            if (b >= 'A') {
                b -= ('A' - 10);
            } else {
                b -= '0';
            }
            if (cp_len + 3 >= desc_len) {
                *desc++ = '\0';
                return cp_len;
            }
            cp_len += 3;
            *desc++ = 16 * a + b;
            src += 3;
        } else if (*src == '+') {
            if (cp_len + 1 >= desc_len) {
                *desc++ = '\0';
                return cp_len;
            }
            cp_len += 1;
            *desc = ' ';
            src++;
        } else {
            if (cp_len + 1 >= desc_len) {
                *desc++ = '\0';
                return cp_len;
            }
            cp_len += 1;
            *desc++ = *src++;
        }
    }
    *desc++ = '\0';
    return cp_len;
}

int truncate_gbk(char *s, int left) {
    if (s == nullptr || left < 0) {
        return -1; // 非法参数
    }

    const char * tmp = s;
    int len = 0;
    while (*tmp && len < left) {
        // 说明是非中文字符
        if ((*tmp & 0x80) == 0) {
            ++tmp;
            ++len;
        } else {
            // 说明是中文字符首字节
            if (*(tmp + 1) == '\0') {
                break;
            }

            tmp += 2;

            if ((len + 2) > left) {
                break;
            } else {
                len += 2;
            }
        }
    }

    s[len] = '\0';
    return len;
}

int truncate_gbk(std::string &s, int left) {
    if (s.size() == 0 || left < 0) {
        return -1; // 非法参数
    }

    const char * tmp = s.c_str();
    int len = 0;
    while (*tmp && len < left) {
        // 说明是非中文字符
        if ((*tmp & 0x80) == 0) {
            ++tmp;
            ++len;
        } else {
            // 说明是中文字符首字节
            if (*(tmp + 1) == '\0') {
                break;
            }

            tmp += 2;

            if ((len + 2) > left) {
                break;
            } else {
                len += 2;
            }
        }
    }

    s.resize(len);
    return len;
}

base::StringPiece get_domain(const char* url) {
    const char* p_start = strstr(url, "//");
    if (p_start == NULL) {
        return base::StringPiece();
    }
    p_start += 2;
    const char* p_end = strstr(p_start, "/");
    if (p_end == NULL) {
        return base::StringPiece();
    }
    return base::StringPiece(p_start, p_end - p_start);
}

void URLUtil::append_attr(std::string& src_url, const std::string& key, const std::string& value) {
    size_t find_pos = src_url.find("?");
    if (src_url.find("?") != std::string::npos) {
        if (find_pos != (src_url.size() - 1)) {
            src_url.push_back('&');
        }
    } else {
        src_url.push_back('?');
    }

    src_url.append(key);
    src_url.append("=");
    src_url.append(value);
}

void URLUtil::append_attr(std::string& src_url, const char* key, const char* value) {
    if (key == nullptr || value == nullptr) {
        return;
    }

    size_t find_pos = src_url.find("?");
    if (src_url.find("?") != std::string::npos) {
        if (find_pos != (src_url.size() - 1)) {
            src_url.push_back('&');
        }
    } else {
        src_url.push_back('?');
    }

    src_url.append(key);
    src_url.append("=");
    src_url.append(value);
}

std::string expand_key(const std::string& key, int index) {
    return key + "_" + base::IntToString(index);
}

int get_expand_index(const char* expand_key, base::StringPiece* base_key) {
    int index = 0;
    const char* d_p = strrchr(expand_key, '_');
    if (d_p == nullptr) {
        return 0;
    }

    if (!base::StringToInt(base::StringPiece(d_p + 1), &index)) {
        return 0;
    }
    if (base_key != nullptr) {
        base_key->set(expand_key, d_p - expand_key);
    }

    return index;
}

int get_cmatch_by_src(uint32_t& cmatch, const uint32_t& src) {
    uint32_t src_info_size = PD()->src_info_conf->src_infos_size();
    for (uint32_t idx = 0; idx < src_info_size; ++idx) {
        const SrcInfoDesc& src_info = PD()->src_info_conf->src_infos(idx);
        if (!(src_info.has_src_id() && src_info.src_id() == src)) {
            continue;
        }
        if (src_info.has_outer_cmatch()) {
            cmatch = src_info.outer_cmatch();
            CDEBUG_LOG("get cmatch[%u] by src[%u]", cmatch, src);
            return 0;
        }
        if (src_info.has_inner_cmatch()) {
            cmatch = src_info.inner_cmatch();
            CDEBUG_LOG("get cmatch[%u] by src[%u]", cmatch, src);
            return 0;
        }
    }
    CDEBUG_LOG("get no cmatch by src[%u]", src);
    return -1;
}

// suweidong，推荐理由通用
static double EPSILON = 0.05;
static char* REC_REASON_DEFAULT_MATCH_FLAG = "-";
enum RecReasonConditionIndex {
    RECREASON_AGE = 0,
    RECREASON_GENDER,
    RECREASON_STAGE,
    RECREASON_EDU,
    RECREASON_QUERY,
    RECREASON_INTEREST
};

bool rec_reason_freq_control(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        std::set<uint64_t>& freq_control_set,
        const std::string& reason) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is null");
        return false;
    }
    bool pass_freq_dedup = true;
    uint64_t idea_id = adv_data.idea_id;
    uint64_t rec_reason_sign = get_creat_sign64(reason.c_str());
    if (freq_control_set.find(rec_reason_sign) != freq_control_set.end()) {
        pass_freq_dedup = false;
    }
    return pass_freq_dedup;
}

bool compare_condition(
        advt_data_t& adv_data,
        std::vector<std::string>& reason_conditions,
        uint32_t condition_idx, 
        const char* user_info) {
    if (condition_idx >= reason_conditions.size()) {
        CWARNING_LOG("rec reason index exceed");
        return false;
    }
    std::string condition = reason_conditions[condition_idx];
    if (strcmp(condition.c_str(), REC_REASON_DEFAULT_MATCH_FLAG) == 0) {
        return true;
    }
    if (condition_idx == RECREASON_QUERY 
            && (adv_data.match_type != MATCH_TYPE_QUERY 
                || adv_data.mining_type != MINING_TYPE_DEFAULT)) {
        return false;
    }
    if (condition_idx == RECREASON_INTEREST 
            && adv_data.match_type != MATCH_TYPE_IT) {
        return false;
    }
    if (is_string_in_config(condition.c_str(), user_info)) {
        return true;
    }
    return false;
}

uint64_t gen_str_sign(const std::string& str_val) {
    uint32_t sign_tmp[2];
    creat_sign_fs64((char*)str_val.c_str(), str_val.length(), &sign_tmp[0], &sign_tmp[1]);
    uint64_t str_sign = ((uint64_t)sign_tmp[0] << 32) | sign_tmp[1];
    return str_sign;
}

// 冷启动选择推荐理由
int recreason_epsilon_opt(std::vector<bool>& cold_boot,
        int idx, int material_info_size, double epsilon) {
    if (cold_boot.empty()) {
        CDEBUG_LOG("recreason cold_boot is null");
        return idx;
    }
    if (epsilon < 1e-9 || epsilon > 1) {
        epsilon = EPSILON; 
    }
    if (material_info_size <= 0 || idx >= material_info_size) {
        CDEBUG_LOG("material_info_size is illegal");
        return 0;
    }

    uint32_t cold_boot_num = 0;
    for (int i = 0; i < material_info_size; ++i) {
        if (cold_boot[i]) {
            cold_boot_num++;
        }
    }
    double var = uniform();
    CDEBUG_LOG("the random variable[%.3f] is generated with uniform method in recreason_epsilon_opt", var);
    int sec = int(cold_boot_num / epsilon * var) + 1;
    if (FLAGS_bda_test) {
        sec = cold_boot_num * 2;
    }
    CDEBUG_LOG("the section[%u] is selected in recreason_epsilon_opt", sec);
    int count = 1;
    int select_idx = idx;
    for (int i = 0; i < material_info_size; ++i) {
        if (cold_boot[i]) {
            if (count == sec) {
                select_idx = i;
                break;
            }
            ++count;
        }
    }
    CDEBUG_LOG("the recreason[%u] is selected", sec);
    return select_idx;
}

// 读取推荐理由优选词表
int get_recreason_eshow_clk_conv(
        advt_data_t& adv_data,
        std::vector<std::string>& candidate_list,
        dict::RecReasonThompsonDataDict& thompson_data_res,
        std::vector<thompson_opt_info_t>& thompson_opt_info_list) {
    int candidate_list_size = candidate_list.size();
    int reasondata_size = thompson_data_res.reasondata_size();

    for (int candi_idx = 0; candi_idx < candidate_list_size; ++candi_idx) {
        std::string candi_reason = candidate_list[candi_idx].c_str();
        uint64_t candi_eshow = 0;
        uint64_t candi_click = 0;
        float candi_cvr = 1.0;
        for (int data_idx = 0; data_idx < reasondata_size; ++data_idx) {
            dict::RecReasonThompsonData thompson_data;
            thompson_data = thompson_data_res.reasondata(data_idx);
            if (!thompson_data.has_reason() || !thompson_data.has_reasontype() 
                    || !thompson_data.has_eshow() || !thompson_data.has_click() 
                    || !thompson_data.has_cvr()) {
                CDEBUG_LOG("adv[%lu], thompson_data[%d] miss field",
                        adv_data.idea_id, data_idx);
                continue;
            }
            const std::string match_reason = thompson_data.reason().c_str();
            uint32_t reasontype = thompson_data.reasontype();
            uint64_t eshow = thompson_data.eshow();
            uint64_t click = thompson_data.click();
            float cvr = thompson_data.cvr();
            if (reasontype == 0) { // accurate matching
                if (candi_reason == match_reason) {
                    candi_eshow = eshow;
                    candi_click = click;
                    candi_cvr = cvr;
                    CDEBUG_LOG("adv[%lu], candidate reason[%s] reasontype[%u] accurate matching eshow[%lu] click[%lu] cvr[%f]",
                            adv_data.idea_id, candi_reason.c_str(), reasontype, eshow, click, cvr);
                    break;
                }
            } else if (reasontype == 1) { // fuzzy matching
                if (candi_reason.find(match_reason) != std::string::npos) {
                    candi_eshow = eshow;
                    candi_click = click;
                    candi_cvr = cvr;
                    CDEBUG_LOG("adv[%lu], candidate reason[%s] reasontype[%u] fuzzy matching eshow[%lu] click[%lu] cvr[%f]",
                            adv_data.idea_id, candi_reason.c_str(), reasontype, eshow, click, cvr);
                    break;
                }
            } else {
                CDEBUG_LOG("adv[%lu], candidate reason[%s] reasontype[%u] is illegal",
                        adv_data.idea_id, candi_reason.c_str(), reasontype);
                    continue;
            }
        }
        thompson_opt_info_t thompson_opt_info;
        thompson_opt_info.clear();
        thompson_opt_info.set(candi_eshow, candi_click, candi_cvr, candi_reason);
        thompson_opt_info_list.emplace_back(thompson_opt_info);
    }
    return 0;
}


// 查询文案优选词表
int get_srcid_text_eshow_clk_conv(
        advt_data_t* adv,
        std::map<std::string, thompson_opt_info_t>& thompson_opt_info_map,
        const feed::feedas::new_dict::z::SrcidCallToActionThompsonDataDict::V*& newstyle_info_res) {

    if (adv == NULL) {
        CWARNING_LOG("adv is NULL");
        return -1;
    }
    int mt_json_data_size = newstyle_info_res->mt_json_data_size();
    // 建立文案到优选数据的映射表
    for (int thompson_data_idx = 0; thompson_data_idx < mt_json_data_size; ++thompson_data_idx) {
        CDEBUG_LOG("execute set thompson data");
        try{
            // 获取优选数据
            auto& mt_json_data = newstyle_info_res->mt_json_data(thompson_data_idx);
            if (mt_json_data.mt_json().empty()) {
                CDEBUG_LOG("adv[%lu] thompson_data[%d] miss fields",
                        adv->idea_id, thompson_data_idx);
                continue;
            }
            std::string mt_json = mt_json_data.mt_json().c_str();
            uint64_t eshow = mt_json_data.eshow();
            uint64_t click = mt_json_data.click();
            float cvr = mt_json_data.cvr();
            
            thompson_opt_info_t thompson_opt_info;
            thompson_opt_info.clear();
            thompson_opt_info.set(eshow, click, cvr, mt_json);
            thompson_opt_info_map.emplace(mt_json, thompson_opt_info);
            CDEBUG_LOG("set the thompson data success mt_json[%s],eshow=[%lu],click=[%lu],cvr=[%.2f]",\
                    mt_json.c_str(), eshow, click, cvr);

        } catch(...){
            CWARNING_LOG("adv[%lu] parse text thompson opt dict failed!", adv->idea_id);
            continue;
        }
    }
    return 0;
}

// 文案优选主函数
int main_text_thompson_opt(
        advt_data_t* adv,
        std::map<std::string, thompson_opt_info_t>& thompson_opt_info_map,
        std::string& select_mt_json) {

    uint32_t thompson_opt_info_map_size = thompson_opt_info_map.size();
    if (thompson_opt_info_map_size <= 0) {
        return -1;
    }

    double max_beta_val = 0;
    // 置信数据
    uint64_t confi_eshow = PD()->global_params_conf->call_to_action_confi_eshow();
    uint64_t confi_click = PD()->global_params_conf->call_to_action_confi_click();
    // 文案冷启动和优选队列
    std::vector<std::string> cold_boot_list;
    std::vector<std::string> thompson_opt_list;

    // 预先申请内存空间，防止resize发生元素复制
    cold_boot_list.reserve(thompson_opt_info_map_size);
    thompson_opt_list.reserve(thompson_opt_info_map_size);

    std::map<std::string, thompson_opt_info_t>::iterator iter;
    bool begin_tag = true;
    for (iter = thompson_opt_info_map.begin(); iter != thompson_opt_info_map.end(); ++iter) {
        try {
            if(g_switches_on(enable_init_select_mt_json) && begin_tag){
                select_mt_json = iter->first;
                begin_tag = false;
            }
            std::string mt_json = iter->first;
            thompson_opt_info_t thompson_data = iter->second;
            uint64_t eshow = thompson_data.get_eshow();
            uint64_t click = thompson_data.get_click();
            float cvr = thompson_data.get_cvr();
            // 优选数据还不够置信，走冷启动队列
            if ((eshow < confi_eshow && click < confi_click) || eshow == 0 || click == 0) {
                CDEBUG_LOG("mt_json[%s] eshow[%lu] or click[%lu] unbelievable and need cold boot",\
                        mt_json.c_str(), eshow, click);
                cold_boot_list.emplace_back(mt_json);
                continue;
            } else { // 走优选队列
                thompson_opt_list.emplace_back(mt_json);
                CDEBUG_LOG("mt_json[%s] eshow[%lu] and click[%lu] believable and enter the thompson opt",\
                        mt_json.c_str(), eshow, click);

                double beta_val = 0, beta_val_cali = 0;
                beta_val = beta(eshow, click);
                beta_val_cali = beta_val * cvr;
                CDEBUG_LOG("beta_val=[%.5f],beta_val_cali=[%.5f],max_beta_val=[%.5f]", 
                        beta_val, beta_val_cali, max_beta_val);
                if(beta_val_cali > max_beta_val) {
                    max_beta_val = beta_val_cali;
                    select_mt_json = mt_json;
                }
            }
        } catch(...) {
            CWARNING_LOG("select advanced mt id failed idea_id[%lu]", adv->idea_id);
            continue;
        }
    }

    uint32_t cold_boot_size = cold_boot_list.size();
    uint32_t thompson_opt_size = thompson_opt_list.size();
    srand(time(NULL));
    // 随机选择冷启动和优选队列
    uint32_t queue_chosen = (rand() % thompson_opt_info_map_size) + 1;
    if (FLAGS_bda_test) {
        queue_chosen = 1;
    }
    CDEBUG_LOG("list_size=[%u],cold_boot_size=[%u],thompson_opt_size=[%u],queue_chosen=[%u]",\
            thompson_opt_info_map_size, cold_boot_size, thompson_opt_size, queue_chosen);
    // 选择优选队列
    if (queue_chosen > cold_boot_size) {
        CDEBUG_LOG("join the thompson opt queue and thompson_opt_size=[%u]", thompson_opt_size);
        CDEBUG_LOG("select_mt_json[%s] selected by thompson opt", select_mt_json.c_str());
    } else { // 选择冷启动队列
        if (cold_boot_size <= 0) {
            return -1;
        }
        uint32_t index_chosen = rand() % cold_boot_size;
        if (FLAGS_bda_test) {
            index_chosen = 0;
        }
        select_mt_json = cold_boot_list[index_chosen];
        CDEBUG_LOG("join the cold boot queue and cold_boot_size=[%u]", cold_boot_size);
        CDEBUG_LOG("text[%s] selected by cold boot", select_mt_json.c_str());
    }
    return 0;
}


enum StageIdType {
    BABY_STAGE           = 2,
    KINDER_GARTEN_STAGE  = 4,
    PRIMARY_STAGE        = 8,
    JUNIOR_STAGE         = 16,
    HIGH_STAGE           = 32,
};

enum StageIdValue {
    LITTLE_BABY_VALUE    = 70021300,
    BABY_VALUE           = 70021400,
    KINDER_GARTEN_VALUE  = 70021500,
    PRIMARY_VALUE        = 70021600,
    JUNIOR_VALUE         = 70021700,
    HIGH_VALUE           = 70021800,
};

enum AssetValue {
    HAVE_CAR             = 70130201,
    NOT_HAVE_CAR         = 70130202,
    CAR_UNKNOWN          = UINT64_MAX,
};

uint64_t change_stage_id_from_intent(uint64_t invest_will) {
    uint64_t new_stage_id = 0;
    
    if ((invest_will & HIGH_STAGE) == HIGH_STAGE) {
        new_stage_id = HIGH_VALUE;
    }
    if ((invest_will & JUNIOR_STAGE) == JUNIOR_STAGE) {
        new_stage_id = JUNIOR_VALUE;
    }
    if ((invest_will & PRIMARY_STAGE) == PRIMARY_STAGE) {
        new_stage_id = PRIMARY_VALUE;
    }
    if ((invest_will & KINDER_GARTEN_STAGE) == KINDER_GARTEN_STAGE) {
        new_stage_id = KINDER_GARTEN_VALUE;
    }
    if ((invest_will & BABY_STAGE) == BABY_STAGE) {
        new_stage_id = BABY_VALUE;
    }
    CDEBUG_LOG("in func change_stage_id_from_intent, new_stage_id is [%lu]", new_stage_id);
    return new_stage_id;
}

uint64_t add_uas_stage_to_invest_will(uint64_t old_stage_id, uint64_t invest_will) {
    uint64_t add_stage = 0;
    uint64_t u_63 = (uint64_t)1 << 63;
    uint64_t u_62 = (uint64_t)1 << 62;
    uint64_t u_61 = (uint64_t)1 << 61;

    uint64_t litte_baby = u_61;
    uint64_t baby = u_62;
    uint64_t kinder_garten = u_63;
    uint64_t primary = u_62 | u_61;
    uint64_t junior = u_63 | u_61;
    uint64_t high = u_63 | u_62;
    uint64_t k_other = u_63 | u_62 | u_61;
    switch (old_stage_id) {
        case LITTLE_BABY_VALUE:
            add_stage |= litte_baby;
            break;
        case BABY_VALUE:
            add_stage |= baby;
            break;
        case KINDER_GARTEN_VALUE:
            add_stage |= kinder_garten;
            break;
        case PRIMARY_VALUE:
            add_stage |= primary;
            break;
        case JUNIOR_VALUE:
            add_stage |= junior;
            break;
        case HIGH_VALUE:
            add_stage |= high;
            break;
        case UINT64_MAX:
            add_stage = 0;
            break;
        default:
            add_stage |= k_other;
            break;
    }
    return add_stage;
}

uint64_t add_uas_asset_to_invest_will(uint64_t old_asset_id) {
    uint64_t add_asset = 0;
    uint64_t u_60 = (uint64_t)1<<60;
    uint64_t u_59 = (uint64_t)1<<59;
    switch (old_asset_id) {
        case HAVE_CAR:
            add_asset |= (u_60 | u_59);
            break;
        case NOT_HAVE_CAR:
            add_asset |= u_60;
            break;
        case CAR_UNKNOWN:
            add_asset = 0;
            break;
        default:
            add_asset = 0;
            break;
    }
    return add_asset;
}

void split_string_to_vec(const char* str, const char sep, std::vector<string>* vec) {
    if (nullptr == vec) {
        return;
    }

    for (base::StringSplitter s(str, sep); s; ++s) {
        //std::string tmp_str(s.field(), s.length());
        vec->emplace_back(s.field(), s.length());
    }
    CDEBUG_LOG("vec_size[%u]", vec->size());
}

std::string get_noblank_target_url(advt_data_t* adv) {
    CHECK_STAT((adv != NULL), "", "adv is null");
    std::string target_url(adv->target_url);
    size_t found_index = target_url.find_first_of('?');
    if (found_index != target_url.npos) {
        target_url = target_url.substr(0, found_index);
    }
    if (!target_url.empty() && target_url.compare(BLANK_DXD_TARGET_URL) != 0) {
        return target_url;
    }
    return "";
}

void generate_bdvid_v2(ThreadData& td, advt_data_t& adv_data, std::string& bd_vid_str) {
    CDEBUG_LOG("bdvid_v2 builder search_id[%lu] cmatch[%d] rank[%u] ideaid[%lu]", 
            td.aspreq_data.qid_64, adv_data.cmatch, adv_data.rank, adv_data.idea_id);
    bd_vid_str += BdVidBuilder()
        .version(BdVid::VERSION_2)
        .style(BdVid::STYLE_B)
        .search_id(td.aspreq_data.qid_64)         // search_id & search_id_hex 皆可，按需选择
        .cmatch(adv_data.cmatch)
        .rank_1_based(adv_data.rank)                        // .rank_1_based & rank_0_based 皆可，按需选择
        .opt_from(OptFrom::FEED_CPC)            // opt_from & click_type 皆可，优先使用 opt_from
        .idea_id(adv_data.idea_id)
        .build()
        .encode();
    
    CDEBUG_LOG("bdvid_v2 builder generate bdvid[%s]", bd_vid_str.c_str());
}

void generate_bdbxst_v2(ThreadData& td, advt_data_t& adv_data, std::string& bd_bxst_str) {
    CDEBUG_LOG("bdbxst_v2 builder search_id[%lu] cmatch[%d] rank[%u] user_id[%lu] word_id[%lu] passport_id[%lu] " \
        "cuid[%s] baiduid[%s] plan_id[%lu] unit_id[%lu] ideaid[%lu] winfo_id[%lu] pid[%u] cid[%u] bidword[%s] title[%s] " \
        "match_type[%u]", 
        td.aspreq_data.qid_64, adv_data.cmatch, adv_data.rank, adv_data.user_id, adv_data.word_id, 
        td.aspreq_data.passport_user_id, td.aspreq_data.mob_cuid, td.aspreq_data.baidu_id, 
        adv_data.plan_id, adv_data.unit_id, adv_data.idea_id, adv_data.winfo_id, td.aspreq_data.region_idx[0],
        td.aspreq_data.region_idx[1], adv_data.word.c_str(), adv_data.title.c_str(), adv_data.match_type);
    bd_bxst_str += BdBxstBuilder()
        .input_charset(Charset::GBK)
        .version(BdBxst::VERSION_2)
        .search_id(td.aspreq_data.qid_64)         // search_id & search_id_hex 皆可，按需选择
        .cmatch(adv_data.cmatch)
        .rank_1_based(adv_data.rank)                        // .rank_1_based & rank_0_based 皆可，按需选择
        .opt_from(OptFrom::FEED_CPC)            // opt_from & click_type 皆可，优先使用 opt_from
        .user_id      (adv_data.user_id)
        .word_id      (adv_data.word_id)
        .query_or_adqy("")
        .passport_id  (td.aspreq_data.passport_user_id)
        .cuid         (td.aspreq_data.mob_cuid)
        .baiduid      (td.aspreq_data.baidu_id)
        .plan_id      (adv_data.plan_id)
        .unit_id      (adv_data.unit_id)
        .idea_id      (adv_data.idea_id)
        .winfo_id     (adv_data.winfo_id)
        .pid          (td.aspreq_data.region_idx[0])
        .cid          (td.aspreq_data.region_idx[1])
        .bidword      (adv_data.word)
        .title        (adv_data.title)
        .match_type   (adv_data.match_type)
        .build()
        .encode();
    CDEBUG_LOG("bdbxst_v2 builder generate bdbxst[%s]", bd_bxst_str.c_str());
}

int multichar_split(const std::string_view& ori_str,
        const std::string_view& sep, std::vector<std::string>* result) {
    if (result == nullptr) {
        CWARNING_LOG("result is null");
        return -1;
    }
    try {
        size_t pos = 0;
        std::string_view tmp = ori_str;
        pos = tmp.find(sep);
        while (pos != std::string_view::npos) {
            result->emplace_back(tmp.substr(0, pos));
            tmp = tmp.substr(pos + sep.size());
            pos = tmp.find(sep);
        }
        result->emplace_back(tmp);
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }
    return 0;
}

bool is_inheritor(const advt_data_t* adv) {
    if (g_switches_on(enable_one_click_inherit) || g_switches_on(enable_one_click_inherit_only_q)) {
        if (!adv) return false;
        CDEBUG_LOG("one_click_inherit is_inheritor idea_id[%lu] is being inherited [%d] inheritor state [%d]", adv->idea_id, 
                adv->is_being_inherited, adv->inheritor_state);
        return adv->inheritor_state > INHERITOR_STATE_NON_INHERITED;
    } else {
        return adv && adv->inheritor_state > INHERITOR_STATE_NON_INHERITED;
    }
}

bool is_ocpc(const advt_data_t* adv) {
    if(!adv) return false;
    return adv->bid_type == OCPC_BID_TYPE && adv->ocpm_level == NO_OCPM_LEVEL;
}

bool is_ocpm(const advt_data_t* adv) {
    if(!adv) return false;
    return adv->ocpm_level == FROM_OCPC_SECOND_LEVEL && adv->charge_mode == 4;
}

// xujiaheng01
bool is_wechat_miniapp(const advt_data_t* const adv) {
    return adv && adv->trans_type == 49;
}

std::string gen_apk_sign(advt_data_t* adv, const ThreadData& td) {
    if (td.aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        if (!adv->app_id.empty()) {
            return adv->app_id;
        }
    } else {
        if (!adv->apk_name.empty()) {
            return adv->apk_name;
        }
    }
    return std::to_string(adv->user_id);
}

bool enable_filter_adv_backward(advt_data_t* adv, const ThreadData& td, uint32_t filter_id) {
    if (adv->is_filtered_forward) {
        CDEBUG_LOG("adv[%u] already filtered, filter_id[%u], new_filter_id[%u]", 
                adv->user_id, adv->filter_id, filter_id);
        return true;
    }
    if (adv->enable_asn_expand && td.enable_asn_expand[filter_id]) {
        adv->is_filtered_forward = true;
        adv->filter_id = filter_id;
        CDEBUG_LOG("recall adv[%u] for expand asn, filter_id[%u]", adv->user_id, filter_id);
        return true;
    }
    return false;
}

void get_redis_reply_text(const baidu::rpc::RedisReply &reply, std::string &reply_str) {
    if (reply.is_nil()) {
        ;
    } else if (reply.is_string()) {
        base::string_appendf(&reply_str, "%s", reply.c_str());
    } else if (reply.is_integer()) {
        base::string_appendf(&reply_str, "%d", reply.integer());
    } else if (reply.is_array()) {
        base::string_appendf(&reply_str, "%d", reply.size());
    } else if (reply.is_error()) {
        base::string_appendf(&reply_str, "%s", reply.error_message());
    }
}

void replace_title_wildcard(
        std::string in_title,
        std::string& out_title,
        std::string& desc,
        const char*& wildcard) {
    std::size_t pos = in_title.find(wildcard);
    while (pos != std::string::npos) {
        out_title += in_title.substr(0, pos) + desc;
        in_title = in_title.substr(pos + strlen(wildcard));
        pos = in_title.find(wildcard);
    }
    out_title += in_title;
}

void replace_title_wildcard(
        std::string& title, 
        const std::string& desc, 
        const std::string& wildcard) {
    size_t desc_len = desc.size();
    size_t wildcard_len = wildcard.size();
    std::size_t pos = title.find(wildcard);
    while (pos != std::string::npos) {
        title.replace(pos, wildcard_len, desc);
        pos = title.find(wildcard, pos + desc_len);
    }
}


void insert_deviceid_to_map(ThreadData& td, std::map<bsl::string, uint32_t>* contain, 
        const bsl::string &prefix, uint32_t device_id_bits, uint32_t value) {
    std::vector<const char*> device_ids{
        td.aspreq_data.device_id, 
        td.aspreq_data.imei, 
        td.aspreq_data.oaid, 
        td.aspreq_data.idfa
    };

    for (uint32_t i = 0; i < device_ids.size(); i++) {
        if ((1 << i & device_id_bits) > 0 && strlen(device_ids[i]) > 7) {
            bsl::string temp;
            temp.appendf("%s_%s", prefix.c_str(), device_ids[i]);
            contain->emplace(temp, value);
            CDEBUG_LOG("map insert key[%s] value[%u]", temp.c_str(), value);
        }
    }
}

// 需要同步修改filter.cpp 中的fill redis逻辑
void iaa_fill_redis_key(ThreadData& td, RedisHelper* p_redis, 
        const feed::feedas::new_dict::z::BuySellRedisInfo::V* _redis_ptr, 
        const char* app_sid, const char* prefix, const char* redis_type,
        uint32_t redis_index) {

    if (p_redis == nullptr) {
        return;
    }
    // redis不可用时，不再构造key
    if (!p_redis->get_status()) {
        CDEBUG_LOG("disable redis[%s]", p_redis->redis_client_name.c_str());
        return;
    }
    const feed::feedas::new_dict::z::BuySellRedisInfo::V* redis_ptr = _redis_ptr == nullptr ? 
            BuySellRedisInfo::seek(app_sid) : _redis_ptr;
    if (redis_ptr && redis_ptr->redis_infos_size() > redis_index) {
        uint32_t device_id_bits = redis_ptr->device_id_bits();
        uint32_t key_ttl = redis_ptr->redis_infos(redis_index).ttl();
        uint32_t redis_thr = redis_ptr->redis_infos(redis_index).value();
        CDEBUG_LOG("%s redis appsid[%s] device_id_bits[%u] key_ttl[%u] value[%u]",
                redis_type, app_sid, device_id_bits, key_ttl, redis_thr);
        if (key_ttl > 0) {
            p_redis->redis_compare_value = redis_thr;
            bsl::string temp;
            temp.appendf("%s_%s", redis_type, prefix);
            insert_deviceid_to_map(td, &p_redis->redis_keys, temp, device_id_bits, key_ttl);
        }
    }
}

advt_data_t* find_top_adv(adv_list_t* advlist) {
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return NULL;
    }
    advt_data_t* adv_top1 = NULL;
    for (adv_list_t::iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv_top1 == NULL || adv->multarget_pricesort_score > adv_top1->multarget_pricesort_score) {
            adv_top1 = adv;
            CDEBUG_LOG("find adv_top1[%lu], multarget_pricesort_score[%.1f]",
                    adv->idea_id, adv->multarget_pricesort_score);
        }
    }
    if (adv_top1 == NULL) {
        CDEBUG_LOG("top1 adv is NULL!");
        return NULL;
    }
    
    return adv_top1;
}

void print_fete_trace_log(const uint64_t sid,
                          const char* module,
                          const char* type,
                          const google::protobuf::Message* message,
                          int shard) {
    if (module == nullptr || type == nullptr || message == nullptr) {
        return;
    }

    std::string data;
    if (!ProtoMessageToJson(*message, &data)) {
        CWARNING_LOG("failed to trans module[%s] type[%s] shard[%d] message to json", module, type, shard);
        return;
    }

    if (shard < 0) {
        com_writelog(type, "{\"sid\":\"%016lx\",\"module\":\"%s\"}\x01\x01%s",
                     sid, module, data.c_str());
    } else {
        com_writelog(type, "{\"sid\":\"%016lx\",\"module\":\"%s\",\"shard\":%d}\x01\x01%s",
                     sid, module, shard, data.c_str());
    }
}

void write_rpc_empty_response(baidu::rpc::ClosureGuard* closure_guard,
                              baidu::rpc::NsheadMessage* response,
                              feedas_feed::asp_res_t* asp_res_idl,
                              itp::res_writer_t<feedas_feed::asp_res_t>* asp_res_writer,
                              uint32_t time_sign,
                              char* id_list_buf,
                              uint32_t sid) {
    CHECK_NULL_VOID(closure_guard);
    CHECK_NULL_VOID(response);
    CHECK_NULL_VOID(asp_res_idl);
    CHECK_NULL_VOID(asp_res_writer);
    CHECK_NULL_VOID(id_list_buf);

    im::remix::buffer response_buff; // will malloc mem, free by destructor
    try {
        // make resposne
        asp_res_idl->clear();

        asp_res_idl->set_version(ASP_BS_RES_VERSION3);
        asp_res_idl->set_flag(3);
        asp_res_idl->set_time_sign(time_sign);
        if (FLAGS_bda_test){
            asp_res_idl->set_time_sign(0);
        }
        asp_res_idl->set_ovlexp_id(id_list_buf);
        asp_res_idl->set_bes_level(0);

        // pack response
        asp_res_writer->clear();
        if (asp_res_writer->set_user_data(asp_res_idl) < 0) {
            CFATAL_LOG("failed to set_asp_res_idl");
            return;
        }

        char* response_body = response_buff.c_str();
        int body_len = asp_res_writer->pack_data(response_body, response_buff.capacity());
        if (body_len < 0) {
            CWARNING_LOG("write_rpc_empty_response, write sid[%lu] response failed to pack res data", sid);
            return;
        }
        response_buff.set_used(body_len + sizeof(nshead_t));
        CDEBUG_LOG("write_rpc_empty_response, write sid[%lu] response with len[%lu]", sid, body_len + sizeof(nshead_t));
        nshead_t *ns_head = (nshead_t *) response_body;
        ns_head->id = feedas_feed::ASP_IDL_MAGICNUM;

        // write result to response
        response->head = *(baidu::rpc::nshead_t*) response_buff.c_str();
        response->body.append(response_buff.c_str() + sizeof(nshead_t), response_buff.used() - sizeof(nshead_t));

    } catch (...) {
        CWARNING_LOG("write_rpc_empty_response, write sid[%lu] response failed", sid);
        return;
    }
}

bool trade_tag_seek_dict(ThreadData& td, advt_data_t* adv, const std::function<bool(uint32_t, uint32_t)>& func) {
    CDEBUG_LOG("size media_tag[%u] user_tag[%u]", td.trade_tags.size(), adv->trade_tags.size());
    for (auto media_tag: td.trade_tags) {
        for (auto user_tag: adv->trade_tags) {
            if (func(media_tag, user_tag)) {
                CDEBUG_LOG("func media_tag[%u] user_tag[%u] true", media_tag, user_tag);
                return true;
            }
            CDEBUG_LOG("func media_tag[%u] user_tag[%u] false", media_tag, user_tag);
        }
    }
    return false;
}

}
}

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
