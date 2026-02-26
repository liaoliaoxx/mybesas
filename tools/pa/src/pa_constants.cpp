/***************************************************************************
 *
 * Copyright (c) 2020 baidu.com All Rights Reserved
 *
 **************************************************************************/
 
/**
 * @file pa_constants.cpp
 * @author huanghaixin(huanghaixin01@baidu.com)
 * @date 2020/09/08 18:03:54
 * @version $Revision$
 * @brief
 *
 **/

#include "pa_constants.h"
#include "feedas_utils.h"
#include "shantou_req.pb.h"
#include "pdr_enum.pb.h"

namespace feed {
namespace feedas {

const char* const OS_TEXT[] = {
    "\xca\xd6\xbb\xfa\xd3\xc3\xbb\xa7", // 手机用户
    "\xc6\xbb\xb9\xfb\xd3\xc3\xbb\xa7", // 苹果用户
    "\xb0\xb2\xd7\xbf\xd3\xc3\xbb\xa7", // 安卓用户
    "\xca\xd6\xbb\xfa\xd3\xc3\xbb\xa7" // 手机用户
};

const char* const WEEKDAY_TEXT[] = {
    "\xd0\xc7\xc6\xda\xcc\xec", // 星期天
    "\xd0\xc7\xc6\xda\xd2\xbb", // 星期一
    "\xd0\xc7\xc6\xda\xb6\xfe", // 星期二
    "\xd0\xc7\xc6\xda\xc8\xfd", // 星期三
    "\xd0\xc7\xc6\xda\xcb\xc4", // 星期四
    "\xd0\xc7\xc6\xda\xce\xe5", // 星期五
    "\xd0\xc7\xc6\xda\xc1\xf9"  // 星期六
};

const char* const MONTH_TEXT[] = {
    "1\xd4\xc2",            // 1月
    "2\xd4\xc2",            // 2月
    "3\xd4\xc2",            // 3月
    "4\xd4\xc2",            // 4月
    "5\xd4\xc2",            // 5月
    "6\xd4\xc2",            // 6月
    "7\xd4\xc2",            // 7月
    "8\xd4\xc2",            // 8月
    "9\xd4\xc2",            // 9月
    "10\xd4\xc2",           // 10月
    "11\xd4\xc2",           // 11月
    "12\xd4\xc2"            // 12月
};

static const char* lingchen     = "\xc1\xe8\xb3\xbf"; // 凌晨
static const char* zaochen      = "\xd4\xe7\xb3\xbf"; // 早晨
static const char* shangwu      = "\xc9\xcf\xce\xe7"; // 上午
static const char* zhongwu      = "\xd6\xd0\xce\xe7"; // 中午
static const char* xiawu        = "\xcf\xc2\xce\xe7"; // 下午
static const char* wanshang     = "\xcd\xed\xc9\xcf"; // 晚上

// 机型相关
const char* DFT_SHOU_JI = "\xc6\xbb\xb9\xfb"; // 苹果

const char* const HOUR_TEXT[] = {
    lingchen, lingchen, lingchen, lingchen, lingchen, lingchen,          // 0-5
    zaochen, zaochen, zaochen,                                           // 6-8
    shangwu, shangwu,                                                    // 9-10
    zhongwu, zhongwu,                                                    // 11-12
    xiawu, xiawu, xiawu, xiawu,                                          // 13-16
    wanshang, wanshang, wanshang, wanshang, wanshang, wanshang, wanshang // 17-23
};

// 模板参数相关
const char* PRODUCT_TEPL_START_WITH = "${";
const char* PRODUCT_TEPL_END_WITH = "}";
const char* NOT_PRODUCT_TEPL_START_WITH = "{{";
const char* NOT_PRODUCT_TEPL_END_WITH = "}}";
const char* FEEDAS_NOT_PRODUCT_TEPL_START_WITH = "#{";
const char* FEEDAS_NOT_PRODUCT_TEPL_END_WITH = "}";

const char* FUNCTION_TEPL_START_WITH = "FUNC[[";
const char* FUNCTION_TEPL_END_WITH = "]]";

// d平台相关
const char* OVLEXP_PATH_MODULE_NAME = "platform";

const uint64_t RT_LOOKALIKE_FEATURE_WEIGHT = 100;

DEFINE_SIGN(USER_ID)
DEFINE_SIGN(UNIT_ID)
DEFINE_SIGN(PLAN_ID)
DEFINE_SIGN(IDEA_ID)
DEFINE_SIGN(MT_ID)
DEFINE_SIGN(PRODUCT_SET_ID)
DEFINE_SIGN(PRODUCT_ID)
DEFINE_SIGN(DEVICE_ID)
DEFINE_SIGN(DEVICE_ID_TYPE)
DEFINE_SIGN(EXTERNAL_FLOW_TYPE)
DEFINE_SIGN(CLICK_ID)
DEFINE_SIGN(CLICK_KEY)
DEFINE_SIGN(TRIGGER_ID)
DEFINE_SIGN(U__BIDWORD)
DEFINE_SIGN(U__CITY)
DEFINE_SIGN(U__MB)
DEFINE_SIGN(UBIDWORD)
DEFINE_SIGN(UCITY)
DEFINE_SIGN(UDISTRICT)
DEFINE_SIGN(UREGION)
DEFINE_SIGN(UOS)
DEFINE_SIGN(BACKAPP)
DEFINE_SIGN(ADV_FLOW_TYPE)
DEFINE_SIGN(IDFA)
DEFINE_SIGN(IMEI)
DEFINE_SIGN(IDFA_MD5)
DEFINE_SIGN(IMEI_MD5)
DEFINE_SIGN(IDFA_MD5_UP)
DEFINE_SIGN(IMEI_MD5_UP)
DEFINE_SIGN(IDFA_MD5_B64)
DEFINE_SIGN(IMEI_MD5_B64)
DEFINE_SIGN(IP)
DEFINE_SIGN(PAIMG_CDN)
DEFINE_SIGN(PAIMG_CDN_HUITU)
DEFINE_SIGN(PA_HUITU_VIDEO)
DEFINE_SIGN(HUITU_ID)
DEFINE_SIGN(PA_VIDEO_PREFIX)
DEFINE_SIGN(HUITU_VERSION)
DEFINE_SIGN(WIDTH)
DEFINE_SIGN(HEIGHT)
DEFINE_SIGN(PAIMG_RZ)
DEFINE_SIGN(E__MONTH)
DEFINE_SIGN(E__WEEK)
DEFINE_SIGN(E__AMPM)
DEFINE_SIGN(EMONTH)
DEFINE_SIGN(EWEEK)
DEFINE_SIGN(EDATE)
DEFINE_SIGN(EAMPM)
DEFINE_SIGN(SLIDE_ITEM_COUNT)
DEFINE_SIGN(naUrl)
DEFINE_SIGN(imgNaUrl)
DEFINE_SIGN(outerID)
DEFINE_SIGN(duration)
DEFINE_SIGN(capacity)
DEFINE_SIGN(INNER_PRODUCT_ID)
DEFINE_SIGN(MORE_PRODUCT_IDS)
DEFINE_SIGN(userPortrait)
DEFINE_SIGN(reserved)
DEFINE_SIGN(ulkUrl)
DEFINE_SIGN(ulkScheme)

// 新增模板通配符
DEFINE_SIGN(U__AGE)
DEFINE_SIGN(U__GENDER)
DEFINE_SIGN(U__EDU)
DEFINE_SIGN(UAGE)
DEFINE_SIGN(UGENDER)
DEFINE_SIGN(UEDU)
DEFINE_SIGN(UINCOME)
DEFINE_SIGN(UTRADE)
DEFINE_SIGN(DMP_TAG_DEVICE_URL)

DEFINE_SIGN(PIC_ITEM_LIST)

DEFINE_SIGN(DOWNLOAD_URL_TYPE)
DEFINE_SIGN(DOWNLOAD_APP_ID)
DEFINE_SIGN(DOWNLOAD_DOC_ID)
DEFINE_SIGN(DOWNLOAD_APP_VERSION)
DEFINE_SIGN(DOWNLOAD_IOS_APP_URL)
DEFINE_SIGN(DOWNLOAD_APP_NAME)
DEFINE_SIGN(DOWNLOAD_APK_NAME)
DEFINE_SIGN(DOWNLOAD_DEVELOPER_NAME)
DEFINE_SIGN(DOWNLOAD_HAS_PERMISSION)
DEFINE_SIGN(DOWNLOAD_PRIVACY_URL)
DEFINE_SIGN(DOWNLOAD_PERMISSION_HEX)
DEFINE_SIGN(DOWNLOAD_APP_SCORE)
DEFINE_SIGN(monitorUrl)
DEFINE_SIGN(exposureUrl)
DEFINE_SIGN(title)
DEFINE_SIGN(videoId)
DEFINE_SIGN(zhitou_url)
DEFINE_SIGN(SESSION_ID)
DEFINE_SIGN(IMP_EXT)
DEFINE_SIGN(CLK_EXT)
DEFINE_SIGN(DP_EXT)
DEFINE_SIGN(SID)

DEFINE_SIGN(tpid)
DEFINE_SIGN(tcid)

DEFINE_SIGN(horizontalCover)
DEFINE_SIGN(bottomPicture)

const char* MT_COMP_RENDER_KEY_PREFIX = "mt_comp_key";

const char* IDEA_IMAGE_KEY = "imgUrl";
const char* IDEA_IMAGE_TEXT = "imgText";
const char* IDEA_IMAGE_TERGET_URL = "imgTargetUrl";
const char* IDEA_FLOAT_TEXT_KEY = "imgFloatText";
const char* IDEA_WATERMARK_MT_KEY = "imgWaterMark";
const char* IDEA_IMAGE_REPLACE_KEY = "imgImageReplace";
const char* IDEA_IMAGE_TEXT_2 = "imgText2";
const char* IDEA_IMAGE_PRICE_KEY = "imgPrice";

uint64_t IDEA_IMAGE_KEY_SIGN = create_sign64(IDEA_IMAGE_KEY);
uint64_t IDEA_IMAGE_TEXT_SIGN = create_sign64(IDEA_IMAGE_TEXT);
uint64_t IDEA_IMAGE_TERGET_URL_SIGN = create_sign64(IDEA_IMAGE_TERGET_URL);
uint64_t IDEA_FLOAT_TEXT_KEY_SIGN = create_sign64(IDEA_FLOAT_TEXT_KEY);
uint64_t IDEA_WATERMARK_MT_KEY_SIGN = create_sign64(IDEA_WATERMARK_MT_KEY);
uint64_t IDEA_IMAGE_REPLACE_KEY_SIGN = create_sign64(IDEA_IMAGE_REPLACE_KEY);
uint64_t IDEA_IMAGE_TEXT_2_SIGN = create_sign64(IDEA_IMAGE_TEXT_2);
uint64_t IDEA_IMAGE_PRICE_KEY_SIGN = create_sign64(IDEA_IMAGE_PRICE_KEY);

const char* VIDEO_POSTER_KEY = "poster";
uint64_t VIDEO_POSTER_KEY_SIGN = create_sign64(VIDEO_POSTER_KEY);
const char* IDEA_VIDEO_KEY = "videoUrl";
uint64_t IDEA_VIDEO_KEY_SIGN = create_sign64(IDEA_VIDEO_KEY);
const char* PA_VIDEO_PREFIX_KEY = "#{PA_VIDEO_PREFIX}";
const char* VIDEO_TEXT1_KEY = "videoText1";
uint64_t VIDEO_TEXT1_KEY_SIGN = create_sign64(VIDEO_TEXT1_KEY);
const char* VIDEO_TEXT2_KEY = "videoText2";
uint64_t VIDEO_TEXT2_KEY_SIGN = create_sign64(VIDEO_TEXT2_KEY);

const char* CITY_PRICE_KEY = "attributes.targetCityIdPrice";
uint64_t CITY_PRICE_KEY_SIGN = create_sign64(CITY_PRICE_KEY);
const char* CITY_DISCOUNT_KEY = "attributes.targetCityIdDiscount";
uint64_t CITY_DISCOUNT_KEY_SIGN = create_sign64(CITY_DISCOUNT_KEY);

const char* SEC_KILL_KEY = "attributes.secKillInfo";
uint64_t SEC_KILL_KEY_SIGN = create_sign64(SEC_KILL_KEY);

// 视频URL的商品库字段
const char * VIDEO_KEY = "attributes.videoUrl";
uint64_t VIDEO_KEY_SIGN = create_sign64(VIDEO_KEY);
const char * DEFAULT_VIDEO_URL = "https://jdvod.jcloudcache.com/vodtransgzp1251412368/7447398154673273798/v.f30.mp4";
const char * DEFAULT_VIDEO_URL_BMC = "http://ms.bdimg.com/dsp-image/549353392.mp4";

// 叠加mt对应的idea字段
const char * ATTACHED_STYLE_KEY = "ideaPluginGroup";
uint64_t ATTACHED_STYLE_KEY_SIGN = create_sign64(ATTACHED_STYLE_KEY);

const char * SUBTITLE_KEY = "subTitle";
uint64_t SUBTITLE_KEY_SIGN = create_sign64(SUBTITLE_KEY);

const char * TARGET_URL_KEY = "targetUrl";
uint64_t TARGET_URL_KEY_SIGN = create_sign64(TARGET_URL_KEY);

const char * TITLE_URL_KEY = "titleUrl";
uint64_t TITLE_URL_KEY_SIGN = create_sign64(TITLE_URL_KEY);
const char * TITLE_KEY = "title";
const char * BRAND_KEY = "brand";

const char * CATEGORY_KEY = "category";
const char * SUB_CATEGORY_KEY = "subCategory";
const char * THIRD_CATEGORY_KEY = "thirdCategory";
const uint64_t CATEGORY_KEY_SIGN = create_sign64(CATEGORY_KEY);
const uint64_t SUB_CATEGORY_KEY_SIGN = create_sign64(SUB_CATEGORY_KEY);
const uint64_t THIRD_CATEGORY_KEY_SIGN = create_sign64(THIRD_CATEGORY_KEY);

const char * LIVE_START_TIME = "live_start_time";
const char * LIVE_END_TIME = "live_end_time";

const char * VIDEO_ID_KEY = "videoId";
uint64_t VIDEO_ID_KEY_SIGN = create_sign64(VIDEO_ID_KEY);

const char * IMAGEURL_1 = "imgUrl_1";
uint64_t IMAGEURL_1_KEY_SIGN = create_sign64(IMAGEURL_1);

const char * DURATION_KEY = "duration";
uint64_t DURATION_KEY_SIGN = create_sign64(DURATION_KEY);
const char * IMAGE_TARGET_URL_KEY = "imgTargetUrl";

const char* PRODUCT_MAIN_IMAGE_KEY = "image";
uint64_t PRODUCT_MAIN_IMAGE_KEY_SIGN = create_sign64(PRODUCT_MAIN_IMAGE_KEY);
const char* PRODUCT_IMAGE_INDEX_BASE_KEY = "image_index";


const char* OUTER_PRODUCT_ID_KEY = "PRODUCT_ID";
const char* INNER_PRODUCT_ID_KEY = "INNER_PRODUCT_ID";

const char* FAKE_CLICK_URL_KEY = "fake_click_url";
const char* FAKE_CLICK_URL_VALUE = "http://paimgcdn.baidu.com/empty.gif";

const char* DLINK_URL_KEY = "naUrl";
const char* IMG_DLINK_URL_KEY = "imgNaUrl";

const char* ULK_URL_KEY = "ulkUrl";
const char* ULK_SCHEME_KEY = "ulkScheme";
const char* ULK_URL_BMC_KEY = "attributes.ulkUrl";
const char* ULK_SCHEME_BMC_KEY = "attributes.ulkScheme";

const char* MONITOR_URL = "monitorUrl";
const char* EXPOSURE_URL = "exposureUrl";
const char* AKEY_PARAM = "&akey=";
const char* EMPTY_STR = "";
const char* VALUE_ZERO_STR = "0";

const char* NEW_TITLE = "new_title";

const char* PICTURES_KEY = "pictures";

const char* RESERVED_KEY = "reserved";
const char* SITEID_KEY = "siteid";
const char* SJHAPPID_KEY = "sjhAppid";
const char* IMAGE_KEY = "image";
const char* NEW_DYNC_TITLE = "new_dync_title";
const char* DEFAULT_IMAGE_FP = "0";
const char* PIC_ITEM_LIST = "PIC_ITEM_LIST";

// 门店名称
const char* STORE_NAME_KEY = "\xc3\xc5\xb5\xea\xc3\xfb\xb3\xc6";
uint64_t STORE_NAME_KEY_SIGN = create_sign64(STORE_NAME_KEY);
// 门店url
const char* STORE_URL_KEY = "storeUrl";
uint64_t STORE_URL_KEY_SIGN = create_sign64(STORE_URL_KEY);

// 创意导航组件
const char* IDEACOMP_STOREDIST_DIST = "comp_storedist_dist";
const char* IDEACOMP_STOREDIST_URL = "comp_storedist_url";
uint64_t IDEACOMP_STOREDIST_DIST_SIGN = create_sign64(IDEACOMP_STOREDIST_DIST);
uint64_t IDEACOMP_STOREDIST_URL_SIGN = create_sign64(IDEACOMP_STOREDIST_URL);
// 创意卡券组件
const char* IDEACOMP_STORECOUPON_URL = "comp_storecoupon_url";
uint64_t IDEACOMP_STORECOUPON_URL_SIGN = create_sign64(IDEACOMP_STORECOUPON_URL);
// 创意电话组件
const char* IDEACOMP_STOREPHONE_PHONENUMBER = "comp_storephone_phonenumber";
uint64_t IDEACOMP_STOREPHONE_PHONENUMBER_SIGN = create_sign64(IDEACOMP_STOREPHONE_PHONENUMBER);
// 创意咨询组件
const char* IDEACOMP_STORECLUE_URL = "comp_storeclue_url";
uint64_t IDEACOMP_STORECLUE_URL_SIGN = create_sign64(IDEACOMP_STORECLUE_URL);

const char* KEY_MT_COMP_URL = "key_mt_comp_url";

const double MT_COMP_NAVIGATOR_100M = 100.0;
const double MT_COMP_NAVIGATOR_1KM = 1000.0;
const char* MT_COMP_NAVIGATOR_TEXT_FMT_INNER100M     = "<100m"; // <100米
const char* MT_COMP_NAVIGATOR_TEXT_FMT_INNER1KM      = "%.0lfm"; // <1公里
const char* MT_COMP_NAVIGATOR_TEXT_FMT_UPPER1KM      = "%.1lfkm"; // 大于1公里

// ADV_FLOW_TYPE的取值
const char* ADV_FLOW_TYPE_WISE = "wise";
const char* ADV_FLOW_TYPE_APP = "app";

const int CHINA_COUNTRY_CODE = 156;

const char* PRODUCT_PC_IMAGE_BASE_KEY = "attributes.pcImage";
const char* PRODUCT_WISE_IMAGE_BASE_KEY = "attributes.wiseImage";

const char* VV2H_HORIZONTAL_COVER = "horizontalCover";
const char* VV2H_BOTTOM_PICTURE = "bottomPicture";

const int PROD_VIDEO_IMAGE_INDEX_COUNT = 3;

// MT 转置升级, 默认的限制
const int PRODUCT_MORE_IMAGES_MAX_NUM = 5;
const int ADV_PRODUCT_MAX_NUM = 5;
const int ADV_IMGURL_MAX_NUM = 5;
const int NEED_PRODUCT_NUM_IS_ONE = 1;
const int NEED_PRODUCT_NUM_IS_THREE = 3;
const char* BMC_IMG_PREFIX = "http://ms.bdimg.com/dsp-image";
const char* MT_TRANS_MATERIAL_IMAGE_BASE_KEY = "material_image";
const int MT_TRANS_MATERIAL_IMAGE_MAX_NUM = 5;


// 先和pdr对齐
const std::unordered_map<uint32_t, uint32_t> AT_PROD_TRIGGER_CHANNEL_MAP = {
        {pa::pds::interface::PDR_KT_PRODUCT_TRIGGER, pa::pdr::interface::PRODUCT_KT},
        {pa::pds::interface::PDR_RT_PRODUCT_TRIGGER, pa::pdr::interface::PRODUCT_RT},
        {pa::pdr::interface::PRODUCT_KT, pa::pdr::interface::PRODUCT_KT},
        {pa::pdr::interface::PRODUCT_RT, pa::pdr::interface::PRODUCT_RT},
};

CONSTANT::CONSTANT() {

    for (int i = 0; i < _s_PRODUCT_ID_INDEX_NUM; ++i) {
        _outer_product_id_sign_list[i]
            = create_sign64(expand_key(OUTER_PRODUCT_ID_KEY, i));
        _inner_product_id_sign_list[i]
            = create_sign64(expand_key(INNER_PRODUCT_ID_KEY, i));
        _idea_image_sign_list[i]
            = create_sign64(expand_key(IDEA_IMAGE_KEY, i));
        _product_image_index_sign_list[i]
            = create_sign64(expand_key(PRODUCT_IMAGE_INDEX_BASE_KEY, i + 1));
        _product_pc_image_index_sign_list[i]
            = create_sign64(expand_key(PRODUCT_PC_IMAGE_BASE_KEY, i));
        _product_wise_image_index_sign_list[i]
            = create_sign64(expand_key(PRODUCT_WISE_IMAGE_BASE_KEY, i));
    }

    _image_related_key_set.insert(create_sign64(IDEA_IMAGE_KEY));
    _image_related_key_set.insert(create_sign64(IDEA_IMAGE_TEXT));
    _image_related_key_set.insert(create_sign64(IDEA_IMAGE_TERGET_URL));
    _image_related_key_set.insert(create_sign64(IDEA_FLOAT_TEXT_KEY));
    _image_related_key_set.insert(create_sign64(IDEA_WATERMARK_MT_KEY));
    _image_related_key_set.insert(create_sign64(IDEA_IMAGE_REPLACE_KEY));
    _image_related_key_set.insert(create_sign64(IDEA_IMAGE_TEXT_2));
    _image_related_key_set.insert(create_sign64(IMG_DLINK_URL_KEY));

    _other_image_key_set.insert(create_sign64(VIDEO_POSTER_KEY));
}

bool CONSTANT::is_image_related_key(uint64_t key_sign) {
    return instance()->_image_related_key_set.find(key_sign)
        != instance()->_image_related_key_set.end();
}

bool CONSTANT::is_image_related_key(const char* key) {
    return is_image_related_key(create_sign64(key));
}

bool CONSTANT::is_image_related_expand_key(const char* key, int& index,
                                           char* base_key, int size) {
    base::StringPiece sp;
    index = get_expand_index(key, &sp);
    if (index <= 0) {
        return false;
    }

    int copy_len = string_copy(base_key, size, sp.data(), sp.size());
    if (copy_len <= 0) {
        return false;
    }
    // snprintf(base_key, sp.size() + 1, "%s", sp.data());

    return is_image_related_key(base_key);
}

bool CONSTANT::is_other_image_key(uint64_t sign) {
    return instance()->_other_image_key_set.find(sign)
        != instance()->_other_image_key_set.end();
}

/**
 * 解析adrest返回商品域信息时，判断是否是图片key
 * 可以简单判断是否包含 image 的字符串
 * */
bool CONSTANT::is_product_image_key(const char* key) {

    if (key == NULL) {
        return false;
    }

    if (strcmp(key, "image") == 0) {
        return true;
    }

    static int image_index_len = strlen(PRODUCT_IMAGE_INDEX_BASE_KEY);
    if (strncmp(key, PRODUCT_IMAGE_INDEX_BASE_KEY, image_index_len) == 0) {
        return true;
    }

    return false;
}

/**
 * 判断是否是pc image key
 * */
bool CONSTANT::is_pc_image_key(const char* key) {
    if (strcmp(key, PRODUCT_PC_IMAGE_BASE_KEY) == 0) {
        return true;
    }
    return false;
}

/**
 * 判断是否是wise image key
 * */
bool CONSTANT::is_wise_image_key(const char* key) {
    if (strcmp(key, PRODUCT_WISE_IMAGE_BASE_KEY) == 0) {
        return true;
    }
    return false;
}

} //namespace feedas
} //namespace feed
/* vim: set et ts=4 sw=4 sts=4 tw=100: */
