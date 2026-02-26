#ifndef APP_ECOM_FEED_FEEDAS_UPIN_DATA_H
#define APP_ECOM_FEED_FEEDAS_UPIN_DATA_H

#include <vector>
#include "ugate_interface.pb.h"
#include "common_data_struct.h"

namespace feed {
namespace feedas {

static const uint32_t MAX_UPIN_TERM_LENGTH = 1024;
static const uint32_t MAX_ERISED_QUERY_PROFILE_NUM = 10;
static const uint32_t ERISED_INTEREST_WEIGHT_THR = 40;

const uint32_t MAX_APP_NAME_LENGTH = 1024;
const uint32_t MAX_APP_LAST_USE_TIME_LENGTH = 20;

const uint32_t MAX_AOD_FACE_INFO_LEN = 1024;

const uint32_t MAX_VIDEO_FEATURE_TEXT_LEN = 1024;

#ifndef PATH_SIZE
#define PATH_SIZE 1024
#endif

struct dt_interest_t {
    dt_interest_t() : weight_transfer(1), interestq(0), interestq_pv(0) { }
    uint64_t id;
    uint32_t weight;
    uint32_t weight_transfer;
    uint64_t interestq;
    uint64_t interestq_pv;
};

struct dt_app_info_t {
    char app_name[MAX_APP_NAME_LENGTH];
    vector<std::string> package_name;
    uint32_t recent_use_frequency;
    uint64_t last_in;
    char last_use[MAX_APP_LAST_USE_TIME_LENGTH];
    uint32_t install_timestamp;

    dt_app_info_t() {
        clear();
    }

    void clear() {
        app_name[0] = '\0';
        package_name.clear();
        recent_use_frequency = 0;
        last_in = 0;
        last_use[0] = '\0';
        install_timestamp = 0;
    }
};

struct dt_intent_t {
    int32_t type;
    char word[MAX_UPIN_TERM_LENGTH];
    int32_t weight;
    uint32_t update_time;
};

struct wise_dt_attr_info_t {
    wise_dt_attr_info_t () {
        update_time = 0;
        age_id = 0;
        age_v2_id = 0;
        age_weight = 0;
        gender_id = 0;
        gender_weight = 0;
        age_v2_confidence = 0;
        gender_confidence = 0;
        marriage_confidence = 0;
        edu_confidence = 0;
        query_profile[0] = '\0';
        trade_id = 0;
        income_id = 0;
        constellation_id = 0;
        stage_id = 0;
        stage_weight = 0;
        marriage_id = 0;
        agepoint_id = 0;
        asset_id = 0;
        educational_level_id = 0;
        education_weight = 0;
        job_id = 0;
        consumption_id = 0;
        car_level_id = 0;
        house_level_code = 0;
        house_level_rank = 0;
        dt_applist_new = "";
        video_profile_weekday_clks = "";
        video_profile_daytime_clks = "";
        video_profile_gapday_clks = "";
        video_profile_truncate = "";
        video_profile_truncate_tag = "";
        acg_v2_baixin_r0 = -1.0;
        acg_v2_baixin_r1 = -1.0;
        acg_v2_an_fraudv1_r0 = -1.0;
        acg_v2_an_fraudv1_r1 = -1.0;
        acg_v2_an_fraudv2_r0 = -1.0;
        acg_v2_an_fraudv2_r1 = -1.0;
        acg_v2_an_fraudv2_r2 = -1.0;
        acg_v2_jiexin_score = -1.0;
        acg_v2_paipaidai_score = -1.0;
        acg_v2_wx_score = -1.0;
        acg_v2_za_score = -1.0;
        acg_v2_person_credit = -1.0;
        acg_v2_high_consumer = -1.0;
        acg_v2_job_stable = -1.0;
        acg_v2_za_fraud = -1.0;
        acg_v2_small_break = -1.0;
        acg_v2_after_mid_break = -1.0;
        acg_v2_mid_break = -1.0;
    }
    uint32_t update_time;
    uint32_t age_id;
    uint32_t age_v2_id;
    uint32_t age_weight;
    uint32_t gender_id;
    uint32_t gender_weight;
    uint32_t age_v2_confidence;
    uint32_t gender_confidence;
    uint32_t marriage_confidence;
    uint32_t edu_confidence;
    std::vector<dt_interest_t> dt_interest_vector;
    char query_profile[MAX_UPIN_TERM_LENGTH];
    std::vector<dt_intent_t> dt_intent_vector;             //短期意图词
     //std::vector<dt_interest_t> kaiwu_interest_vector;
     ////此字段对应kaiwu模块的kaiwu_interest_list字段
    uint64_t trade_id;
    uint64_t income_id;
    uint64_t constellation_id;
    uint64_t stage_id;
    uint32_t stage_weight;
    uint64_t marriage_id;
    std::vector<dt_app_info_t> dt_applist;
    bsl::string dt_applist_new;
    uint64_t agepoint_id;
    uint64_t asset_id;
    uint64_t educational_level_id;
    uint32_t education_weight;
    uint64_t job_id;
    uint64_t consumption_id;
    uint64_t car_level_id;
    uint64_t house_level_code;
    uint64_t house_level_rank;
    bsl::string dt_deviceinfo;
    std::vector<uint32_t> dt_consum_intent_list;
    bsl::string video_profile_weekday_clks;
    bsl::string video_profile_daytime_clks;
    bsl::string video_profile_gapday_clks;
    bsl::string video_profile_truncate;
    bsl::string video_profile_truncate_tag;
    std::vector<uint64_t> dt_applist_hfreq_vector;
    std::vector<uint64_t> dt_applist_lfreq_vector;
    float acg_v2_baixin_r0;
    float acg_v2_baixin_r1;
    float acg_v2_an_fraudv1_r0;
    float acg_v2_an_fraudv1_r1;
    float acg_v2_an_fraudv2_r0;
    float acg_v2_an_fraudv2_r1;
    float acg_v2_an_fraudv2_r2;
    float acg_v2_jiexin_score;
    float acg_v2_paipaidai_score;
    float acg_v2_wx_score;
    float acg_v2_za_score;
    float acg_v2_person_credit;
    float acg_v2_high_consumer;
    float acg_v2_job_stable;
    float acg_v2_za_fraud;
    float acg_v2_small_break;
    float acg_v2_after_mid_break;
    float acg_v2_mid_break;
};

struct video_profile_tag_t {
    video_profile_tag_t() {
        clear();
    }
    void clear() {
        tag = "";
        weight = 0.0;
        ts = 0;
    } 
    std::string tag;
    float weight;
    uint32_t ts;
}; 

struct video_occasion_t {
    video_occasion_t() {
        clear();
    }
    void clear() {
        position_x = 0;
        position_y = 0;
        start_time = 0;
        duration = 0;
        type = 0;
    }
    uint32_t position_x;    //展现位置
    uint32_t position_y;
    uint32_t start_time;    //展现时间点
    uint32_t duration;      //展现时长
    uint32_t type;          //广告类型
};

struct video_feature_t {
    video_feature_t() {
        clear();
    }
    void clear() {
        occasion_vector.clear();
    }
    std::vector<video_occasion_t> occasion_vector;
};

struct haokan_interest_t {
    haokan_interest_t() {
        id = 0;
        weight = 0;
    }

    uint64_t id;
    uint32_t weight;
};

struct attention_rank_item {
    attention_rank_item() {
        term = "";
        rank_score = 0.0;
    }
    std::string term;
    float rank_score;
};

} // namespace feedas
} // namespace feed
#endif

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
