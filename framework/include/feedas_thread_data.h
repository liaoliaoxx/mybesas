/***************************************************************************
 *
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/



/**
 * @file include/feedas_thread_data.h
 * @author fangyanwu(com@baidu.com)
 * @date 2016/11/29 20:02:05
 * @brief
 *
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_FEEDAS_THREAD_DATA_H
#define  APP_ECOM_FEED_FEEDAS_FEEDAS_THREAD_DATA_H

#include <for_fugue_lite/service.h>     // from besproxy not AServer
#include <bes_proxy_service.h>
#include "feedas_service.h"
#include "baidu/rpc/channel.h"
#include "baidu/rpc/redis.h"
#include <bftl.h>
#include <bsl/pool.h>
#include <bsl/pool/bsl_cachedpoolappend.h>
#include "el_container.h"
#include "remix_pub.h"
#include "feedas_adv_data.h"
#include "control_header.idl.h"
//#include "asp-interface/asp_if.idl.h"
#include "feedas-proto/asp_if.idl.h"
#include "common_data_struct.h"
#include "feedas_stringpool.h"
#include "general_trans_data.pb.h"
#include <bsl/string.h>
#include "simulation_pblog.pb.h"
#include "auto_diagnose_pblog.pb.h"
#include "feedas_debugpf_api.h"
#include <scwdef.h>
#include "feed_service.pb.h"
#include "andersen_xbox.pb.h"
#include "feedas_func_time_tracker.h"
#include "fengsui_log.h"
#include "feedas_funnel_info.pb.h"
#include "predictor_interface.pb.h"
#include "predictor_interface.pbz.h"
#include "eureka_user_session_interface.pbz.h"
#include "itp_header.pb.h"
#include "customercenter_client.h"
#include "tianlu_interface.pb.h"
#include "common_msg.pb.h"
#include "smallapp_judge_client.h"
#include "feedas_dict.h"
#include "mri/trace.h"
#include "feedas_mri_trace.h"
#include "pat_client.h"
#include "lite_intentservice_client.h"
#include "rtaserver_client.h"
#include "pdsuserq_client.h"
#include "feedas-proto/asp_cmd_def.h"
#include "elastic_manager.h"
#include "trochi_index_conf.yacl.h"
#include "feedas_mri_map.h"
#include "bes_req_dump.pb.h"
#include "bes_near_line_pblog.pb.h"
#include "redis_info.pb.h"
#include "bes_lp_sdk_profile.pb.h"
#include "bes_cuidbook.pb.h"
#include "bes_at_cuidbook.pb.h"
#include "bes_user.pb.h"
#include "bes_user_action.pb.h"
#include "bes_long_gs.pb.h"
#include "bes_user_action_xbox_exp.pb.h"
#include "bes_user_action_xbox.pb.h"
#include "rtaserver_bid_client.h"
#include "flow_header/flow_header.h"
#include "redis_helper.h"
#include "sonar_handler.h"
#include <smart_flow.h>
#include "besas_upload.pb.h"
#include "feedas_flow_control_manager.h"
#include "whole_log.h"
#include "besindex.pb.h"
#include "bes/nl/handler.h"
#include "nl_redis_writer.h"
#include "eyeserver.pb.h"
#include <adv_data.h>
#define TBB_PREVIEW_CONCURRENT_ORDERED_CONTAINERS 1
#include "tbb/concurrent_map.h"
#include "antiService_client.h"

namespace bes::proxy {
    ::google::protobuf::Arena* get_arena(im::fugue_lite::AsyncContext* _ctx);
    int set_nearline_info_ptr(im::fugue_lite::AsyncContext* ctx, std::vector<feed::FeedBsInfoItem>* target);
    const std::vector<::bes::index::BsPvGeneralTransInfo*>& get_bs_pv_general_trans_info(im::fugue_lite::AsyncContext* ctx);

    std::unordered_map<uint64_t, const feed::FeedBsInfoItem*>* get_bs_adv_resp(
                                                    im::fugue_lite::AsyncContext* ctx);

    AdvList* get_bs_ori_advlist(im::fugue_lite::AsyncContext* ctx);

    int64_t& get_besindex_cputm(im::fugue_lite::AsyncContext* ctx);

    int64_t& get_adplusindex_cputm(im::fugue_lite::AsyncContext* ctx);

    int64_t& get_besadv_cputm(im::fugue_lite::AsyncContext* ctx);

    int64_t& get_tradeindex_cputm(im::fugue_lite::AsyncContext* ctx);
}

namespace feed {
namespace feedas {
class PredictorGst;
using ResQualityArray = ::google::protobuf::RepeatedPtrField< feed::predictor::api::ResQuality >;
using PCacheWriteMap = std::map<uint64_t, ResQualityArray*>;
using PCacheReadMap = std::map<uint64_t, redis::PredictorCacheAdvItem*>;
using QDiffModeModelSet = std::set<std::pair<std::string, std::string>>;
#ifdef _SIMULATION
class ThreadData;
extern ThreadData td_simulation;
#endif
static const int MAX_ADV_FILTER_RECORD = 50;
static const uint32_t MAX_BUDGET_REQ_NUM = 8192;
static const uint32_t RTA_BID_IDEA = 3;

struct ParallelStrategyPluginStats;

enum merged_pid_cid_value {
    DEFAULT_MERGE_VALUE = 0,
    MERGE_UAS_SOURCE = 1,
    MERGE_JINGYU_SOURCE = 2,
    DEFAULT_MERGE_MAGIC = 1000,
};

enum adv_flt_remain_reason{
    BS_TRUNCATE_REMAIN_NUM = 0,
    MINBID_FLT_REMAIN_NUM = 1,
    CTR_FLT_REMAIN_NUM = 2,
    CPM_FLT_REMAIN_NUM = 3,
    AS_TRUNCATE_REMAIN_NUM = 4,
    DYNAMIC_VCG_FLT_REMAIN_NUM = 5,
    UBMQ_TRUNCATE_REMAIN_NUM = 6,
    MINOBID_FLT_REMAIN_NUM = 7,
    ADV_FLT_REMAIN_REASON_CNT
};

enum adv_flt_remain_type{
    OCPC_REMAIN = 0,
    OCPC_LAB_REMAIN = 1,
    PROGRAM_IDEA_REMAIN = 2,
    ADV_FLT_REMAIN_TYPE_CNT
};

enum adv_monitor_type {
    IS_VALID = 0,
    MATCH_TYPE = 1,
    BID = 2,
    PRICE = 3,
    CHARGE_RATE = 4,
    CTRQ = 5,
    ADV_MONITOR_COUNT = 6,
};

enum adv_filter_type {
    ORI_NUM = 0,
    DISLIKE_FLT_NUM = 1,
    SHOW_WINFO_FLT_NUM = 2,
    UPIN_WINFO_FLT_NUM = 3,
    SHOW_USER_FLT_NUM = 4,
    UPIN_USER_FLT_NUM = 5,
    SHOW_IDEA_FLT_NUM = 6,
    UPIN_IDEA_FLT_NUM = 7,
    UPIN_PLAN_FLT_NUM = 8,
    BS_TRUNCATE_NUM = 9,
    TRADE2_BL_FLT_NUM = 10,
    USER_BL_FLT_NUM = 11,
    PLAN_BL_FLT_NUM = 12,
    IDEA_BL_FLT_NUM = 13,
    WINFO_BL_FLT_NUM = 14,
    MINBID_FLT_NUM = 15,
    CTR_FLT_NUM = 16,
    CPM_FLT_NUM = 17,
    USER_DEDUP_NUM = 18,
    UNIT_DEDUP_NUM = 19,
    PLAN_DEDUP_NUM = 20,
    AS_TRUNCATE_NUM = 21,
    ADV_REAMIN_NUM = 22,
    SHOW_FDMC_FLT_NUM = 23,
    IDEA_ROI_FLT_NUM = 24,
    UNIT_ROI_FLT_NUM = 25,
    PLAN_ROI_FLT_NUM = 26,
    USER_ROI_FLT_NUM = 27,
    SRC_URL_MINBID_FLT_NUM = 28,
    CONSTANT_SPEED_FLT_NUM = 29,
    UPIN_TITLE_FLT_NUM = 30,
    UPIN_FDMCID_FLT_NUM = 31,
    SUBJECT_DEDUP_NUM = 32,
    BRAND_DEDUP_NUM = 33,
    TITLE_DEDUP_NUM = 34,
    UPIN_SUBJECT_FLT_NUM = 36,
    UPIN_BRAND_FLT_NUM = 37,
    ROIQ_THRD_FLT_NUM = 38,
    TOTAL_IDEA_LIMIT_FLT_NUM = 39,
    MATCHTYPE_IDEA_LIMIT_FLT_NUM = 40,
    DYNAMIC_VCG_FLT_NUM = 41,
    BRAND_FREQ_CPM_FLT_NUM = 43,
    PROCESS_MT_3_TO_1_FLT_NUM = 44,
    OC_BT_FLT_NUM = 45,
    OC_VC_FLT_NUM = 46,
    DISLIKE_TRADE2_FLT_NUM = 49,
    RICHQ_FLT_NUM = 50,
    CONSTANT_PROBABI_FIL_NUM = 51,
    INSTALLED_APP_FLT_NUM = 52,
    SEPERATE_CONSUME_FLT_NUM = 53,
    UPIN_TITLE_SIM_FLT_NUM = 54,
    SRC_MT_FLT_NUM = 55,
    SRC_SHOW_ADV_NUM = 56,
    UPIN_TRADE2_FLT_NUM = 57,
    SHOW_TRADE2_FLT_NUM = 58,
    TOTAL_SAME_USER_IDEA_LIMIT_FLT_NUM = 59,
    MATCHTYPE_SAME_USER_IDEA_LIMIT_FLT_NUM = 60,
    UPIN_MT_FLT_NUM = 61,
    ENTITY_BL_FLT_NUM = 62,
    PV_DEDUP_FLT_NUM = 63,
    CMATCH_PLAN_CHARGE_FLT_NUM = 64,
    CHANNEL_TRADE_BL_FLT_NUM = 65,
    OCPC_IDEA_MOVE_NUM = 66,
    OCPC_IDEA_LIMIT_FLT_NUM = 67,
    DISLIKE_USERID_FLT_NUM = 68,
    CONF_MINBID_FLT_NUM = 69,
    MINCPM_FLT_NUM = 70,
    EXPLORE_IDEA_MOVE_NUM = 71,
    EXPLOIT_IDEA_MOVE_NUM = 72,
    EXPLORE_IDEA_LIMIT_FLT_NUM = 73,
    EXPLOIT_IDEA_LIMIT_FLT_NUM = 74,
    TRADE2_DEDUP_NUM = 75,
    RICHQ_IDEAID_FLT_NUM = 76,
    RICHQ_TRADEID_FLT_NUM = 77,
    RICHQ_TITLE_FLT_NUM = 78,
    RICHQ_BRAND_FLT_NUM = 79,
    RICHQ_PICSIGN_FLT_NUM = 80,
    RICHQ_USERID_FLT_NUM = 81,
    RICHQ_SUBJECT_FLT_NUM = 82,
    VIDEO_MT_EXP_IDEA_FLT_NUM = 83,
    ADREST_VERSION_FLT_NUM = 84,
    OCPC_ANN_WHITE_LIST_DEL_NUM = 85,
    CHEAT_BL_FLT_NUM = 86,
    SRC_BID_TYPE_FLT_NUM = 87,
    CPM_ADV_VERSION_CONTROL_FLT_NUM = 88,
    OCPC_PLUS_RELEVANCE_DEL_NUM = 90,
    UBMQ_TRUNCATE_NUM = 95,
    ADVQ_THRD_FLT_NUM = 96,
    NEW_USER_ADD_FIL_NUM = 97,
    RIGQ_MINBID_FLT_NUM = 98,
    TRADE2_DATU_DEDUP_NUM = 100,
    XBOX_IDEA_FLT_NUM = 101,
    RIGQ_FLT_NUM = 102,
    RIGQ_CPM_FLT_NUM = 103,
    SUSPECT_PUNISH_FLT_NUM = 104,
    CORNERAD_FLT_NUM = 105,
    FEEDBES_OCPC_DL_FILTER = 106,
    CLOSEQ_FLT_NUM = 107,
    BS_ASQ_MOVE_NUM = 109,
    BS_ASQ_IDEA_LIMIT_FLT_NUM = 110,
    DISLIKE_CHOOSEN_TRADE2_FLT_NUM = 111,
    DISLIKE_BRAND_FLT_NUM = 112,
    MINING_TYPE_FLT_NUM = 113,
    OCPC_PLUS_UPIN_WINFO_FLT_NUM = 114,
    OCPC_PLUS_UPIN_USER_FLT_NUM = 115,
    OCPC_PLUS_UPIN_IDEA_FLT_NUM = 116,
    OCPC_PLUS_UPIN_PLAN_FLT_NUM = 117,
    PIC_TRANSFER_FLT_NUM = 118,
    IDEA_DEDUP_NUM = 119,
    MCID_DEDUP_NUM = 120,
    EPLAYQ_FLT_NUM = 121,
    EXPLORE_DETAIL_PAGE_MOVE_NUM = 122,
    EXPLORE_DETAIL_PAGE_IDEA_LIMIT_FLT_NUM = 123,
    XBOX_BRAND_FLT_NUM = 124,
    DISLIKE_HIGH_LEVEL_TRADE2_FLT_NUM = 125,
    INTENT_ROIQ_FLT_NUM = 126,
    AD_CPM_FLT_NUM = 127,
    OCPC_SEC_MINOBID_FLT_NUM = 128,
    PROGRAM_IDEA_FLT_NUM = 129,
    PROGRAM_IDEA_SET_FLT_NUM = 130,
    PROGRAM_IDEA_BIG_FLT_NUM = 131,
    PARA_RIGQ_FLT_NUM = 132,
    PARA_POS_FLT_NUM = 133,
    PARA_NID_FLT_NUM = 134,
    FINAL_MT_FIL_NUM = 135,
    ORD_ADV_PROGRAM_FLT_NUM = 136,
    GD_OCCUPY_FLT_NUM = 137, //新增GD挤占过滤类型,jianghaohao
    PROGRAM_IDEA_SRC_FLT_NUM = 139,
    PROG_ADV_IDEA_DEDUP_NUM = 140,
    CONTROL_CPA_FILTER = 141,
    PROGRAM_SELECT_IMAGE_FAIL_FLT_NUM = 142,
    NEXT_REQ_MT_FILTER = 143,//阅后推下次 PV 的mt过滤
    TIEBA_TITLE_WHITELIST_FLT_NUM = 144,
    FINAL_MT_BWL_FLT_NUM = 145,     //兜底样式黑白名单过滤
    FINAL_MT_JSON_FLT_NUM = 146,    //兜底样式json校验过滤
    REFRESH_STATE_COUNT_BLK_FLT_NUM = 147, //在某些刷新方式与刷次下对固定类型的广告过滤
    IDEA_SRCID_FLT_NUM = 148, //ideaid维度src_id过滤
    GAME_MID_PAGE_CHARGE_FLT_NUM = 149,
    FEED_ASYNC_FLT_NUM = 150,
    OPEN_FLAG_NO_DEGRADE_FLT_NUM = 151,
    OCPC_PRESELECT_TRUNCATE_NUM = 152,
    TRADE2_BLOCK_FLT_NUM = 154, 
    BUDGET_SUSPEND_FLT_NUM = 155,
    UNIT_RIOQ_FLT_NUM = 156, //unit级别roiq过滤，作用于兴趣，意图，智能定向，通投，人群等触发分支
    UNIT_CTRQ_FLT_NUM = 157, //unit级别ctrq过滤，作用于兴趣，意图，智能定向, 通投，人群等触发分支
    BES_QUALITY_LEVEL_CHARGE_FLT_NUM = 158, 
    BES_MT_TRANS_FLT_NUM = 159,//bes图片转置过滤不能转的三图
    OVER_CHARGE_FLT_NUM = 160,
    CHAPTER_CPM_FLT_NUM = 161, //小说单章价格过滤
    TRUE_ADV_REAMIN_NUM = 162, //最正确的最终返回值
    PROGRAM_ADV_COPY_NUM = 163, //程序化创意插入原始广告队列的数量
    CVR_FLT_NUM = 164,
    DEVICE_FLT_NUM = 165,
    PROGRAM_IDEA_FLT1_NUM = 166, //深copy广告数量大于限制
    PROGRAM_IDEA_FLT2_NUM = 167, //ee失败然后随机选择物料失败
    PROGRAM_IDEA_FLT3_NUM = 168, //直接走随机失败
    PROGRAM_IDEA_FLT4_NUM = 169, //普通程序化截断
    PROGRAM_IDEA_FLT5_NUM = 170, //前src_id不在程序化创意白名单
    VIDEO_QUALITY_SCORE_FIT_NUM = 171, //视频质量分
    DEEPRIOQ_FLT_NUM = 172, //深度转化率过滤
    AD_BRAND_VIDEO_TITLE_MISMATCH_FLT_NUM = 173,
    VIDEOMT_POSTER_EXT_FLT_NUM = 174, //竖版视频缺少横图过滤
    BUDGET_PACING_FLT_NUM = 175, //预算pacing
    PRECONVQ_THRD_FLT_NUM = 176,
    IQIYI_DEEPLINK_FLT_NUM = 177,
    NOVEL_COMB_FLT_NUM = 178, //小说插屏组合样式?滤的广告
    LAST_CLK_TITLE_MT_FLT_NUM = 179, // last clk news title flter by mt
    LAST_CLK_TITLE_TRADE1_FLT_NUM = 180, // last clk news title filter by trade1
    LAST_CLK_TITLE_SIM_THRE_FLT_NUM = 181, // last clk news title filter by threshold
    LAST_CLK_TITLE_NOT_EXIST_FLT_NUM = 182,
    LOWEST_LAYER_FLT_NUM = 183, //价格标签最低层过滤
    MT_DEDUP_FLT_NUM = 186, // 物料去重过滤
    MT_CPM_THRD_FLT_NUM = 188, //分样式cpm过滤
    LK_NOT_TITLE_VEC_DEFAULT_TRADE1_FLT_NUM = 189,
    LK_NOT_TITLE_VEC_TRADE1_FLT_NUM = 190,
    DISLIKEQ_THRD_FLT_NUM = 191,
    FEED_ASYNC_USER_CATEGORY_EMPTY_FLT_NUM = 192,
    FEED_ASYNC_USER_CATEGORY_NOT_IN_FLT_NUM = 193,
    BES_RTA_TAG_FLT = 194,
    STYLE_PLUGIN_EXCEPT_FLT_NUM = 195,
    PIC_BIG_TRANSFER_SMALL_FLT_NUM = 196, //大图转小图黑名单过滤
    PROG_VERTI_VIDEO_FRAME_REPLACE_FAIL_NUM = 197, //程序化竖版视频请求横版封面失败兜底过滤广告数
    TRUNCATE_BEFORE_DEDUP = 198, // dedup去重前截断
    TRUNCATE_BEFORE_UBMQ = 199, // ubmq排序前截断
    ENTITY_DEDUP_FLT_NUM = 200, //pv内实体去重
    VERTIC_VIDEO_POSTER_VERTIC_TO_SQUARE_FLT_NUM = 201,
    NL_REMAIN_NUM = 202,
    COLD_BOOT_AD_FLT_NUM = 203, //
    NEW_ADV_ESHOW_FLT_NUM = 204, //新广告eshow过滤
    DISLIKE_CLK_COUNT_FLT_NUM = 205, // 根据dislike次数来对广告进行过滤
    K12_WHITELIST_FIL_NUM = 206, // k12白名单过滤
    PERSONALIZED_CTR_FLT_NUM = 207, //个性化点击门槛过滤
    PROGRAM_LIGHT_FRAMEWORK_EMPTY_FLT_NUM = 208,//程序化创意轻量级框架 组合为空过滤
    PROGRAM_LIGHT_FRAMEWORK_SEEK_DICT_FLT_NUM = 209,//程序化创意轻量级框架 查词典失败
    PROGRAM_FREQ_FLT_NUM = 211, //程序化被频控过滤
    PROGRAM_MT_FLT_NUM = 212, //程序化被样式过滤
    PROGRAM_COMB_EMPTY_FLT_NUM = 213, //程序化组合为空被过滤
    REFRESH_TRADE2_CONTROL_FLT_NUM = 214,
    TRUNCATE_BY_BSQ_FLT_NUM = 215, // proxy和rta广告整体pk后 被过滤数
    REFRESH_CONTROL_ADV_FLT_NUM = 216,
    ENTITY_DEDUP_NUM = 217,
    VIDEO_SIGN_DEDUP_NUM = 218,
    CSID_DEDUP_NUM = 219,
    IDEA_CPM_DECAY_SWAP_NUM = 220,
    CUID_RANK_IDEA_CONTROL_FLT_NUM = 221,
    AUTHOR_AD_INTEGRATE_FILTER_NUM = 222,
    MUTII_ADV_DISPLAY_WINDOW_TRUNCATE_NUM = 223, 
    DISLIKE_CLK_COUNT_PROB_FLT_NUM = 224,
    USER_DISLIKE_TRADE1_PROB_FLT_NUM = 225,
    K12FLQ_THRD_FLT_NUM = 226,
    QUERY_SIM_NOT_SIM_FLT_NUM = 227,
    FEED_GR_USER_TYPE_FIL_NUM = 228,
    VIDEO_QUALITY_SCORE_NEW_FIT_NUM = 229,
    TOPVIEW_TRADE_FLT_NUM = 230,
    FEEDROIQ_CREDIT_FLT_NUM = 231,
    // 以下是pa内部逻辑的过滤原因
    PA_UNKNOWN_FLT_NUM = 232,
    PA_RENDER_IMAGE_FAILED_FLT_NUM = 233,
    PA_RENDER_IDEA_FAILED_FLT_NUM = 234,
    PA_RENDER_FAILED_FLT_NUM = 235,
    PA_FIELD_CHECK_FAILED_FLT_NUM = 236,
    PA_PRODUCT_MATERIAL_FAILED_FLT_NUM = 237,
    PA_BS_BAD_MT_CONTENT_FLT_NUM = 238,
    PA_HUITU_VIDEO_NOT_AVAIL_FLT_NUM = 239,
    PA_IMAGE_DUPLICATE_FLT_NUM = 240,
    PA_IMAGE_TOO_FEW_IMAGE_FLT_NUM = 241,
    PA_IMAGE_EMPTY_URL_FLT_NUM = 242,
    PA_IMAGE_DHASH_DEDUP_FLT_NUM = 243,
    PA_RENDER_VIDEO_DURATION_FLT_NUM = 244,
    PA_RENDER_VV2H_FAILED_FLT_NUM = 245,
    PA_TITLE_MATCH_BLACKWORDS_FLT_NUM = 246,
    TOPVIEW_ADV_FLT_NUM = 247,
    TRANSTYPE_CONTROL_FLT_NUM = 248,
    USER_ACTIVITY_EPLAYQ_FLT_NUM = 249,
    USER_ACTIVITY_VIDEO_QUALITY_SCORE_FLT_NUM = 250,
    USER_ACTIVITY_CPM_FLT_NUM = 251,
    PA_ADREST_FAILED_FLT_NUM = 253, 
    TOPVIEW_CPM_FLT_NUM = 254, // topview cpm过滤
    SIMNS_PROG_UNIT_FLT_NUM = 255, // 近线程序化单元截断
    SLIDEQ_FLT_NUM = 256, // slideq 阈值过滤
    LIVEROOM_FLT_NUM = 257, // 直播间过滤
    USER_RIOQ_FLT_NUM = 258, //user level roiq_thr
    LIVEROOM_FREQ_FLT_NUM = 259, // 直播间频控
    BES_FEEDDNNBESQ_REQUEST_STATUS_FLT_NUM = 260,
    ASSISTQ_FLT_NUM = 261, //助攻Q过滤
    FINAL_REFRESH_STATE_COUNT_BLK_FLT_NUM = 262, //post style process 在某些刷新方式与刷次下对固定类型的广告过滤
    PA_ADREST_VV2H_FLT_NUM = 263, //商品广告竖版横投过滤
    OPENSCREEN_MT_TRANS_FLT_NUM = 264,//过滤开屏不能转的图片和视频广告
    BES_APP_TU_FLT_NUM = 265, 
    TOPVIEW_VIDEO_H2V_FLT_NUM = 266,//Topview过滤不能转的横版视频
    APK_NAME_DEDUP_FLT_NUM = 267,// oppo apk_name in pv dedup
    MIN_SPLAYQ_FLT_NUM = 268, // min_splayq 阈值过滤
    BES_APPSID_TRANSTYPE_FLT_NUM = 269, // bes app_sid对广告的trans_type过滤
    VC_UPIN_USER_DEDUP_FLT_NUM = 270, // 垂类UV频控过滤
    LIVEROOM_DEDUP_FLT_NUM = 271, // 1个pv只允许1个直播广告
    PRODUCT_ROI_FLT_NUM = 273, //商品ROI过滤
    INVALID_LIVE_ADS_IN_VIDEO_FLOW = 274, //直播广告在719、669流量若缺少必须字段无法转置，提前删除
    BES_TU_MININGTOU_PROTECT_FLT_NUM = 275, // 特定tu打压优选暗投预算,保护单选预算
    CROWD_PACKAGE_PARALLEL_FLT_NUM = 276, // 人群包分流器,对指定的实验人群放行或过滤
    INHERITANCE_DEDUP_NUM = 277, // 一键继承中，父子广告替换时去重的广告数量。
    BES_REMAINQ_FLT_NUM = 278, // bes remain_deeproiq filter
    BES_ZERODEEPQ_FLT_NUM = 279, // bes filter deepq zero
    ADID_TU_RIOQ_FLT_NUM = 280, // bes adid_tu_roiq filter
    MUL_ROIQ_FLT_NUM = 281, //  bes mul level roiq_thr filter
    ENCOURAGE_PICS_BLACKLIST_FIL_NUM = 282, // 激励图集，过滤不想将开屏物料做成激励图集的客户
    BES_CACHE_TU_CACHEQ_TRUNC_NUM = 284, // cache流量广告队列TOPN请求在线预估q,TOPN之后广告过滤
    DEVICEID_NULL_FLT_NUM = 285, // deviceid为空时的广告过滤
    PA_CMATCH_APPTU_CATEGORY_FLT_NUM = 286, // 分 cmatch同配appsid-tu-category匹配过滤
    BES_DOWNGRATE_FLT_NUM = 287, // bes过滤降级广告
    WECHAT_FLT_NUM = 289, // 微信小程序相关过滤
    USER_TAG_DEVICEID_BLACKLIST_FIL_NUM = 290, //网赚已安装人群过滤
    ACTIVE_BLACKLIST_FIL_NUM = 291, //已安装人群过滤(new)
    INVAILD_RTA_IDEA_BID_FIL_NUM = 292,
    IAA_SELF_FLT_NUM = 293, // iaa自身屏蔽
    DIRTY_DEVICE_FLT_NUM = 294, // 脏设备屏蔽
    REDIS_INSTALL_FIL_NUM = 295, // 已安装人群过滤(redis)
    ANTOU_ENTITY_FLT_NUM = 296, // 暗投主体屏蔽
    ANTOU_USERID_FLT_NUM = 297, // 暗投账户屏蔽
    ANTOU_FREQ_FLT_NUM = 298, // 暗投频控
    JINRONG_ADCPM_MIN_FLT_NUM = 299, // 金融报价截断
    ANTOU_MEDIA_ADV_FLT_NUM = 300, // 暗投媒体*客户屏蔽
    ENCOURAGE_PICS_VIDEO_LOW_CPM_FLT = 301, // video low cpm flt
    ENCOURAGE_PICS_LOW_CPM_FLT = 302, // pic low cpm flt
    FLOW_ADV_WHITELIST_FLT_NUM = 303, // 广告主白名单过滤
    USERID_SHOW_CONTROL_FLT_NUM = 304, // userid 曝光次数过滤
    USERID_MOBILE_BL_FLT_NUM = 305, //客户*机型过滤
    JIMUYU_URL_FIL_NUM = 306, //基木鱼落地页url空值过滤
    BES_CLICK_FREQ_FIL_NUM = 307, // 点击频控过滤，部分客户生效
    USER_CTRQ_FLT_NUM = 308, //user level ctrq_thr
    BES_ANTIQ_FLT_NUM = 309, // BES_ANTIQ_FLT_NUM high level filter
    BES_VVQ_FLT_NUM = 310, // BES_VVQ_FLT_NUM high level filter
    // 注意！！！新过滤类型还需在feedas_mri_trace.h下添加
    ADV_FILTER_COUNT, //在前面添加新过滤类型,本项顺延
};

enum feedproxy_adv_filter_type {
    PROXY_OCPC_ANN_WHITE_LIST_DEL_NUM = 0,
    PROXY_OCPC_PLUS_RELEVANCE_DEL_NUM = 1,
    PROXY_SHOW_WINFO_FLT_NUM = 2,
    PROXY_UPIN_WINFO_FLT_NUM = 3,
    PROXY_SHOW_USER_FLT_NUM = 4,
    PROXY_UPIN_USER_FLT_NUM = 5,
    PROXY_SHOW_IDEA_FLT_NUM = 6,
    PROXY_UPIN_IDEA_FLT_NUM = 7,
    PROXY_UPIN_PLAN_FLT_NUM = 8,
    PROXY_SHOW_FDMC_FLT_NUM = 9,
    PROXY_UPIN_FDMCID_FLT_NUM = 10,
    PROXY_UPIN_TITLE_FLT_NUM = 11,
    PROXY_UPIN_SUBJECT_FLT_NUM = 12,
    PROXY_UPIN_BRAND_FLT_NUM = 13,
    PROXY_SHOW_TRADE2_FLT_NUM = 14,
    PROXY_UPIN_TRADE2_FLT_NUM = 15,
    PROXY_UPIN_MT_FLT_NUM = 16,
    PROXY_MATCHTYPE_SAME_USER_IDEA_LIMIT_FLT_NUM = 17,
    PROXY_TOTAL_SAME_USER_IDEA_LIMIT_FLT_NUM = 18,
    PROXY_OCPC_IDEA_MOVE_NUM = 19,
    PROXY_OCPC_IDEA_LIMIT_FLT_NUM = 20,
    PROXY_EXPLORE_IDEA_MOVE_NUM = 21,
    PROXY_EXPLOIT_IDEA_MOVE_NUM = 22,
    PROXY_EXPLORE_IDEA_LIMIT_FLT_NUM = 23,
    PROXY_EXPLOIT_IDEA_LIMIT_FLT_NUM = 24,
    PROXY_MATCHTYPE_IDEA_LIMIT_FLT_NUM = 25,
    PROXY_DISLIKE_USERID_FLT_NUM = 26,
    PROXY_DISLIKE_TRADE2_FLT_NUM = 27,
    PROXY_DISLIKE_FLT_NUM = 28,
    PROXY_XBOX_IDEA_FLT_NUM = 29,
    PROXY_INSTALLED_APP_FLT_NUM = 30,
    PROXY_PROCESS_MT_3_TO_1_FLT_NUM = 31,
    PROXY_ADVQ_THRD_FLT_NUM = 32,
    PROXY_RICHQ_IDEAID_FLT_NUM = 33,
    PROXY_RICHQ_TITLE_FLT_NUM = 34,
    PROXY_RICHQ_TRADEID_FLT_NUM = 35,
    PROXY_RICHQ_BRAND_FLT_NUM = 36,
    PROXY_RICHQ_PICSIGN_FLT_NUM = 37,
    PROXY_RICHQ_USERID_FLT_NUM = 38,
    PROXY_RICHQ_SUBJECT_FLT_NUM = 39,
    PROXY_RICHQ_FLT_NUM = 40,
    PROXY_BS_TRUNCATE_NUM = 41,
    PROXY_TOTAL_IDEA_LIMIT_FLT_NUM = 42,
    PROXY_ADV_REAMIN_NUM = 43,
    PROXY_ORI_NUM = 44,

    PROXY_ADV_FILTER_COUNT, //在前面添加新过滤类型,本项顺延
    
};

enum cache_priority{
    FIRST_PRIORITY = 1,
    SECOND_PRIORITY = 2,   
    THIRD_PRIORITY = 3,  
    BES_CACHE_PRIORITY = 4,  
};

enum {
    PROXY_USE_CACHE = 1, //暂时不支持跳过proxy cache，可扩展
    RTA_USE_CACHE = 2,
};

enum {
    CACHE_PRODUCT_BES_OR_FEED = 0,
    CACHE_PRODUCT_PA = 1,
    CACHE_PRODUCT_PA_COMMON = 2,
    CACHE_PRODUCT_COUNT = 3,
};

enum {
    FIRST_CACHE_TYPE = 1,
    BES_CACHE_TYPE = 2,
    BES_HIGH_QUALITY = 3,
    EMPTY_CACHE_TYPE = 4, // 只做统计用
};

enum bes_high_quality_advs_info_type{
    BHQ_TU_HIT = 0,
    BHQ_SHOW_NUM = 1,
    BHQ_ESHOW_NUM = 2,
    BHQ_SHOW_TIME_FILTER = 3,
    BHQ_ESHOW_TIME_FILTER = 4,
    BHQ_MATCH_TYPE_FILTER = 5,
    BHQ_PLANID_FILTER = 6,
    BHQ_DEDUP_FILTER = 7,
    BHQ_REQUEST_NUM = 8,
    BHQ_FEEDADPLUS_RESPONSE_NUM = 9,
    BHQ_FEEDAS_RESPONSE_NUM = 10,
    BHQ_INFO_NUM = 11,
};

enum poster_replace_type{
    VERTI_VIDEO_VERTI_TO_HORI = 0,
    VERTI_VIDEO_VERTIC_TO_SQUARE = 1,
    HORI_VIDEO_REPLACE_POSTER = 2,
    VERTI_VIDEO_VERTI_TO_HORI_AUTO = 3,
};

enum vertical_trans_mt_dict_version{
    VERTI_VIDEO_DICT_NEW = 1,
    VERTI_VIDEO_DICT_NEW_ADJUST_BUTTON_URL = 2,
};

enum vertical_trans_mt_dict_repeated_version{
    VERTI_VIDEO_DICT_NEW_REPEATED = 1,
    VERTI_VIDEO_DICT_NEW_ADJUST_BUTTON_URL_REPEATED = 2,
};

enum prog_poster_replace_type{
    VERTICAL_VIDEO_VERTICAL_TO_HORIZON = 1,
    VERTICAL_VIDEO_VERTICAL_TO_SQUARE = 2,
    VERTICAL_VIDEO_V2H_AUTO = 3,
};

enum search_query_type {
    SQ_EXACT = 1,
    SQ_WIDE = 2,
};

// 标识联盟保价类型: adx流量、小说分层、单底价保价流量、其他
enum bes_flow_mincpm_type {
    BES_FLOW_MINCPM_OTHER = 0,           // 其他，相当于没有底价
    BES_FLOW_MINCPM_ADX = 1,             // adx流量
    BES_FLOW_MINCPM_OFFLINE = 2,         // 单底价保价流量(检索词表赋值)
    BES_FLOW_MINCPM_LAYER = 3,           // 小说分层
    BES_FLOW_MINCPM_DICT = 4,            // 词表查询(price阶段查询)
    BES_FLOW_MINCPM_BIDDING = 5,         // bidding流量
};

// 联盟保价类型: adx流量、bidding流量、单底价保价流量、小说分层、其他
enum bes_flow_type_new {
    BES_DEFAULT_FLOW = 0,           // 其他，相当于没有底价
    BES_ADX_FLOW = 1,               // adx流量
    BES_BIDDING_FLOW = 2,           // bidding流量
    BES_PD_FLOW = 3,                // pd流量
    BES_BIDLAYER_FLOW = 4,          // 分层保价流量
};

enum search_time_type {
    SQ_EIGHT_HOUR   = 1,
    SQ_ONE_DAY      = 2,
    SQ_THREE_DAY    = 3,
    SQ_SEVEN_DAY    = 4,
    SQ_TWO_WEEK     = 5,
    SQ_THREE_WEEK   = 6,
    SQ_FOUR_WEEK    = 7,
};

enum bes_req_dump_as_stage {
    AS_ENTRY = 1,
    AS_INTENTSERVICE = 2,
    AS_PREDICTOR = 3,
    AS_PROXY = 4,
    AS_RTA_SERVER = 5,
};

enum bes_req_dump_id_type {
    DUMP_PASSPORT_ID = 1,
    DUMP_PASSPORT_ID_UMS = 2,
    DUMP_BAIDU_ID = 3,
    DUMP_DEVICE_ID = 4,
    DUMP_DEVICE_ID_MD5 = 5,
    DUMP_ANDROID_ID = 6,
    DUMP_ANDROID_ID_MD5 = 7,
    DUMP_IMEI = 8,
    DUMP_IMEI_MD5 = 9,
    DUMP_IDFA = 10,
    DUMP_IDFA_MD5 = 11,
    DUMP_CUID = 12,
    DUMP_ECRYPTED_CUID = 13,
    DUMP_MAC = 14,
    DUMP_OAID = 15,
    DUMP_OAID_MD5 = 16,
    DUMP_CAID = 17,
    DUMP_RAW_IMEI = 18,
    DUMP_RAW_IMEI_MD5 = 19,
    DUMP_RAW_IDFA = 20,
    DUMP_RAW_IDFA_MD5 = 21,
    DUMP_RAW_OAID = 22,
    DUMP_RAW_OAID_MD5 = 23,
};

enum RealtimeMtCompStrategy {
    EXIT_BASE = 0,
    EXIT_BY_DICT_MISS,
    EXIT_BY_EMPTY_RCL,
    EXIT_BY_TIME,
    EXIT_BY_SINGLE_SOURCE_INVALID,
    EXIT_BY_MULTI_SOURCE_INVALID,
    EXIT_BY_BID_INVALID,
    EXIT_BY_DAY_RATIO_BUK_INVALID,
    EXIT_BY_HOUR_RATIO_BUK_INVALID,
    EXIT_BY_WEIGHT_BUK_INVALID,

    SINGLE_SOURCE_BASE = 100,
    SINGLE_SOURCE_REMOTE_SLOW_THAN_LOCAL,
    SINGLE_SOURCE_REMOTE_DELAY,
    SINGLE_SOURCE_LOCAL_DELAY,
    SINGLE_SOURCE_DATE_DIFF,
    SINGLE_SOURCE_ERROR_RANK,
    SINGLE_SOURCE_FALLBACK_FROM_MULTI_SOURCE,

    MULTI_SOURCE_BASE = 200,
    MULTI_SOURCE_NORMAL,
};

enum MtCompIndex {
    MT_COMP_LOCAL, 
    MT_COMP_REMOTE, 
    MT_COMP_DELTA, 
    MT_COMP_INDEX_CNT
};

struct predictor_cache_info {
    bool is_hit_predictor_cache;
    bool update_predictor_cache_redis;
    redis::PredictorCacheRedisItem predictor_cache_redis_item;
    std::map<std::string, std::map<std::string, PCacheReadMap>> predictor_cache_read_map;
    std::map<std::string, std::map<std::string, PCacheWriteMap*> > predictor_cache_write_map;

    // store models in qdiff mode
    QDiffModeModelSet qdiff_mode_model_set;

    // record info to redis
    int predictor_cache_len;
    int predictor_cache_total_adv_num;

    predictor_cache_info() {
        predictor_cache_len = 0;
        predictor_cache_total_adv_num = 0;
        is_hit_predictor_cache = false;
        update_predictor_cache_redis = false;
    }
    void clear() {
        predictor_cache_len = 0;
        predictor_cache_total_adv_num = 0;
        is_hit_predictor_cache = false;
        update_predictor_cache_redis = false;
        PROTOBUF_CLEAR(redis::PredictorCacheRedisItem, predictor_cache_redis_item);
        predictor_cache_read_map.clear();
        predictor_cache_write_map.clear();
        qdiff_mode_model_set.clear();
    }
};

struct RealtimeMtCompMeta {
    uint32_t eshow;
    uint32_t click;
    uint32_t timestamp;
    uint32_t ctr_bias;
    float ctr;

    uint64_t bid;
    double avg_bid;

    void calc_ctr(float target_ctr) {
        if (eshow > 0 && click > 0 && target_ctr > 1e-6) {
            ctr = static_cast<float>(click) / eshow;
            if (ctr > 1000 * target_ctr) {
                // ctr 超过阈值，取阈值
                ctr_bias = 100000;
            } else {
                ctr_bias = ctr / target_ctr * 100;
            }
        }
    }

    void calc_bid() {
        if (eshow > 0) {
            avg_bid = static_cast<double>(bid) / eshow;
        }
    }
};

struct cache_q_info{
    uint32_t orig_ctrq;
    uint32_t orig_roiq;
    uint32_t deeproiq;
    uint32_t eplayq;
    uint32_t bs_roiq;
    uint32_t bs_cali_roiq;
    uint32_t bs_deeproiq;
    uint32_t besassistq;
    uint32_t besassistq_model_id;
    uint32_t remain_deeproiq;
    uint32_t ceplayq;
    uint32_t eplay_convq;
    uint32_t winq;
    uint32_t delay_deeproiq;
    uint32_t winq_param2;
    uint32_t remarketq;

    cache_q_info(){
        orig_ctrq = 0;
        orig_roiq = 0;
        deeproiq = 0;
        eplayq = 0;
        bs_roiq = 0;
        bs_cali_roiq = 0;
        bs_deeproiq = 0;
        besassistq = 0;
        besassistq_model_id = 0;
        remain_deeproiq = 0;
        ceplayq = 0;
        eplay_convq = 0;
        winq = 0;
        delay_deeproiq = 0;
        winq_param2 = 0;
        remarketq = 0;
    }
    cache_q_info(uint32_t orig_ctrq, uint32_t orig_roiq, uint32_t deeproiq = 0, uint32_t eplayq = 0, 
            uint32_t bs_roiq = 0, uint32_t bs_cali_roiq = 0, 
            uint32_t besassistq = 0, uint32_t besassistq_model_id = 0,
            uint32_t remain_deeproiq = 0,
            uint32_t ceplayq = 0, uint32_t eplay_convq = 0, uint32_t bs_deeproiq = 0, uint32_t winq = 0,
            uint32_t delay_deeproiq = 0, uint32_t winq_param2 = 0, uint32_t remarketq = 0 ) {
        this->orig_ctrq = orig_ctrq;
        this->orig_roiq = orig_roiq;
        this->deeproiq = deeproiq;
        this->eplayq = eplayq;
        this->bs_roiq = bs_roiq;
        this->bs_cali_roiq = bs_cali_roiq;
        this->bs_deeproiq = bs_deeproiq;
        this->besassistq = besassistq;
        this->besassistq_model_id = besassistq_model_id;
        this->remain_deeproiq = remain_deeproiq;
        this->ceplayq = ceplayq;
        this->eplay_convq = eplay_convq;
        this->winq = winq;
        this->delay_deeproiq = delay_deeproiq;
        this->winq_param2 = winq_param2;
        this->remarketq = remarketq;
    }
};
struct ls_cache_info{
    uint32_t cache_priority;
    uint32_t cache_type;
    uint32_t cache_product;  //积累本次pv, 会有cache功能的产品线 位存储
    std::string tu_group;
    std::string prefix;
    std::string bes_mapping_tu;
    bsl::string redis_key;
    bsl::string besctrq_cache_stat_key;
    baidu::rpc::Controller besctrq_cache_stat_controller; 
    baidu::rpc::RedisRequest besctrq_cache_stat_request;
    baidu::rpc::RedisResponse besctrq_cache_stat_response;
    bool besctrq_cache_stat_recv;
    bool besctrq_cache_stat_send;

    baidu::rpc::Controller realtime_query_controller; 
    baidu::rpc::RedisRequest realtime_query_request;
    baidu::rpc::RedisResponse realtime_query_response;
    bool realtime_query_stat_recv;
    bool realtime_query_stat_send;

    std::set<bsl::string> force_attribution_redis_keys;
    baidu::rpc::Controller force_attribution_redis_controller; 
    baidu::rpc::RedisRequest force_attribution_redis_request;
    baidu::rpc::RedisResponse force_attribution_redis_response;
    bool force_attribution_redis_send;
    bool force_attribution_redis_recv;
    std::string force_attribution_brand;
    std::set<std::string> force_attribution_brand_set;
    bsl::string force_attribution_value_string;

    std::vector<bsl::string> redis_keys;
    std::vector<std::pair<bsl::string, uint64_t>> tu_cpm_list;
    uint32_t ori_adv_num;
    uint32_t cache_count;
    uint32_t product_cache_count[CACHE_PRODUCT_COUNT];
    uint32_t write_redis_status;
    uint32_t cache_flag_write;
    uint32_t cache_flag_read;
    std::map<uint64_t, cache_q_info> cache_q_info_map;
    adv_list_t cache_adv_list;
    std::set<uint64_t> cpm_filter_idea_set;
    std::vector<HighQualityAdvItem> _advs_from_redis;
    std::vector<HighQualityAdvItem> _rta_advs_from_redis;
    ls_cache_info() : cache_adv_list("cache_adv_list") {
         
    }
    void clear(){
        cache_adv_list.clear();
        cache_q_info_map.clear();
        tu_group.clear();
        bes_mapping_tu.clear();
        redis_key.clear();
        besctrq_cache_stat_key.clear();
        besctrq_cache_stat_controller.Reset();
        //PROTOBUF_CLEAR(baidu::rpc::RedisRequest, besctrq_cache_stat_request);
        besctrq_cache_stat_request.Clear();
        PROTOBUF_CLEAR(baidu::rpc::RedisResponse, besctrq_cache_stat_response);
        besctrq_cache_stat_recv = false;
        besctrq_cache_stat_send = false;

        realtime_query_controller.Reset();
        realtime_query_request.Clear();
        PROTOBUF_CLEAR(baidu::rpc::RedisResponse, realtime_query_response);

        realtime_query_stat_recv = false;
        realtime_query_stat_send = false;

        force_attribution_redis_keys.clear();
        force_attribution_redis_controller.Reset(); 
        force_attribution_redis_request.Clear();
        PROTOBUF_CLEAR(baidu::rpc::RedisResponse, force_attribution_redis_response);
        force_attribution_redis_send = false;
        force_attribution_redis_recv = false;
        force_attribution_brand.clear();
        force_attribution_brand_set.clear();
        force_attribution_value_string.clear();
        
        prefix.clear();
        cache_type = 0;
        cache_product = 0;
        cache_priority = 0;
        cache_count = 0;
        cpm_filter_idea_set.clear();
        ori_adv_num = 0;
        write_redis_status = 0;
        cache_flag_write = 0;
        cache_flag_read = 0;
        _advs_from_redis.clear();
        _rta_advs_from_redis.clear();
        redis_keys.clear();
        tu_cpm_list.clear();
        for (int i = 0; i < CACHE_PRODUCT_COUNT; ++i) {
            product_cache_count[i] = 0;
        }
    }
};

struct ls_nl_cache_info{
    adv_list_t nl_cache_adv_list;
    ls_nl_cache_info() : nl_cache_adv_list("nl_cache_adv_list") {
         
    }
    void clear(){
        nl_cache_adv_list.clear();
    }
};

enum ocpc_customer_feedback_type {
    DEFAULT_TYPE_LOCAL_DICT = 0, //默认计算类型从本地词表获取反馈系数
    CUSTOMER_TWO_HOUR2 = 1, //特殊单元通过近两小时数据计算反馈系数
    CUSTOMER_CURRENT_DAY = 2, //ocpm_adv use current day as time window

    CUSTOMER_TYPE_NUM, //在前面添加新计算类型,本项顺延
};
enum ocpm_customer_feedback_thr_type {
    CONVERT_THR_TYPE = 0,
    ESHOW_THR_TYPE = 1,
    CLK_THR_TYPE = 2,
};
enum worddict_segmode_type {
    SEG_BASIC = 0,
    SEG_WPCOMP = 1,
};

// bes扶持目标(比如：cpm最大化)
enum BesSupportSortTarget {
    BesSupportCpmMax = 0,
    BesSupportCtrMax = 1,
    BesSupportRandom = 2,
};

struct interest_t {
    interest_t() {
        id = 0;
        weight = 0;
        source = 0;
    }   
    uint64_t id;
    uint32_t weight;
    uint32_t source;
    void print() {
        CDEBUG_LOG("interest id[%lu] weight[%d] source[%d]", id, weight, source);
    }
};

struct cibao_info_t {
    cibao_info_t ()
        : replace_words(""),
        type_id(0),
        source(0)
    { };

    std::string replace_words;
    uint32_t    type_id;
    uint32_t    source; // 1.词典默认值 2.词典替换值 3.代码默认值
};

struct video_entity_profile_t {
    std::string not_click_subject_seq_week;
    std::string click_subject_seq_week;
    std::string not_conv_subject_seq_week;
    std::string conv_subject_seq_week;
    std::string not_click_entity_seq_week;
    std::string click_entity_seq_week;
    std::string not_conv_entity_seq_week;
    std::string conv_entity_seq_week;
    std::string not_click_brand_seq_week;
    std::string click_brand_seq_week;
    std::string not_conv_brand_seq_week;
    std::string conv_brand_seq_week;

    video_entity_profile_t() {};

    void clear() {
        not_click_subject_seq_week.clear();
        click_subject_seq_week.clear();
        not_conv_subject_seq_week.clear();
        conv_subject_seq_week.clear();
        not_click_entity_seq_week.clear();
        click_entity_seq_week.clear();
        not_conv_entity_seq_week.clear();
        conv_entity_seq_week.clear();
        not_click_brand_seq_week.clear();
        click_brand_seq_week.clear();
        not_conv_brand_seq_week.clear();
        conv_brand_seq_week.clear();
    }
};
struct video_mmdict_profile_t {
    std::unordered_map<std::string, std::string> title_mmdict_cluster_map;
    std::unordered_map<std::string, std::string> title_mmdict_first_cluster_map;
    std::unordered_map<std::string, std::string> title_mmdict_second_cluster_map;
    std::unordered_map<std::string, std::string> title_mmdict_third_cluster_map;
    std::unordered_map<std::string, std::string> title_mmdict_fourth_cluster_map;
    std::unordered_map<std::string, std::string> url_mmdict_cluster_map;
    std::unordered_map<std::string, std::string> url_mmdict_first_cluster_map;
    std::unordered_map<std::string, std::string> url_mmdict_second_cluster_map;
    std::unordered_map<std::string, std::string> url_mmdict_third_cluster_map;
    std::unordered_map<std::string, std::string> url_mmdict_fourth_cluster_map;
    std::unordered_map<std::string, std::string> title_url_mmdict_cluster_map;

    std::string title_mmdict_cluster_session;
    std::string title_mmdict_first_cluster_session;
    std::string title_mmdict_second_cluster_session;
    std::string title_mmdict_third_cluster_session;
    std::string title_mmdict_fourth_cluster_session;
    std::string url_mmdict_cluster_session;
    std::string url_mmdict_first_cluster_session;
    std::string url_mmdict_second_cluster_session;
    std::string url_mmdict_third_cluster_session;
    std::string url_mmdict_fourth_cluster_session;
    std::string title_url_mmdict_cluster_session;
    std::string title_mmdict_cluster_profile;
    std::string url_mmdict_cluster_profile;

    video_mmdict_profile_t() {};

    void clear() {
        title_mmdict_cluster_map.clear();
        title_mmdict_first_cluster_map.clear();
        title_mmdict_second_cluster_map.clear();
        title_mmdict_third_cluster_map.clear();
        title_mmdict_fourth_cluster_map.clear();
        url_mmdict_cluster_map.clear();
        url_mmdict_first_cluster_map.clear();
        url_mmdict_second_cluster_map.clear();
        url_mmdict_third_cluster_map.clear();
        url_mmdict_fourth_cluster_map.clear();
        title_url_mmdict_cluster_map.clear();

        title_mmdict_cluster_session.clear();
        title_mmdict_first_cluster_session.clear();
        title_mmdict_second_cluster_session.clear();
        title_mmdict_third_cluster_session.clear();
        title_mmdict_fourth_cluster_session.clear();
        url_mmdict_cluster_session.clear();
        url_mmdict_first_cluster_session.clear();
        url_mmdict_second_cluster_session.clear();
        url_mmdict_third_cluster_session.clear();
        url_mmdict_fourth_cluster_session.clear();
        title_url_mmdict_cluster_session.clear();
        title_mmdict_cluster_profile.clear();
        url_mmdict_cluster_profile.clear();
    }
};

class BesStaticParams {
public:
    uint32_t operator[](const std::string &key) const {
        auto it = _static_params.find(key);
        if (it != _static_params.end()) {
            return it->second;
        } else {
            return 0;
        }
    }

    void clear() {
        _static_params.clear();
    }

    void init();

private:
    std::unordered_map<std::string, uint32_t> _static_params;
};

struct video_content_tag_profile_t {
    std::string clk_mmdict_subid_all;
    std::string clk_format;
    std::string clk_mmdict_rootid;
    std::string clk_brightness;
    std::string clk_content_type;
    std::string clk_marketing_cls;
    std::string clk_subtitle_position;
    std::string eplay_price_advantage;
    std::string eplay_format;
    std::string eplay_marketing_cls;

    video_content_tag_profile_t() {
        clear();
    };

    void clear() {
        clk_mmdict_subid_all.clear();
        clk_format.clear();
        clk_mmdict_rootid.clear();
        clk_brightness.clear();
        clk_content_type.clear();
        clk_marketing_cls.clear();
        clk_subtitle_position.clear();
        eplay_price_advantage.clear();
        eplay_format.clear();
        eplay_marketing_cls.clear();
    }
};

enum CPUTIME_MODULE_ID {
    BESAS = 0,
    BESPREDICTORSUM = 1,
    BESADV = 2,
    BESINDEX = 3,
    BESADPLUSINDEX = 4,
    TRADEINDEX = 5,
    BESINDEXPLUS = 6,
    TRADETURBO = 7,
};

struct besFullAssistq {
    bool valid;
    int32_t model_id;
    uint32_t qvalue;
    uint32_t assistq_type;

    besFullAssistq() {
        valid = false;
        model_id = -1;
        qvalue = 0;
        assistq_type = 0;
    }

    besFullAssistq(int32_t model_id) {
        valid = false;
        model_id = model_id;
        qvalue = 0;
        assistq_type = 0;
    }

    void clear() {
        valid = false;
        model_id = -1;
        qvalue = 0;
        assistq_type = 0;
    }
};

const int MODULE_MONITOR_NUM = 49;
const char MODULE_MONITOR_NAME[MODULE_MONITOR_NUM][NORMAL_BUFFER_LEN] = {
    "gxyfeedtbq", "feedtbqdnn", "feedhcq", "feedxq", "videofeedasq", "beseplay_convq",
    "besctrq", "feednsq_new", "feedbesq", "feedbeslq", "rewardvideoq","feedasq_ad_model", "feedqueryasq_ad_model","feedroiq_form", "feedroiq_activate", "feedroiq_general","feedcloseq", "feedwconvq", "feedstoreroiq", "feedbesroiq","videoroiq", "videofeedasq_feedeplayq", "only_videofeedasq", "only_smallvideoasq", "preconvq","feedbesroihq", "feedbesroihq_remianq", "feedroiq_dnn_ecommerce", "feedroiq_dnn_paytype","bes_deeproiq_besdeeproiq", "feeddislikeasnnq", "feed_e2eq_new","unified_feedroiq_livevideo_new", "unified_feedroiq_form","feedpayq", "bes_assistq", "besassistq", "unified_feedroiq_credit_new","bes_paydeeproiq","feedassistq", "feedbesroihq_coldboost", "ltvq", "rewardvideoroiq","rewardvideocvrq","bes_rawdeeproiq_besdeeproiq","ltvq_multi_class","eshow_convq","unified_feedroiq_turnup","bes_remaindeeproiq_besdeeproiq"};


class ThreadData;

class SonarManager;

class QueryEnv {
public:
    QueryEnv() :
        _sid(0),
        _td_ptr(nullptr),
        _region(NULL),
        _yacl_context(NULL),
        _g_query_context_manager(NULL),
        _thread_init_succ(false),
        _zcopy_region(NULL),
        _xbox_query_context(NULL),
        _task_region(NULL) {}

    static void reset();

    void construct();

    void fork(const QueryEnv& env, xbox::QueryContext* xbox_query_context, im::fugue::memory::Region* task_region);

    void init(const char* sid, ThreadData* td_ptr,
            im::remix::QueryContext* q_ctx);

//private:
    const char* _sid;
    ThreadData* _td_ptr;
    bool _thread_init_succ;
    im::fugue::memory::Region* _region;
    yacl::YaclContext* _yacl_context;
    im::mri::QueryContextManager* _g_query_context_manager;
    im::zcopy::MemoryRegionAdapter<im::GlobalMempool>* _zcopy_region;
    xbox::QueryContext *_xbox_query_context;
    im::fugue::memory::Region *_task_region;
};

const char  UNIFIED_PREDICT_PHASE[] = "unified_predict_phase";
const char  USER_EMBEDDING_PHASE[] = "user_embedding_phase";
const char  USQ_PHASE[] = "usq_phase";
const char  LABELMODEL_PHASE[] = "labelmodel_phase";

void push_string(im::fugue::lockfree::PushOnlyStack<StringWithNext>* push_only_str,
        char* content_str);
/* Feedas的thread数据结构
 * 绑定在DataManagerModule的query_context里
 */
class ThreadData {

// 公共函数声明区域
//  =======================================
public:
    int initialize();
    int finalize();
    int clear();
    const feeduserq_if::FeedUserqRes& get_feeduserq_res() {
        return _feeduserq_res;
    }
    const feeduserq_if::FeedUserqRes& get_feedannq_res() {
        return feedannq_res;
    }

    const feeduserq_if::FeedUserqRes& get_ctcvruserq_res() {
        return _ctcvruserq_res;
    }

    const feeduserq_if::FeedUserqRes& get_dislikeuserq_res() {
        return _dislikeuserq_res;
    }

    const feed::predictor::api::ResQuality& get_infor_titleq_res() {
        return _infortitleq_res;
    }

    const feeduserq_if::FeedUserqRes& get_roiuserq_res() {
        return _roiuserq_res;
    }
    const feeduserq_if::FeedUserqRes& get_feedrichq_rl_res() {
        return _feedrichq_rl_res;
    }

    const feeduserq_if::FeedUserqRes& get_deepcfq_res() {
        return deepcfq_res;
    }

    const feeduserq_if::FeedUserqRes& get_videoannq_res() {
        return _videoannq_res;
    }
    
    const feeduserq_if::FeedUserqRes& get_videofeedannq_res() {
        return _videofeedannq_res;
    }

    const feeduserq_if::FeedUserqRes& get_novelannq_res() {
        return _novelannq_res;
    }

    const feeduserq_if::FeedUserqRes& get_besannq_res() {
        return _besannq_res;
    }

    const feeduserq_if::FeedUserqRes& get_besscvrannq_res() {
        return _besscvrannq_res;
    }

    const feeduserq_if::FeedUserqRes& get_besctcvruserq_res() {
        return _besctcvruserq_res;
    }

    const feed::predictor::api::ResQuality& get_dssm_query_res() {
        return _dssm_query_res;
    }

    const std::vector<feeduserq_if::FeedUserqRes>& get_user_related_adv_res_list() {
        return _user_related_adv_res_list;
    }

    StringPool* safe_stringpool() {
        return _safe_stringpool;
    }

    int data_prepare_stra_sf_init();
    
    int besas_main_sf_init();

// 全局使用的数据成员声明区域
// module单独使用的请添加到各自的cpp中
// =========================================
public:
    mutable mesh_ecom::VersionedFlowHeader versioned_flow_header;
    bool enable_flow_header {false};
    //td中用且仅用于初始化各个数据成员的mempool
    //其余module中处理过程中请使用q_context->get_mem_pool()
    im::remix::RemixComMempool* mempool;
    StringPool stringpool;
    StringPool* _safe_stringpool;
    PredictorGst* strategy_predictor;
    PredictorGst* userq_predictor;
    PredictorGst* usq_predictor;
    PredictorGst* labelmodel_predictor;
    char predictor_buffer[MAX_PREDICTOR_BUFFER_LEN];

    baidu::feedas::SimulationPblog* simulation_pblog;
    baidu::feedasfunnel::FeedasFunnelInfo* feedas_funnel_info;
    baidu::feedas::bes_req_dump_pblog::BesReqDump* bes_req_dump;
     // sonar adv filter
    sonar::interface::SonarFilterInfo* sonar_filter_info;
    pa::dsp::interface::AdFilter* ad_filter;
    // 鹰眼线程级对象, 会存放PV级别的采集数据
    //mri_qcm在调用end()时会进行clear，要保证start-end正常调用,不用在这里clear
    im::mri::QueryContextManager mri_qcm;

    baidu::feedas::bes_near_line_pblog::BesNearLinePblog* bes_near_line_pblog;
    baidu::feedas::bes_near_line_pblog::BesNearLinePblog* as_sort_advlist_pblog;

    //auto diagnose log
    baidu::feedas::auto_diagnose_log::AutoDiagnosePblog* auto_diagnose_pblog;

    //广告结构体的池
    AdvDataPool adv_pool;
    //原始广告队列
    adv_list_t original_advlist;
    //原始GD广告队列
    adv_list_t original_gd_advlist;

    std::map<uint32_t, vector<advt_data_t*>> modelid2advlist;
    std::map<std::string, vector<advt_data_t*>> modelid_subkey2advlist;
    
    //new_adv_list
    adv_list_t boost_adv_list;
   
    //clustered new  adv 
    std::map<std::string, vector<advt_data_t*>> subject_boost_advlist;

    //高优广告队列
    adv_list_t reserved_advlist;

    //merged广告队列
    adv_list_t merged_advlist;

    //lbs分支第一序列
    adv_list_t lbs_gaoyou_advlist;
    adv_list_t before_lbs_advlist;
    adv_list_t after_lbs_advlist;
    ls_cache_info _ls_cache_info;
    adv_list_t simulation_advlist;
    adv_list_t bid_advlist;
    adv_list_t multi_simulation_advlist;
    ls_nl_cache_info _ls_nl_cache_info;

    //auto_diagnose_log
    adv_list_t auto_diagnose_advlist;

    //only cache primary src_id advlist
    uint32_t have_cache_boost_adv_list;
   
    //record primary src_id
    int cached_src_id;
    
    //for replace old adv log
    uint32_t as_entry_have_boost_adv_subject_num;
    uint32_t as_end_have_boost_adv_subject_num;
    uint32_t final_replace_old_num;
    uint32_t boost_adv_num;

    //position bias
    adv_list_t ctr_revise_advlist;

    //ocpc广告队列
    adv_list_t ocpc_advlist;
    
    //explore广告队列
    adv_list_t explore_advlist;
    //exploit广告队列 
    adv_list_t exploit_advlist;
    
    //bs_asq广告队列
    adv_list_t bs_asq_advlist;

    //explore_detail_page广告队列
    adv_list_t explore_detail_page_advlist;

    // multiproduct strategy
    static const uint32_t MAX_ADVLIST_NUM = 16;

    std::set<uint64_t> _trueview_exposure_time_set;

    //分数据源广告队列
    adv_list_t* src_priority_advlist[MAX_ADVLIST_NUM];
    std::vector<int> src_id_priority;
    // 普通创意深拷贝广告队列
    adv_list_t ord_adv_copy_advlist;
    //分数据源截断广告队列
    adv_list_t src_show_advlist;
    //分数据源展现的广告ideaid集合
    std::set<uint64_t> src_show_adv_set;
    //视频广告样式id集合
    std::set<int> video_mt_id_set;
    //程序化创意深拷贝的广告队列
    adv_list_t program_copy_advlist;

    //ubmq重排序使用的广告队列
    adv_list_t* ubmq_revise_advlist;
    
    std::map<uint64_t, uint32_t> entity_sign_eshow_times;

    //指定观星使用的广告队列
    adv_list_t* predictor_advlist;
    //todo:usq迁移至gst_predictor后predictor_advlist删除
    std::map<std::string, adv_list_t*> predictor_advlists;
    //cache场景下不走cache的广告队列
    adv_list_t skip_cache_advlist;
    
    //橱窗流量截断后广告队列，最大cpm广告的图片尺寸
    uint32_t window_max_cpm_height[MAX_SRC_NUM];
    uint32_t window_max_cpm_width[MAX_SRC_NUM];
    //存储要转置的idea和xbox返回的url
    bsl::hashmap<uint64_t, std::string> ideaid_image_url;
    bsl::hashmap<uint64_t, uint32_t> ideaid_image_mt;

    // dna idea-show-cpm-decay-revise
    adv_list_t dedup_delete_record_advlist;
    uint32_t is_next_pv_cpm_revise;

    /* start -- 闪投广告特有字段 */

    // This array only records filtered PA ads
    uint32_t pa_adv_filter_record[ADV_FILTER_COUNT];
    // cmatch是否支持商品广告竖版横投场景
    bool is_cmatch_enable_pa_prod_vv2h;

    /* end -- 闪投广告特有字段 */

    bool has_add_nar_feature_info;
    const static size_t MAX_PA_ADV_PER_REQUEST = 1024;

    uint32_t newstyle_mt_adv_degrade_by_position_new_length_notice;
    
    uint32_t authentic_adv_filter_monitor[BS_ADV_COUNT][ADV_FILTER_COUNT];
    uint32_t unauthentic_adv_filter_monitor[BS_ADV_COUNT][ADV_FILTER_COUNT];
    uint32_t ocpc_adv_filter_monitor[BS_ADV_COUNT][ADV_FILTER_COUNT];
    uint32_t adv_filter_monitor[BS_ADV_COUNT][ADV_FILTER_COUNT];
    uint32_t all_adv_filter_monitor[ADV_FILTER_COUNT];
    std::vector<std::map<uint32_t, uint32_t> > feed_filter_info_vector;//vector的大小是ADV_FILTER_COUNT,每个元素是个map,map里key是match_type,v是数量
    std::vector<std::map<uint32_t, uint32_t> > pa_filter_info_vector;//vector的大小是ADV_FILTER_COUNT,每个元素是个map,map里key是match_type,v是数量
    uint32_t gd_filter_info[ADV_FILTER_COUNT];//gd广告的过滤信息。第i个元素表示被第i个原因过滤的广告数量
    std::vector<std::vector<std::map<uint32_t, uint32_t> > > src_feed_filter_info_vector;//外层vector是分src，内层vector的大小是ADV_FILTER_COUNT,每个元素是个map,map里key是match_type,v是数量
    std::vector<std::vector<std::map<uint32_t, uint32_t> > > src_pa_filter_info_vector;//外层vector是分src，内层vector的大小是ADV_FILTER_COUNT,每个元素是个map,map里key是match_type,v是数量
    std::vector<std::vector<std::map<uint32_t, std::vector<uint32_t> > > > src_feed_filter_bidtype_info_vector; // srcid + filter + map(match_type + bid_type)
    std::vector<std::vector<std::map<uint32_t, std::vector<uint32_t> > > > src_pa_filter_bidtype_info_vector; // srcid + filter + map(match_type + bid_type)
    std::vector<std::vector<std::map<uint32_t, std::vector<uint32_t> > > > src_store_filter_bidtype_info_vector; // srcid + filter + map(match_type + bid_type)
    std::vector<std::vector<std::map<uint32_t, std::vector<uint32_t> > > > src_onlinestore_filter_bidtype_info_vector; // srcid + filter + map(match_type + bid_type)
    std::vector<std::vector<uint32_t> >  ecom_adv_filter_monitor;  //外层vector区分下单和支付，内层vector的大小是ADV_FILTER_COUNT，vector存的v是数量
    std::vector<std::vector<uint32_t> > src_gd_filter_info;//分src的gd广告的过滤信息。外层vector是分src，内层第i个元素表示被第i个原因过滤的广告数量
    std::map<std::string, std::vector<uint32_t> > q_value_monitor;
    std::vector<std::map<std::string, std::vector<uint32_t> > > ecom_q_value_monitor; // 外层vector区分下单和支付，内层map，key为q名，value的vector记录q的请求广告数和返回的每个q值
    std::map<std::string, std::vector<std::vector<uint32_t> > > q_value_bidtype_monitor; //value中第一层vec表示bid_type，第二层为相应bid_type下的q_value
    tbb::concurrent_map<std::string, std::vector<float> > general_value_monitor;
    tbb::concurrent_map<std::string, std::string> general_value_monitor_name_map;//漏斗平台通用值监控，二级标题到一级标题的映射
    std::map<std::string, int> smallapp_judge_status_map;//key是appkey，value是judge结果
    std::map<uint32_t, std::pair<uint32_t, float>> antiservice_uid_qval;
    bool is_early_trans_miniprogram_format;
    uint32_t ori_adv_list_size;//原始广告队列长度
    std::vector<uint32_t> ori_adv_list_bidtype_size; // bid_type维度广告队列长度
    uint32_t gid_finish;//gid策略阶段结束
    uint32_t adv_monitor[MAX_ADV_MONITOR_NUM][ADV_MONITOR_COUNT];
    uint32_t ocpc_adv_remain_statistics[ADV_FLT_REMAIN_REASON_CNT][ADV_FLT_REMAIN_TYPE_CNT];
    bool enable_asn_expand[ADV_FILTER_COUNT];
    // relq query nums statistics
    uint32_t key_list_size;
    uint32_t ann_search_query_size;
    uint32_t valid_emb_num;
    const SrcInfoDesc* src_info;
    // refresh trade control
    std::map<uint32_t, uint32_t> refresh_trade2_not_clk_map;
    std::map<uint32_t, uint32_t> refresh_trade2_clk_map;

    //传给proxy的一些list的size
    uint32_t ori_interest_num;
    uint32_t ori_querys_size;
    uint32_t ori_titles_size;
    uint32_t ad_titles_size;
    uint32_t news_titles_size;
    uint32_t use_user_locations;
    uint32_t use_article_category_id;
    uint32_t feeduserq_size;
    uint32_t feedannq_res_size;
    uint32_t ctcvruserq_res_size;
    uint32_t roiuserq_res_size;
    uint32_t dislikeuserq_res_size;
    uint32_t has_media_info;
    uint32_t attention_info_size;
    uint32_t app_infos_size;
    uint32_t dssm_query_res_size;
    
    uint32_t upin_random_time_range;
    uint32_t showninfo_random_time_range;
    double next_pv_prob;
    uint32_t refresh_cpm_fix_adv_num;
    uint32_t refresh_cpm_fix_neg_adv_num;
    
    //cache 写准入标记
    uint32_t cache_write_flag;
    //展现广告队列,所有策略作用完成后将被展现的广告，已排序
    adv_list_t show_advlist;
    //所有src的展现结果，将被打包到asp-res-t去
    src_res_t src_adv_res;

    //上游asp请求的idl
    feedas_feed::asp_req_t* asp_req_idl;
    //返回给asp的结果
    feedas_feed::asp_res_t* asp_res_idl;
    // 分层实验路径信息
    control_header::lvlexp_t* lvlexp_info;
    // 全流量分层实验参数信息
    control_header::ovlexp_t* ovlexp_info;
    char ovlexp_id_list[FEEDAS_LINE_SIZE];
    // 来自asp的信息请放置到aspreq_data_t中，请勿直接放置于TD;
    aspreq_data_t  aspreq_data;
    // 来自cs
    char syn_buff[FEED_MAX_QUERY_LEN];
    // adv count returned by pamixer
    size_t pamixer_res_adv_num;
    // 来自bs的广告条数
    size_t bs_res_adv_num;
    //来自bs的程序化创意条数
    size_t bs_res_prog_adv_num;
    //程序化创意可以去请求mtq的quota
    size_t prog_adv_req_mtq_quota;
    //程序化创意 
    uint32_t remove_xbox_and_ee;
    //程序化创意探索quota
    uint32_t batch_explore_quota;
    // gd 返回的广告条数
    size_t gd_res_adv_num;
    //插入队列广告数量 
    uint32_t insert_adv_to_queue_quota;
    //go mtq thr t 
    float go_mtq_thr_t;
    //选择程序化创意一阶段概率最小值
    float select_fir_stage_prob_min;
    //选择程序化创意一阶段概率最大值
    float select_fir_stage_prob_max;
    //前卡返回的广告条数
    size_t qianka_res_adv_num;
    
    //可以转换为轮播样式的mt
    std::set<uint32_t> _trans_to_rotation_mt_set;
    //能被转为轮播样式的idea数
    uint32_t _can_trans_to_rotation_mt_adv_num;
    //命中轮播样式词典的idea数
    uint32_t _hit_trans_to_rotation_dict_adv_num;
    //成功转化为轮播样式的idea数
    uint32_t _trans_to_rotation_adv_num;
    //命中轮播样式，但中间被转置的idea数
    uint32_t _fail_trans_to_rotation_adv_num;

    // 并行请求feedbs获取的广告条数
    size_t pabs_res_adv_num;
    // feedproxy返回的广告条数
    size_t proxy_res_adv_num;

    // cuid常驻点
    char* cuid_freq_resident;

    // cpm server
    bool enable_feed_cpm_server;
    
    //id mapping num
    size_t adv_num;
    size_t new_adv_num;
    size_t ideaid_mapping_adv_num;
    size_t brand_title_mapping_adv_num;
    size_t title_mapping_adv_num;
    
    bsl::hashmap<std::string, cs_intent_query_info_t> _idx_process_query_list;

    // xujiaheng01
    bool is_dirty_device; // 脏设备id
    uint32_t buy_sell_device_level;
    int32_t virtual_pcid; // 映射后的pid cid
    feed::feedas::new_dict::z::DeviceAdjustRatio::V* buy_sell_device_meta;

    crowd_tag_t cvt_crowd; // 买变tag
    uint32_t buy_sell_hack_mining_type;
    std::unordered_set<uint32_t> active_blacklist_userids; // 已安装屏蔽list
    std::unordered_map<uint32_t, const char*> iaa_userids;
    IaaRedis iaa_buy_redis; // 投放侧转化预估
    std::string iaa_buy_redis_read_info;
    std::string iaa_buy_redis_write_info;
    IaaRedis iaa_freq_redis; // 变现侧频控
    IaaRedis iaa_install_redis; // 变现侧已安装屏蔽
    std::vector<std::vector<advt_data_t*>> redis_install_response_new;
    IaaRedis antou_freq_redis; // 暗投频控
    std::vector<std::vector<advt_data_t*>> redis_antou_freq_response_new;

    RealtimeControlRedis mt_comp_redis; // 端智能实时调控

    // 实时调控
    uint32_t realtime_mt_comp_strategy_id;
    uint32_t realtime_mt_comp_bid;
    float realtime_mt_comp_ectr; // 实时调控ectr
    RealtimeMtCompMeta realtime_mt_comp_meta[MT_COMP_INDEX_CNT];

    uint32_t iaa_buy_value; // iaa 转化预估返回值
    uint32_t iaa_freq_value; // iaa 频控返回值

    redis::BesRealTimeQueryList _bes_realtime_query_list;
    redis::BesRealTimeQueryList _bes_realtime_query_list_write;
    std::vector<std::string> _bes_realtime_query_redis_keys;

    // trace get_text存储
    std::vector<std::string> bid_traces;
    std::vector<std::string> price_traces;
    std::vector<std::string> adcpm_ratio_traces;


    // 本来应该使用配置化的形式定义的参数，但出于快速回滚的需要，通过词表的形式进行注册
    // 大部分情况下不会轻易变动，所以命名为静态参数
    BesStaticParams bes_static_params;

    appsid_property _appsid_property; // 媒体属性
    std::vector<uint32_t> _valid_mt_comp_list; // 媒体容忍的端智能列表
    std::string _valid_mt_comp_list_str; // 媒体容忍的端智能列表字符串
    
    const feed::feedas::new_dict::z::IapMediaInfo::V* iap_media_info_ptr;
    const feed::feedas::new_dict::z::ExpandAsnParams::V* expand_asn_params_ptr;

    std::vector<uint32_t> trade_tags; // 媒体属性

    //互动广告支持插屏直出
    bool is_support_hd_chaping;

    // 词包逻辑
    std::vector<std::string> query_package_list;
    bool is_use_query_package;

    // 意图词逻辑
    std::vector<std::string> intent_list;
    std::vector<intent_package_info_t> intent_info_list;

    //feeduserq
    bool is_feeduserq_valid;

    //feedannq
    bool is_feedannq_valid;

    //feedusq
    bool _is_feedusq_valid;

    //ocpcuserq
    bool is_ocpcuserq_valid;

    //ctcvruserq
    bool _is_ctcvruserq_valid;

    //dislikeuserq
    bool _is_dislikeuserq_valid;
    
    //infortitleq
    bool _is_infortitleq_valid;

    //is_req_intent
    bool _is_req_intent;

    //roiuserq
    bool _is_roiuserq_valid;

    //imageuserq
    bool _is_imageuserq_valid;

    //credit_imageuserq
    bool _is_credit_imageuserq_valid;

    // feedunifysortq
    bool _is_feedunifysortq_valid;

    // deviceid is null
    bool _deviceid_null;

    // compet info
    bool _compet_status;
    uint64_t _compet_price;
    bool _compet_boost_v1;
    float _compet_fc_ratio;
    uint32_t _compet_back_type;

    // media group
    bsl::string media_groupid;

    //bs deeproiq
    bool _is_bs_deeproiuserq_valid;

    //mtq eplay
    bool _is_mtq_eplay_valid;

    //single_element_userq
    bool _is_elementuserq_valid;

    //reshow is exp cuid
    bool _is_reshow_exp_cuid;

    // dssm query res
    bool _is_dssm_query_valid;

    // feedasq_user_model
    bool is_feedasq_user_model_valid;
    // feedasq_user_model_pbz
    bool is_feedasq_user_model_valid_pbz;
    // 这个
    bool is_feedasq_user_model_requested;
    feed::predictor::api::UserEmbeddingData asq_embd_data;
    const feed::predictor::api::UserEmbeddingDataZ* _asq_embd_data_pbz;

    //relq
    bool _is_relq_valid;
    bool _enable_relq;

    bool _is_skip_cache;
    // attention statistics
    uint32_t _response_len;    
 
    //deepcfq
    bool is_deepcfq_valid;
    feed::tianlu::AdditionalLimit _tianlu_additional_limit;
    feed::tianlu::CommonFilterTransData _common_filter_trans_data;
    feed::com::ColdBootInfo _cold_boot_info;
    float _boost_time_pv_ratio;
    uint64_t _boost_success_boost_id;

    std::string _os_version;

    //videoannq
    bool _is_videoannq_valid;
    
    //videofeedannq
    bool _is_videofeedannq_valid;

    //novelannq
    bool _is_novelannq_valid;

    // besannq
    bool _is_besannq_valid;

    // besscvrannq
    bool _is_besscvrannq_valid;

    // besctcvruserq
    bool _is_besctcvruserq_valid;
    
    // bescvruserq
    bool _is_bescvruserq_valid;

    // besdeepcvruserq
    bool _is_besdeepcvruserq_valid;

    //user_related_adv_res
    bool _is_user_related_adv_res_valid;
    
    bool _is_bes_graph_user_res_valid;

    bool _is_clique_graph_user_res_valid;

    bool _is_sortq_clique_graph_user_res_valid;

    // feed_graph_user_vec
    bool _is_feed_graph_user_vec_valid;

    // feed_graph_material_user_vec
    bool _is_feed_graph_material_user_vec_valid;

    // dxd ecommerce_deepcfq
    bool _is_e_commerce_deepcfq_valid;

    bool need_request_besroiq;

    bool need_request_besroihq;

    bool need_request_videoroiq;

    bool need_request_beswinq;

    bool customer_center_status; //客户中心请求是否成功 1:成功，0:失败

    bool is_video_explore_pv;

    //feedsimq
    bool _is_feedsimq_valid;
    std::vector<uint64_t> _strategy_phase_times;
    bsl::string _strategy_plugin_time;
    bsl::string _strategy_plugin_adv_num;

    // 重新定义分支
    std::vector<IntentInfoAs> query_list;
    std::vector<IntentInfoAs> package_list;
    std::vector<IntentInfoAs> search_keyword_list;
    std::vector<IntentInfoAs> intent_keyword_list;
    std::vector<IntentInfoAs> queryprofile_list;
    std::vector<IntentInfoAs> cpm_query_list;

    //interest
    std::vector<interest_t> _interest_list;
    // feedbs选词
    std::vector<IntentInfoAs> feedbs_query_list;
    std::vector<IntentInfoAs> feedbs_package_list;

    uint64_t time_stamp;

    // for bes_assistq
    bool bes_assistq_hit_interest;
    std::vector<uint32_t> bes_bs_assistq_vector;
    
    // 助攻q的准入行业 用于兴趣门槛
    std::set<uint32_t> interact_assistq_industry;
    double max_price_cpm_without_assistq;

    std::vector<besFullAssistq> bes_full_assistq;

    std::map<uint32_t, besFullAssistq> model_id_info;

    // for multi_adcpm_ratio
    bool _is_multi_adcpm_tu;
    float multi_adcpm_ratio_vector[MULTI_ADCPM_RATIO_MAX];

    // notice日志的buffer
    bsl::string notice_log_buffer;

    // modules 启动前预存的 notice 字段信息, 追加在 ReqProcessQueryCtx 的 record_notice_log() 尾部
    uint32_t enforce_tmo_plan;

    float first_price_ratio;
    std::list< std::pair<std::string, std::string> > index_log_buffer;
    std::map<std::string, long long> func_time_log_buffer;

    std::map<std::string, uint32_t> predictor_status;

    uint32_t new_age_id;
    uint32_t age_id;
    uint32_t new_age_v2_id;
    uint32_t age_v2_id;
    uint32_t gender_id;
    uint64_t gid;
    uint64_t bs_product_id;
    uint64_t pa_product_id;
    uint32_t truncate_num;
    int32_t adv_real_return_num;
    uint32_t multi_truncate_num[MAX_SRC_NUM];
    uint32_t before_ocpc_preselect_adv_num;
    uint32_t before_ocpc_preselect_ocpc_adv_num;
    uint32_t hour_refresh_num_pred;
    uint32_t cuid_rank_control_value; 
    // baichuan directional info
    char bc_directional_info[MAX_BC_DIRECTIONAL_INFO_LEN];
    char interest_ids[MAX_BC_DIRECTIONAL_INFO_LEN];

    // uas
    bool is_use_uas;
    uint32_t uas_type;
    std::string uas_user_id;

    //各个用户画像平台是否valid
    uint32_t is_uas_valid;
    uint32_t is_kaiwu_valid;

    bsl::AutoBuffer* p_auto_buf;

    char adrest_ovlexp_buff[ADREST_OVLEXP_MAX_LEN];

    // feeproxy ovlexp buff
    char feedproxy_ovlexp_buff[FEEDPROXY_OVLEXP_MAX_LEN];

    // usercenter ovlexp buff
    char usercenter_ovlexp_buff[USERCENTER_OVLEXP_MAX_LEN];
    // customercenter ovlexp buff
    char customercenter_ovlexp_buff[CUSTOMERCENTER_OVLEXP_MAX_LEN];
    char intentservice_ovlexp_buff[INTENTSERVICE_OVLEXP_MAX_LEN];
    // rtaserver ovlexp buff
    char rtaserver_ovlexp_buff[RTASERVER_OVLEXP_MAX_LEN];

    // predictor itp header
    char predictor_itp_header_buff[PREDICTOR_OVLEXP_MAX_LEN];

    // predictor gst api
    im::fugue::memory::Region _region;
    // im::fugue::memory::Region _xbox_region;
    // gst api roiq
    uint32_t roisortq_only;
    std::set<int> mod_set;
    std::set<int> fastsupport_transtype_set;
    std::map<uint32_t, int> transtype_model_dict;

    int is_request_redis_status;

    //user churn ratio
    double  cuid_churn_ratio; //用户流失率

    // 基于滑屏速度调整ctr门槛
    double  cuid_richq_ratio;

    uint32_t cuid_time_online; //用户在线时长预估，单位秒
    double time_online_based_mincpm; 

    float media_id_mapping_prob;

    // one click lift redis
    std::vector<bsl::string> _one_click_lift_redis_key_vec;
    std::map<bsl::string, uint64_t> _one_click_lift_redis_key_planid_map;
    baidu::rpc::Controller _one_click_lift_cache_controller;
    baidu::rpc::RedisRequest _one_click_lift_redis_req;
    baidu::rpc::RedisResponse _one_click_lift_redis_response;
    bool _is_send_one_click_lift_cache_req;
    bool _is_recv_one_click_lift_cache_req;
    bool _one_click_lift_cache_rev_status;
    int64_t _one_click_lift_cache_mget_time;
    std::map<uint64_t, std::string> _one_click_lift_plan_map; //one_click_lift redis's return
    std::map<bsl::string, bsl::string> _one_click_lift_save_map; // save to redis

    //info for autobid redis
    //get
    std::vector<bsl::string> _autobid_redis_key_vec;
    baidu::rpc::Controller _autobid_cache_controller;
    baidu::rpc::RedisRequest _autobid_redis_req;
    baidu::rpc::RedisResponse _autobid_redis_response;
    bool _is_send_autobid_cache_req;
    bool _is_recv_autobid_cache_req;
    bool _autobid_cache_rev_status;
    int64_t _autobid_cache_mget_time;
    std::map<uint64_t, std::string> _autobid_unit_map; //autobid redis's return
    //write
    bool _set_autobid_cache_status;
    uint32_t _autobid_cache_mset_time;
    std::map<bsl::string, bsl::string> _autobid_mset_map; // autobid mset to redis

    //user_dislike info parse info
    uint32_t is_user_dislike_info_empty;

    // 冷启
    // 标志冷启广告是否扶持成功
    bool boost_succeed_flag;
    // 标志冷启广告是否需要扶持，如果冷启广告已经能够返回，那么不需要扶持
    bool not_need_to_boost_flag;
    int boost_src_idx;
    int boost_des_idx;
    double boost_multarget_pricesort_score;
    bool boost_is_use_cupt;
    float boost_spend_budget_adjust_ratio;
    feed::BoostPvType boost_pv_type;


    // richq_control_v3
    std::vector<uint64_t> union_set_ave_cpm;
    std::vector<uint64_t> union_set_cpm_var;
    std::vector<uint32_t> union_set_size;
    std::vector<uint32_t> union_set_trade1;
    std::vector<uint32_t> random_action_idx;
    uint64_t advlist_ave_cpm;
    uint64_t advlist_cpm_var;
    uint32_t advlist_size;

    std::vector<DislikeTrade1Item> _dislike_trade1_vector;

    uint32_t _user_level;
    // last_richq
    uint32_t _last_ori_richq;

    std::set<uint64_t> xbox_ideaid_dedup_set;
    std::set<uint64_t> xbox_brand_sign_dedup_set;
    
    std::vector<attention_rank_item> attention_rank_info_vec;
    std::vector<string> attention_result_term_vec;

    uint32_t _enable_assist_attention;
    float _assist_attention_weight_coe;
    float _assist_attention_score_coe;
    uint32_t _assist_attention_term_limit;
    std::vector<attention_rank_item> assist_attention_rank_info_vec;

    std::map<std::string, std::set<int> > _text_hashsign_table;

    bsl::string showninfo_freq_data;

    std::map<uint64_t, uint32_t> _history_ideaid_table;
    std::map<uint32_t, uint32_t> _history_userid_table;
    std::set<uint32_t> _trade2_is_click;
    std::set<std::string> _query_is_click;
    std::map<uint64_t, std::string> _ideaid_query_map;
    std::map<uint64_t, uint32_t> _ideaid_trade2_map;

    std::vector<EntityTimePair> _history_ideaid_vector;
    std::vector<EntityTimePair> _history_tradeid_vector;
    std::vector<EntityTimePair> _history_brand_vector;
    std::vector<EntityTimePair> _history_userid_vector;
    std::vector<EntityTimePair> _history_subject_vector;
    std::vector<SignTimePair> _title_signs_vector;
    std::vector<HistoryAdvData> _histroy_adv_data_list2;
    std::map<uint64_t, std::vector<double> > _adv_vector_map;
    std::map<uint64_t, std::vector<double> > _adv_title_vec_map;
    std::map<std::string, uint32_t> _adv_query_branch;

    // 频控数据透传feedbs，按时间排序截断
    std::vector<HighQualityAdvItem> _high_quality_advs;
    std::vector<HighQualityAdvItem> _redis_quality_advs;
    std::vector<HighQualityAdvItem> _cache_quality_advs;
    std::vector<TradeFreqControlAdv> _trade_freq_control_advs;
    std::map<uint64_t, uint32_t> _ideaid_srcid_map;

    // 追打数据
    std::map<std::string, uint64_t> _zhuida_state_map;

    // 历史点击广告planid
    std::set<uint64_t> _history_click_planid_set;
    std::map<int, std::set<uint64_t> > _showninfo_click_planid_map;

    //历史最新曝光广告的 cpm 值，cmatch维度
    std::map<int, uint64_t> _showninfo_last_cpm_map;

    //  词包通配符信息
    std::map<std::string, cibao_info_t> cibao_wildcard_map;
    //  aod词包通配符map
    std::map<std::string, std::string> aod_cibao_wildcard_map;
    //  地域词包使用默认值进行替换
    bool is_use_default_region_wildcard;
    
    // freq_control
    DislikeAdvItem _latest_freq_control_idea;

    float _trade2_time;
    float _winfo_time;
    float _user_time;
    float _brand_time;
    float _idea_time;
    float _plan_time;
    float _fdmc_time;
    float _title_time;
    float _parse_upin_time;

    // ue-agile_card
    bool agile_card_response_flag;
    uint32_t agile_card_num_limit;

    //记录交互失败的模块
    bool _qa_is_xbox_talk_fail;
    itp::res_writer_t<feedas_feed::asp_res_t>* _qa_asp_res_writer;

    //标识pro_pos_condition函数中是否执行monitor打印
    std::map<int, double> position_prob_map;

    //upin data quit boost structure support
    std::map<uint32_t, int> user_eshow_map;
    std::map<uint32_t, int> user_click_map;
    
    //user session segment
    scw_inner_t* _scw_inner;
    scw_item_t* _scw_item;
    std::vector<std::string> _term_list;
    std::vector<float> _user_vec;
    uint32_t user_profile_index;
    uint32_t actionq_by_scroll_info;
    bool get_actionq_suc;
    // rigq
    std::list<std::vector<float> > _tag_vec_list;

    // 请求feedproxy成功率统计
    uint32_t _req_feedproxy_fail;
    
    uint32_t _need_adapt_pic_size;
    
    // feedrichq rl
    bool _is_feedrichq_rl_valid;
    feeduserq_if::FeedUserqRes _feedrichq_rl_res;

    //intentxq and userq
    feeduserq_if::FeedUserqRes _feeduserq_res;
    std::vector<intent_xq_info_t>   _process_xq_list;
    feeduserq_if::FeedUserqRes feedannq_res;
    feeduserq_if::FeedUserqRes ocpcuserq_res;
    feeduserq_if::FeedUserqRes _ctcvruserq_res;
    feeduserq_if::FeedUserqRes _dislikeuserq_res;
    feed::predictor::api::ResQuality _infortitleq_res;
    feed::predictor::api::ResQuality _dssm_query_res;
    feeduserq_if::FeedUserqRes _roiuserq_res;
    std::vector<feeduserq_if::FeedUserqRes> _relq_res_list;
    // 存储ideaid, andersen value
    // 存放于td中是为了方便后期安徒生逻辑从post模块迁移出来
    std::map<uint64_t, andersen::AndersenJson> andersen_feedimage_xbox;
    std::map<int, uint64_t> index_ideadid_map;
    feeduserq_if::FeedUserqRes deepcfq_res;
    feeduserq_if::FeedUserqRes _videoannq_res;
    feeduserq_if::FeedUserqRes _videofeedannq_res;
    feeduserq_if::FeedUserqRes _novelannq_res;
    feeduserq_if::FeedUserqRes _besannq_res;
    feeduserq_if::FeedUserqRes _besscvrannq_res;
    feeduserq_if::FeedUserqRes _besctcvruserq_res;
    feeduserq_if::FeedUserqRes _bescvruserq_res;
    feeduserq_if::FeedUserqRes _besdeepcvruserq_res;
    feed::UserVec _e_commerce_deepcfq_res;

    // user_related_adv_res
    std::vector<feeduserq_if::FeedUserqRes> _user_related_adv_res_list;

    std::vector<feeduserq_if::FeedUserqRes> _bes_graph_user_vectors;

    std::vector<feeduserq_if::FeedUserqRes> _clique_graph_user_vectors;
    feeduserq_if::FeedUserqRes _clique_graph_scene_vector;
    feeduserq_if::FeedUserqRes _clique_graph_scene_vector_clk;
    feeduserq_if::FeedUserqRes _clique_graph_scene_vector_conv;
    feeduserq_if::FeedUserqRes _clique_graph_scene_vector_deepconv;
    feeduserq_if::FeedUserqRes _clique_graph_scene_vector_cpt; // 推理模型场景向量(cmatch、pkg_name、tu组合为key)
    feeduserq_if::FeedUserqRes _clique_graph_scenek_vector_cpt; // 推理模型场景向量(cmatch、pkg_name、tu组合为key)
    feeduserq_if::FeedUserqRes _clique_graph_queryq;
    uint32_t _clique_graph_scene_vec_vaild_cnt;
    feed::CliqueGraphUserInfo _clique_graph_user_info;

    std::vector<feeduserq_if::FeedUserqRes> _sortq_clique_graph_user_vectors;

    std::map<std::string, vector<feeduserq_if::FeedUserqRes>> _bes_recall_trade_model_scenes;
    std::map<std::string, vector<feeduserq_if::FeedUserqRes>> _bes_recall_trade_model_uservecs;
    std::vector<feeduserq_if::FeedUserqRes> _bes_recall_u2i_mega_model_uservecs;
    feeduserq_if::FeedUserqRes  _bes_recall_u2i_mega_model_scenevecs;
    uint32_t _mega_scenevec_cnt;
    uint32_t _mega_proxy_userscene_cnt0;
    uint32_t _mega_proxy_userscene_cnt1;
    uint32_t _mega_proxy_userscene_cnt2;
    // 新设备的兜底逻辑在feedproxy_process_module.cpp，可能会修正新设备状态！在这之前使用需要注意！
    uint32_t _device_first_pv_date;          // 设备第一次广告检索pv的日期（与北京时间1970年1月1日0点的间隔天数）。0表示未知。
    int32_t _device_first_pv_interval_days = -1;  // 设备第一次广告检索pv与当前时间的间隔天数。0表示新设备，-1表示未知。
    uint32_t _device_last_pv_date;           // 设备最后一次广告检索pv的日期（与北京时间1970年1月1日0点的间隔天数）。0表示未知。
    int32_t _device_last_pv_interval_days = -1;   // 设备最后一次广告检索pv与当前时间的间隔天数。0表示新设备，-1表示未知。
    uint32_t trigger_signal_mining_type; // xbox预期召回的mining_type
    bes_user::WangzhuanStatistics _wangzhuan_statistics_data;
    std::vector<feed::HierarchyTriggerSignals> _hierarchy_trigger_signals; // 分层触发信号
    // std::vector<feed::HierarchyTriggerSignals> _hierarchy_trigger_signals_xbox_center;
    // std::vector<feed::HierarchyTriggerSignals> _hierarchy_trigger_signals_intent_service;

    feed::UserVec _feed_graph_user_vec;

    feed::UserVec _feed_graph_material_user_vec;


    //安图生imageq
    feeduserq_if::FeedUserqRes _imageuserq_res;
    feeduserq_if::FeedUserqRes _credit_imageuserq_res;

    feeduserq_if::FeedUserqRes _feedunifysortq_res;

    //bs deeproiq
    feeduserq_if::FeedUserqRes _bs_deeproiuserq_res;

    //mtq eplay
    feeduserq_if::FeedUserqRes _mtq_eplay_res;

    //single element user q
    feeduserq_if::FeedUserqRes _elementuserq_res;

    uint32_t request_imageq_num;
    std::map<uint64_t, uint32_t> imageq_rec_num;
    std::map<uint64_t, uint32_t> imageq_self_num;
    std::map<uint64_t, std::vector<float> > imageq_rec;
    std::map<uint64_t, std::vector<float> > imageq_self;
    std::map<uint64_t, bsl::var::Dict> imageq_idea_json_map;

    std::vector<float> _video_tag_vec;
    std::vector<float> _video_title_vec;
    std::string _brands_from_video_title;
    
    FuncTimeTracker _func_time_tracker;

    uint32_t examq_cur_rank;
    map<uint32_t, uint32_t> examq_rank_map;
    bsl::string cross_pv_adv_str;

    uint32_t _sdk_applist_flag;
    uint32_t _mtj_applist_flag;
    uint32_t _getui_applist_flag;
    uint32_t _sdk_applist_num;
    uint32_t _mtj_applist_num;
    uint32_t _getui_applist_num;
    uint64_t _invest_will;

    uint64_t ue_title_state;
    uint64_t ue_trade1_state;
    double rl_wctr;
    double rl_wclkq;
    std::vector<RLAdvData> _history_rl_adv_data_list;

    uint64_t richq_trade1_state;

    uint32_t pkg_after_prod_num;
    uint32_t it_after_prod_num;

    // programmatic creative
    std::vector<uint32_t> pic3_order_set;
    uint32_t pic3_order_set_size;
    std::vector<uint32_t> ord_prog_valid_mt;
    std::vector<uint32_t> ord_prog_mt_whtlist;
    //bes流量分数等级
    uint32_t bes_level;

    //bes图片转置的图片类型
    std::vector<uint32_t> bes_pic_image_type_list;
    std::vector<uint32_t> bes_mt_transform_black_type;
    uint32_t bes_mt_transform_need;
    uint64_t bes_mt_transform_type;
    uint32_t pic_v2h_width; // 图文竖转横之后的宽，默认值1140
    uint32_t pic_v2h_height; // 图文竖转横之后的高，默认值640
    bool bes_request_program_idea;
    std::vector<double> bes_cpm_thr_list;


    //tl_pid,tl_cid,afd_pid,afd_cid,
    //afd_location_type,location_select_type
    int tl_pid;
    int tl_cid;
    int afd_pid;
    int afd_cid;
    uint32_t intent_pid;
    uint32_t intent_cid;
    uint32_t intent_did;
    uint32_t intent_placeid;
    uint32_t intent_place_type;
    int afd_location_type;
    int location_select_type;
    uint32_t cca_pid;
    uint32_t cca_cid;
    uint32_t cca_other_pid;
    uint32_t cca_other_cid;
    bool cca_hit_givt;

    // session embedding 结果
    bool is_eq_affected_flow;

    // usercenter 状态
    bool is_usercenter_succ;
    bool is_uc_freq_succ;

    // redis cache
    bool need_redis_update;
    std::vector<CacheItem> cache_info;
    uint32_t eureka_cache_unit_size;
    uint32_t eureka_cache_idea_size;
    uint32_t eureka_cache_cur_pv_unit_size;
    uint32_t eureka_cache_cur_pv_idea_size;

    // filter Cache
    std::vector<QCacheItem> filter_cache_write; // 当次pv被过滤掉的物料 + 缓存去重后的物料
    std::vector<QCacheItem> filter_cache_read; // 存放从cache中查询到的物料
    std::set<uint64_t> cur_idea_set;
    std::set<uint64_t> cur_unit_set;
    uint32_t cache_type;
    // filter Cache log
    int hit_filter_cache; // 当次pv是否查询到缓存
    uint32_t filter_ori_len; // 缓存长度
    uint32_t valid_filter_len; // 缓存有效广告长度
    uint32_t invalid_filter_len; // 过期缓存长度
    uint32_t filter_write_len; // 当前pv门槛过滤长度
    uint32_t filter_dedup_len; // 缓存去重长度
    uint32_t filter_merge_len; // 合并后队列长度
    uint32_t filnal_filter_write_len; // 写入redis的cache长度

    //q cache sort
    std::set<uint64_t> filter_cache_unit_monitor_set;
    std::set<uint64_t> filter_cache_idea_monitor_set;
    uint32_t proxy_resp_cache_unit_num;
    uint32_t proxy_resp_cache_idea_num;
    uint32_t filt_cache_write_unit_num;
    uint32_t filt_cache_write_idea_num;
    uint32_t show_control_cache_unit_num;
    uint32_t show_control_cache_idea_num;

    // Q Cache
    std::vector<QCacheItem> qcache_write;
    std::vector<QCacheItem> qcache_read;
    std::set<uint64_t> cur_qcache_idea_set;
    std::map<uint64_t, QCacheItem> q_cache_map;
    uint64_t real_roiq_total;
    uint64_t real_deeproiq_total;
    uint64_t real_ctrq_total;
    uint64_t real_eplayq_total;
    uint64_t cache_roiq_total;
    uint64_t cache_deeproiq_total;
    uint64_t cache_ctrq_total;
    uint64_t cache_eplayq_total;
    uint32_t hit_qcache_cnt;
    uint32_t deep_hit_cnt;
    uint32_t deep_cache_cnt;

    // Q Cache log
    int hit_qcache;
    uint32_t qcache_ori_len;
    uint32_t valid_qcache_len;
    uint32_t invalid_qcache_len;
    uint32_t qcache_write_len;
    uint32_t qcache_dedup_len;
    uint32_t qcache_merge_len;
    uint32_t filnal_qcache_write_len;
    bool filter_q_cache_need_update;

    // predictor cache
    predictor_cache_info pcache_info;

    // redis cluster cache
    bool need_redis_cluster_update;

    // 记录xbox请求
    std::map<std::string, uint32_t> xbox_records;
    // 记录观星请求
    std::map<std::string, uint32_t> predictor_records;

    // uid embed
    std::string uid_embed; // to asp
    std::vector<float> uid_embed_vec;

    // user_preference control
    std::map<std::string, bool> user_preference_ctrl_ad_map;
    uint32_t preference_exit_total_num_mincpm;
    uint32_t preference_exit_total_num_minbid;

    // user preference advanced user
    uint32_t _ums_advanced_user;

    // user preference info 
    std::set<uint32_t> user_preference_not_trade_set;
    std::set<std::string> _user_tag_of_trade2_set;

    bool device_id_is_valid;
    bool ios_device_id_all_null;

    //混排
    int feed_eshow_level;
    int feed_charge_level;

    int feed_charge_level_adjust_by_active_level;
    double arpu_level_posq_thr_coe;
    double city_level_posq_thr_coe;
    double user_clk_ratio;
    double pos_show_ratio_thr;
    bool is_position_promotion_special_refresh_state;
    std::map<int, std::map<int, uint32_t>> positionq_rank_pos_map;
    std::string positionq_list_str;
    std::string positionq_ue_list_str;
    std::string positionq_eshow_list_str;
    bool is_pull_down_refresh_state;
    bool is_first_session_refresh_num;
    std::map<uint32_t, double> pos_arpu_level_posq_thr_coe_map;
    std::map<uint32_t, double> pos_city_level_posq_thr_coe_map;
    bool project_shidian_revert_flag;

    // adload adjust coe
    double cpm_thr_adjust_coe_by_arpu;

    //小说场景特征
    uint64_t ns_gid;
    std::string ns_penname;
    std::string ns_site;
    std::string ns_description;
    uint64_t ns_chaptercount;
    std::string ns_category;
    std::string ns_tagname;
    uint64_t ns_bookstatus;
    uint64_t ns_word_sum;
    uint64_t ns_price_status;
    uint64_t ns_book_type;
    std::string ns_bookemb;
    std::string ns_pretrain_emb1;
    std::string ns_pretrain_emb2;
    uint64_t ns_placeholder1;
    uint64_t ns_placeholder2;

    //bes attention
    std::string bes_refresh_state; 
    std::string bes_refresh_count;
    std::string bes_category_profile;
    std::string bes_site_profile;
    std::string bes_feed_attention_video;
    std::string bes_feed_attention_short_attentions;
    std::string bes_realtime_total_status;
    std::string bes_realtime_ideaid_status;
    std::string bes_realtime_mtid_status;

    //videoq profile
    std::string  history_shows_7day;
    std::string  history_fplays_7day;
    std::string  history_clks_7day;
    std::string  seqs_time_bucket_clk_7day;
    std::string  history_splays_7day;
    std::string  profile_hour_show_splay_7day;
    std::string  profile_time_bucket_show_clk_3day;
    std::string  profile_video_url_sign_show_clk_7day;
    std::string  profile_trade2_kuaihua_clk_7day;
    std::string  profile_mt_id_kuaihua_clk_7day;
    std::string  profile_brand_kuaihua_clk_7day;
    std::string  profile_hour_show_clk_7day;
    std::vector<float> haokan_emb_vec;

    //bes clk conv profile merge 30 and 7 days
    std::vector<std::string> bes_clk_conv_profile_day30_results;
    std::vector<std::string> bes_clk_conv_profile_day7_results;

    //bes session profile 
    std::string bes_userid_timegap_clk_conv_profile_week;
    std::string bes_planid_timegap_clk_conv_profile_week;
    std::string bes_unitid_timegap_clk_conv_profile_week;
    std::string bes_ideaid_timegap_clk_conv_profile_week;
    std::string bes_mtid_timegap_clk_conv_profile_week;
    std::string bes_brand_timegap_clk_conv_profile_week;
    std::string bes_subject_timegap_clk_conv_profile_week;
    std::string bes_megtrade_timegap_clk_conv_profile_week;
    std::string bes_cmatch_rank_timegap_clk_conv_profile_week;
    std::string bes_tu_timegap_clk_conv_profile_week;
    std::string bes_transtype_timegap_clk_conv_profile_week;
    std::string bes_deviceidpv_timegap_clk_conv_profile_week;

    //bes deep session 
    std::string bes_subject_deep_session;
    std::string bes_brand_deep_session;
    std::string bes_userid_deep_session;
    std::string bes_unitid_deep_session;
    std::string bes_ideaid_deep_session;
    std::string bes_feed_ori_mtid_deep_session;
    std::string bes_transtype_deep_session;
    std::string bes_cmatch_deep_session;
    std::string bes_charge_name_deep_session;
    std::string bes_app_sid_deep_session;
    std::string bes_tu_deep_session;
    std::string bes_media_category_deep_session;
    std::string bes_wnettype_deep_session;
    std::string bes_ad_app_id_deep_session;

    //bes eshow click session
    std::string bes_cmatch_eshow_click_session_48hour;
    std::string bes_userid_eshow_click_session_48hour;
    std::string bes_ideaid_eshow_click_session_48hour;
    std::string bes_rank_eshow_click_session_48hour;
    std::string bes_query_eshow_click_session_48hour;
    std::string bes_brand_eshow_click_session_48hour;
    std::string bes_planid_eshow_click_session_48hour;
    std::string bes_unitid_eshow_click_session_48hour;
    std::string bes_appid_eshow_click_session_48hour;
    std::string bes_app_sid_eshow_click_session_48hour;
    std::string bes_mt_id_eshow_click_session_48hour;
    std::string bes_deviceid_pv_eshow_click_session_48hour;
    std::string bes_video_id_eshow_click_session_48hour;
    std::string bes_subject_sign_eshow_click_session_48hour;
    std::string bes_app_trade2_eshow_click_session_48hour;

    //bes click session
    std::string bes_cmatch_click_session_48hour;
    std::string bes_userid_click_session_48hour;
    std::string bes_ideaid_click_session_48hour;
    std::string bes_unitid_click_session_48hour;
    std::string bes_appid_click_session_48hour;
    std::string bes_app_sid_click_session_48hour;

    //bes mtj profile
    std::string bes_mtj_title_term_7day_profile;
    
    //bes mobile brand info
    std::string dev_sale_price;
    std::string dev_cur_price;
    std::string dev_month_gap;

    //bes phone location info
    uint32_t merged_phone_loc_cid;
    uint32_t merged_phone_loc_pid;
    uint32_t merged_phone_loc_source;

    //bes newtrade profile
    std::string newtrade_appsid_matrix_profile;
    std::string newtrade_appsid_trade_1st_profile;
    std::string newtrade_appsid_trade_2nd_profile;
    std::string newtrade_tu_crowd_tag_profile;
    std::string newtrade_tu_crowd_channel_profile;

    //dev entity clk conv 1m cate profile address  
    std::string dev_entity_clk_1m_cate_profile;
    std::string dev_entity_cv_1m_cate_profile;
    std::string dev_entity_clk_1m_profile;
    std::string dev_entity_cv_1m_profile;
    std::string bes_address_level;    


    //bes kentity profile
    std::string bes_k_entity;
    std::string bes_k_root_cate;
    std::string bes_k_leaf_cate;

    //bes clkpatterns and interest terms
    std::string clks_pattern_bes;
    std::string main_interest_2day_bes;
    std::string general_interest_2day_bes;
    std::string main_interest_7day_bes;
    std::string general_interest_7day_bes;
    std::string main_interest_14day_bes;
    std::string general_interest_14day_bes;
    std::string main_interest_30day_bes;
    std::string general_interest_30day_bes;

    std::string clks_pattern_mtj;
    std::string main_interest_2day_mtj;
    std::string general_interest_2day_mtj;
    std::string main_interest_7day_mtj;
    std::string general_interest_7day_mtj;
    std::string main_interest_14day_mtj;
    std::string general_interest_14day_mtj;
    std::string main_interest_30day_mtj;
    std::string general_interest_30day_mtj;

    // bes game trade profile
    std::string game_query_profile;
    std::string game_title_profile;
    std::string game_gt_profile;
    std::string game_tag_profile;
    std::string game_mtj_title_profile;
    std::string game_entity_profile;
    std::string game_tieba_profile;
    std::string game_attention; 

    // bes Idtype fea
    std::map<std::string, std::pair<std::string, std::string>> media_idtype_map;
    std::string media_idtype_info;
    std::string media_valid_idtype_info;

    bes_lp_sdktime_profile::BesLpSdkTimeProfile bes_lptime_profile_fea;

    // bes cuidbook fea
    bes_cuidbook::BesCuidbook bes_cuidbook_fea;
    // bes all trade cuidbook fea
    bes_at_cuidbook::BesAtCuidbook bes_at_cuidbook_fea;
    // set dxd fea
    bes_at_cuidbook::BesAtCuidbook bes_dxd_fea;
    // history query
    bes_at_cuidbook::BesAtCuidbook bes_history_query_fea;
    // bes user action info, [cur_appsid]
    bes_user_action::BesUserAction bes_appsid_user_action;
    // raw string from intent for asp log
    std::string bes_user_action_str_intent;
    bes_user_action_xbox_exp::BesUserVisitAction bes_user_visit_action;
    // bes_user_action v3
    bes_user_action_xbox::BesUserAction bes_user_k_action;
    // bes_long_gs
    bes_long_gs::BesLongGs bes_long_gs;

    int posq_style_req_num;
    int posq_ue_style_req_num;
    int posq_eshow_style_req_num;
    int usq_style_req_num;
    int roiq_area_style_req_num;
    std::unordered_map<int, std::unordered_set<int>> cur_candidate_rank_postep_list_map;
    std::unordered_map<int, std::unordered_set<int>> cur_posq_ue_candidate_rank_postep_list_map;
    std::unordered_map<int, std::unordered_set<int>> cur_posq_eshow_candidate_rank_postep_list_map;

    std::set<uint32_t> position_promotion_not_allowed_set;

    // 程序化创意
    uint32_t is_prog_super_framework;
    uint32_t is_prog_lightweight_framework;
    uint32_t prog_flow_level;
    bsl::string program_idea_filter;
    bsl::string pg_freq;
    uint32_t req_asq_roiq_sec_suc;
    uint32_t best_title_num;
    uint32_t title_num_select_based_on_titleq;
    uint32_t best_pic_num;
    uint32_t pic_num_select_based_on_imageq;
    uint32_t best_adv_num;
    uint32_t best_adv_num_select_based_on_ee;
    uint32_t sigpic_to_multipic_max_num;
    uint32_t sec_req_roiq_ctrq_trunc_num;
    uint32_t max_program_idea_quota;
    uint32_t program_xbox_version;
    uint32_t program_strategy;
    uint32_t confi_eshow;
    uint32_t confi_click;
    uint32_t confi_ocpc_eshow;
    uint32_t confi_ocpc_conv;
    uint32_t title_num_mtq;
    uint32_t pic_num_mtq;
    uint32_t comb_num_mtq;
    uint32_t title_num_fir_stage;
    uint32_t pic_num_fir_stage;
    uint32_t comb_num_fir_stage;
    float select_set_prob;
    float select_big_prob;
    float select_multi_prob;
    float select_video_prob;
    float select_fir_stage_prob;
    double epsilon;
    std::set<uint32_t> mt_set;
    uint32_t nl_all_adv_filter_monitor[ADV_FILTER_COUNT];
    std::vector<std::string> invalid_mtq_mtid;
    bool enable_elementq_srcid;
    std::set<uint32_t> program_idea_mt_revise_valid_srcid_set;
    uint32_t program_poster_replace_type; 
    
    uint32_t is_need_video_length_filter;//是否需要进行时常过滤
    uint32_t max_ad_duration;//视频广告最大时长限制
    uint32_t min_user_video_length;//需要请求视频广告的最小用户视频时长
    uint32_t news_video_time_length;//资讯视频时常

    bool need_full_width_title; // 需要将title中半角字符转全角

    std::string support_architecture_strategies; 
    bool is_program_select_material_srcid;//这是给mtq模型用的
    bool is_program_idea_srcid; //开了程序化创意的srcid，总入口
    bool is_smart_title_srcid; //开了动态标题的srcid，总入口
    uint32_t is_program_req_new_xbox; //本次pv是请求新xbox还是旧xbox,全部用新xbox后这个字段可以删掉
    std::string program_xbox_name;
    uint32_t req_xbox_quota_limit;
    uint32_t generate_first_stage_all;
    std::string mtq_xbox_name;
    std::string deep_mtq_xbox_name;
    std::string deep_mtq_uservec_loc;
    std::string bs_deeproiq_xbox_name;
    std::string mtq_eplay_xbox_name;
    std::string mtq_cmd_name;
    std::string mtq_comb_feasign;
    uint32_t primary_mtq_uservec_len;
    // titleq softmax 参数
    float titleq_softmax_w0;
    float titleq_softmax_w1;
    float titleq_softmax_b0;
    float titleq_softmax_b1;

    
    //是否包含bes冷启扶持广告
    bool has_bes_coldboot_support_adv;

    //用户第几次刷广告
    int bes_deviceid_pv;
    int bes_deviceid_pv_group10;
    int bes_deviceid_pv_group100;
    bool bes_deviceid_pv_acquired;
    int bes_shuaci_level;

    int besctrq_cache_stat;

    //用户unionid  (与度小满交互需要)
    std::string union_id;
    
    // 用户历史广告点击序列
    std::string trade1_clk_seq;
    std::string trade2_clk_seq;
    std::string brand_clk_seq;
    std::string word_clk_seq;

    std::set<std::string> clk_unitid_set;
    std::set<std::string> user_history_click_unitid_set;

    // bes media package
    std::vector<std::pair<uint64_t, uint32_t> > bes_media_package_tag_version;
    std::vector<uint64_t> applist_from_sdklog_vec;
    std::vector<uint32_t> bes_target_tag_vec;

    //fanmengzhen
    std::vector<uint64_t> yifang_crowdid_list;
    
    //efficient inter shows whitelist
    std::set<uint64_t> bes_efi_shows_white_entity_set;

    uint32_t cuid_tag;
    uint32_t cuid_tag_new; // 好看cuid_tag升级, from xbox
    char user_source[USER_SOURCE_MAX_LEN];
    
    //截断视频替换打点
    uint32_t trun_video_replace_fail_num;
    uint32_t trun_video_replace_succ_num;
    std::vector<std::string> trun_video_replace_fail_vids;

    //视频流量冷启动
    uint32_t video_coldboot_max_cpm;
    uint32_t video_coldboot_base_cpm;
    float video_coldboot_cpm_w;
    bool need_video_coldboot;

    //基于用户分级的ctr cpm门槛调整
    std::map<uint32_t, float> user_trade_tag_based_ctr_thr_ratio_map;
    std::map<uint32_t, float> user_trade_tag_based_cpm_thr_ratio_map;

    // 策略对应cpm门槛值
    std::map<uint32_t, double> strategy_cpm_thr_map;
    // 策略对应ctr门槛值
    std::map<uint32_t, double> strategy_ctr_thr_map;

    //用户tag和分级信息的展现比例控制
    std::set<std::string> cuid_eshow_control_tags;

    //传递给proxy的过滤tag和过滤type
    std::map<uint32_t, std::vector<std::string> > ue_related_filt_info_table;

    // 在strategy阶段异步请求customercenter
    CustomerCenterClient* customercenter;

    SmallappJudgeClient* smallapp_judge;

    LiteIntentServiceClient lite_intent_service_client;

    //appsid tu 粒度标题处理上下限
    uint32_t title_trunc_bottom_num;  //下限
    uint32_t title_trunc_top_num;  //上限

    // 在strategy阶段异步请求 antiService
    AntiServiceClient* anti_service;
    //联盟智能定向产品升级，存储 userid与tag+优先级 的对应关系
    std::map<uint64_t, std::pair<uint32_t, uint32_t> > _automedia_userid_tag_priority;
    //联盟智能定向产品升级，存储 userid与mining_type 的对应关系
    std::map<uint64_t, uint32_t> _automedia_userid_mining_type;

    //联盟智能定向产品升级v2, 使用vector按优先级存储 <user_id, 优先级>, 透传bs时，按优先级进行透传
    std::vector<std::pair<uint64_t, uint32_t>> _automedia_userid_tag_priority_vec;

    //联盟智能定向产品升级v4, 使用vector存储 tag -> priority的关系, 用于tag后续遍历的排序
    std::vector<std::pair<uint32_t, uint32_t>> _automedia_tag_priority_vec;

    std::unordered_map<uint64_t, uint32_t> _automedia_userid_map_tag;

    std::set<uint64_t> _bes_target_tag_userid_set;
    
    //是否是小米机型
    bool _use_xiaomi_mobile;

    // bes ctcvrq替换roiq流量标记
    bool _bes_pv_bsroiq_replace_asroiq;
    bool _bes_adv_bsroiq_replace_asroiq;

    /****** bes 全系统机制相关字段 ******/
    uint32_t _bes_flow_price_methon;
    float _cpx_price_ratio;
    /****** bes 全系统机制相关字段 ******/

    /****** bes mvp相关字段 ******/
    bool _bes_pv_mvp_need_backfill_support;
    
    /****** bes mvp相关字段 ******/

    /****** BES扶持机制相关打点 ******/
    bool _bes_pv_need_strong_support;
    bool _bes_pv_need_coldboost_support;
    bool _bes_pv_need_cpm_support;
    bool _bes_pv_need_backfill_support;
    bool _bes_pv_need_top_support;
    uint32_t _bes_boost_pv_level;
    uint32_t _bes_boost_black_support_type;

    uint32_t _bes_pv_support_sort_target;
    uint64_t _bes_coldboot_total_cpm;   //联盟冷启动整体扶持cpm
    bool _bes_pv_hit_tu_blacklist;
    bool _bes_pv_need_under_cpm;  //过流量底价cpm标记

    uint32_t _bes_pv_backfill_truncate_num;
    uint64_t _bes_pv_backfill_adcpm_sum;
    uint32_t _bes_flow_adcpm_type;
    /****** BES扶持机制相关打点 ******/
    
    bool pv_has_rta_bid_type;
    uint32_t pv_cpc_rta_bid; //cpc广告rta出价

    // hot tag pv-inner freq control
    bool pv_has_hot_tag;

    /****** BES保价报价相关字段 ******/
    bool _is_adcpm_strategy_tu;
    uint32_t bes_adcpm_flow_type;
    double bes_adcpm_target_ratio;
    double bes_adcpm_min_ratio;
    double bes_adcpm_max_ratio;
    std::vector<adcpm_bucket_info_t>   _adcpm_bucket_list;
    /****** BES保价报价相关字段 ******/

    /****** BES竞得率实时决策字段 ******/
    float winq_shows_up_adjust_ratio;
    uint32_t winq_eshow_status;
    /****** BES竞得率实时决策字段 ******/

    /****** 机制优选(端智能)字段 ******/
    bool _pv_mt_comp_whitelist;
    bool _pv_mt_comp_blacklist;
    /****** 机制优选(端智能)字段 ******/

    /****** 曝光频控(扶持统一)字段 ******/
    std::set<uint32_t> eshow_freq_control_userid_set;
    uint32_t eshow_freq_cnt;
    bool eshow_xbox_succ;
    uint32_t bid_eshow_thr;
    uint32_t price_eshow_thr;
    uint32_t adcpm_ratio_eshow_thr;
    uint32_t mt_comp_eshow_thr;
    uint32_t fc_stra_label;
    double pv_ee_ratio;
    std::vector<ctr_ee_ratio_bucket_info_t> ctr_ee_ratio_bucket_list;
    /****** 曝光频控(扶持统一)字段 ******/
    
    std::vector<acb_level_bucket_t> acb_level_bucket_list;
    uint64_t iaa_shuaci_pv; // iaa行业人群刷次次数

    // 激励图集字段
    bool _is_support_encourage_pics;

    bool _is_cache_take_onlineq;

    // pd媒体保价策略字段, 0:默认策略, 1:上游adx下发，2: afd保价词表
    uint32_t _bes_pd_tu_mincpm_strategy;

    // convprofile field
    bsl::string attention_video_convprofile;
    bsl::string short_attentions_convprofile;
    bsl::string attention_statics_convprofile;
    bsl::string secondary_cate_convprofile;
    bsl::string video_subcate_convprofile;
    bsl::string news_style_convprofile;
    bsl::string short_recent_convprofile;
    std::string age_gender_convprofile;
    std::string refresh_convprofile;

    bool interest_in_game;
    uint32_t search_game_time;
    uint32_t attention_word_num;

    // feedas current time
    // 以后需要获取pv当前时间的建议都用这个
    uint64_t feedas_cur_time;

    // media feature profiles、 coec
    // media clk profiles 
    bsl::string clk_as_csid_prof; 
    bsl::string clk_as_vid_prof; 
    bsl::string clk_as_4w1_prof; 
    bsl::string clk_vs_csid_prof; 
    bsl::string clk_vs_vid_prof; 
    bsl::string clk_vs_4w1_prof; 
    // media eplay coec
    bsl::string eplay_vs_coec;

    uint32_t last_refresh2now;
    uint32_t session_start2now;

    bool is_immersive_play; // 沉浸式
    
    std::map<std::string, kfield_keys_info_t> kfield_keys_info_map;

    std::set<int> need_request_preconvq;

    uint32_t global_tower_tag;
    
    uint32_t user_qratio_adjust_random_rate;

    bool is_bes_zhitou_url;

    bool is_shoubai_bes_overlap_ann;

    bool is_baidu_inter_media;

    uint32_t _is_use_persuit_comp;

    int bes_high_quality_advs_info[BHQ_INFO_NUM];
    //bes crowd remark eshow and click msg
    std::map<uint32_t, std::vector<uint32_t>> bes_crowd_remark_freq_msg_map;
    bool bes_crowd_remark_need_freq;
    std::unordered_map<uint32_t, std::vector<uint32_t>> bes_crowd_tag_freq_msg_map;
    std::unordered_map<uint64_t, std::unordered_set<uint32_t>> automedia_userid_tag;
    std::unordered_map<uint32_t, uint32_t> bes_freq_control_tag;
    bool bes_crowd_tag_need_freq;

    bsl::string dt_interest_1;
    bsl::string dt_interest_2;
    bsl::string interest_1_query_info;
    bsl::string interest_2_query_info;

    // xiutan appname and apptrade
    std::string xiutan_app_name;
    std::string xiutan_app_trade;

    std::string medium_category;
    std::string sub_medium_category;
    std::string is_earning_online;

    // ocpc_deep
    std::set<uint32_t> reshow_userid_set;
    std::set<uint32_t> reshow_userid_exclusion_set;
    bool _need_reshow;

    // 用户模型实体
    std::vector<UserIntentionItem> user_intention_ad_list;
    std::vector<UserIntentionItem> user_intention_query_list;
    std::vector<UserIntentionItem> user_intention_short_zhuida_list;
    std::vector<UserIntentionItem> user_intention_app_list;
    std::vector<UserIntentionItem> user_intention_merged_list;
    
    // 最近7天,30天,180天的用户兴趣聚合特征
    std::string us_interest_180days_conv;
    std::string us_interest_180days_clk;
    std::string us_interest_30days_conv;
    std::string us_interest_30days_clk;
    std::string us_interest_7days_conv;
    std::string us_interest_7days_clk;

    // bidword from intentservice
    std::vector<UserIntentRewriteItem> user_query_bidword_list;
    std::vector<UserIntentRewriteItem> user_title_bidword_list;

    // 手机设备信息: 手机品牌 手机价格等
    const feed::feedas::new_dict::z::DeviceBrandFormatDict::V* device_brand_format_dict_ptr;

    float bes_third_adx_adcpm_ratio;
    uint32_t adv_cache_type;

    // 近24小时广告点击&播放list
    std::vector<RealtimeAdvInfo> _realtime_ad_list;
    std::set<uint32_t> _realtime_ad_cmatch_whitelist;

    // jianfang cmatch white list
    std::vector<std::pair<uint64_t, uint64_t> > _jianfang_adv_eshow_list;
    std::vector<uint64_t> _jianfang_userid_list;
    std::set<uint32_t> _jianfang_cmatches;
    std::vector<uint32_t> ue_filt_entity_list;
    std::vector<uint32_t> ue_filt_trade_list;
    uint32_t jf_show_size;
    uint32_t jf_entity_cnt;
    uint32_t jf_entity_filt_cnt;

    //UserPopSum
    UserPopAdvInfo _user_pop_sum;

    // video_funnel_info notice日志打点
    bsl::string video_funnel_info_notice_str;
    
    // 候选队列相关指标
    std::vector<uint32_t> candidate_bid;
    std::vector<uint32_t> candidate_obid;
    std::vector<float> candidate_reach_adjust_coe;
    std::vector<double> candidate_cpm;
    std::vector<uint32_t> candidate_price;
    // 转置成功/失败数量
    uint32_t trans_success_ad_num;
    uint32_t trans_fail_ad_num;
    uint32_t real_need_trans_ad_num;
    // 过滤阶段后剩下的广告数
    uint32_t after_filter_ad_num;

    std::set<int> transtype_need_request_k12flq;
    std::set<std::string> ovlexp_set;
    // videofeedasq从中台获取title的emb
    std::vector<VideoqAdvInfo> _videoq_clk_advs;
    std::vector<VideoqAdvInfo> _videoq_eplay_advs;
    bool is_setvideoq_emb;
    //存videofeedasq的title emb,格式为:clknum,eplaynum,clktitleemb,eplaytitleemb
    std::vector<float> _videoq_emb_data;
    std::map<uint64_t, std::vector<float> > _videoq_emb_dict;
    // video mmdict
    bsl::string mmidct_clkads;  //用户点过广告的ideaid序列
    bsl::string mmdict_eplayads;  ////用户eplay过广告的ideaid序列
    bsl::string mmdict_clkfeas; //用户点过广告的ideaid提取的mmdict
    bsl::string mmdict_eplayfeas; ////用户eplay过广告的ideaid提取的mmdict
    std::unordered_map<std::string, uint32_t> agile_control_typeid2bitmap; // value: agile_feedback_bitmap，每一个bit控制一个敏捷卡选项是否透传
    //  video session_feas 从频控流提取的实时特征
    bsl::string rt_play_time_list;
    bsl::string rt_play_ratio_list;
    bsl::string rt_expose_tonow_list;
    bsl::string rt_time_tonow_list;
    bsl::string rt_nums_tonow_list;
    bsl::string rt_full_stat_list;
    bsl::string rt_clk_userid_list;
    bsl::string splay_mt_id_profile_8hour;
    bsl::string splay_total_profile_8hour;
    bsl::string splay_bucket_nums;
    bsl::string splay_trade2_profile_8hour;
    std::map<uint32_t, std::vector<uint32_t>> rt_trade2_playtimes_map;
    std::map<uint64_t, std::vector<uint32_t>> rt_brandsign_playtimes_map;
    bool has_video_session_feas;
    std::set<uint32_t> _video_session_cmatches;
    // 随机种子
    uint32_t rand_seed;

    std::string rec24h_quant_cluster_list;  //用户24h有效播放title ernie量化id list
    std::string rec24h_quant_category;  //用户24h有效播放title ernie量化id 类别
    std::string rec24h_quant_cluster1; //用户24h有效播放title ernie量化id 簇1
    std::string rec24h_quant_cluster2; //用户24h有效播放title ernie量化id 簇2
    std::string rec24h_quant_cluster3; //用户24h有效播放title ernie量化id 簇3
    std::string rec24h_quant_cluster4; //用户24h有效播放title ernie量化id 簇4

    bsl::string eplay_30d_title_coa_mmdict;  //用户30天有效播放title 粗粒度 mmdict
    bsl::string eplay_30d_title_fine_mmdict;  //用户30天有效播放title 细粒度 mmdict
    bsl::string eplay_30d_title_coa_wcnt_mmdict; //用户30天有效播放title 粗粒度 mmdict 带统计信息
    bsl::string eplay_30d_title_fine_wcnt_mmdict; //用户30天有效播放title 细粒度 mmdict 带统计信息

    bsl::string eplay_30d_url_coa_mmdict;  //用户30天有效播放url 粗粒度 mmdict
    bsl::string eplay_30d_url_fine_mmdict;  //用户30天有效播放url 细粒度 mmdict
    bsl::string eplay_30d_url_coa_wcnt_mmdict; //用户30天有效播放url 粗粒度 mmdict 带统计信息
    bsl::string eplay_30d_url_fine_wcnt_mmdict; //用户30天有效播放url 细粒度 mmdict 带统计信息

    std::vector<uint64_t> eplay_30days_ideaid; //用户30天有效播放的com_idea_id序列
    
    // 长期搜索query信号和完播信号
    std::vector<std::pair<uint64_t, uint32_t>> _long_feed_ad_eplay_list;
    std::vector<std::pair<std::string, uint32_t>> _long_wise_query_list;

    // 凤巢点击ad和转化ad
    std::vector<uint64_t> _fc_click_ad_list;
    std::vector<uint64_t> _fc_conv_ad_list;

    std::vector<std::string> bes_wise_query_list;
    
    std::vector<std::string> appstore_search_query_list_short;
    std::vector<std::string> appstore_search_query_list_long;

    std::vector<std::string> click_titles_180days;

    // 运营商信息
    bool is_parse_operator_id;
    uint32_t operator_id;

    bool pa_is_only_oaid;
    bool pa_is_use_oaid;

    bool is_parse_bes_wise_query_list;

    double candidate_max_cpm;
    PatClient* pat_client;
    bool is_request_rtaserver;

    std::set<uint32_t> record_crowd_index_set;

    // pdsq相关
    PdsUserqClient* pdsuserq_client;

    // feed rta user info
    std::unordered_map<std::string, FeedRtaUserInfo> feed_rta_user_info_map;
    feed::rtaserverclient::RtaserverClient rta_client;
    // rta caid, aaid, bt, ut
    std::vector<std::pair<std::string, std::string>> caid_vec;
    std::string rta_ios_aaid;
    std::string rta_ios_bt;
    std::string rta_ios_ut;
    char file_boot_time[NORMAL_BUFFER_LEN];
    std::string paid;

    // 好看动态楼层密度控制参数
    uint32_t floor_ctrl_time_interval;
    uint32_t floor_interval_lower_limit;
    uint32_t floor_interval_upper_limit;
    uint32_t floor_request_trigger_count;
    uint32_t refresh_first_floor;
    uint32_t boot_first_floor;
    int final_position_reset_count;

    // 好看长时播放插楼控制
    int long_play_insert_time;
    int long_play_request_time;
    uint32_t long_play_refresh_first_floor;

    uint32_t haokan_interaction;            // 互动用户类型
    uint32_t haokan_protected_user_type;    // 保护用户类型

    std::map<std::string, uint32_t> ue_entity_threshold_map;    // 个性化追打实体阈值
    std::map<std::uint32_t, float> ue_trade_threshold_map;      // 个性化茧房实体阈值
    // 追打策略下移至 FeedproxyProcessModule，在 IntentServiceProcessModule 中把参数保存至此
    std::vector<std::tuple<std::string, uint64_t, uint64_t, uint32_t>> ue_zhuida_move_down_params;

    // download 黑名单生效情况监控
    uint32_t download_filter_work;
    uint32_t download_filter_count;
    
    // cpuq 特征数据指标容器
    std::map<uint32_t, int64_t> moduleid_to_metric_map;
    std::vector<int64_t> predictor_cputms; 


    //video cdn restrict
    bool enable_video_cdn_restrict;
    float video_speed_control_download_times;
    float video_speed_control_split_second;
    float bd265_video_play_score;
    float bd265_video_device_score;

    bool enable_program_transform; // 当前请求是否允许程序化创意转置
    std::unordered_set<uint32_t> program_transform_ftype_set; // 若请求维度允许转置，且set不为空，则只允许set中的预算转置

    uint32_t acg_person_credit;
    uint32_t acg_job_stable;
    uint32_t acg_high_consumer;
    uint32_t acg_bx_score_13;
    uint32_t acg_bx_score_10;
    uint32_t acg_wx_model_694;
    uint32_t acg_newuser;
    uint32_t acg_za_fraud;
    uint32_t acg_jiexin_score; 
    
    std::set<uint32_t> bes_banner_transform_identify_ziti; // 标识bes横幅转置流量的媒体表达样式
    std::map<uint32_t, uint32_t> open_screen_size_id_map;
    std::map<std::string, std::vector<const PositionParams*>> rank_pos_params_map; // 广告经过position位置，为final rank filter 所用

    uint32_t boost_adv_operation_num;
    uint32_t boost_adv_normal_num;
    uint32_t boost_adv_operation_add_delta_cpm_num;
    uint32_t boost_adv_normal_add_delta_cpm_num;

    uint32_t global_bid_adjustment_num;

    // elastic_framework
    ElasticManager elastic_manager;
    // trochi_framework
    const TrochiIndexConf* trochi_index_conf;
    
    bool skip_splice_open_screen; // 判断是否跳过开屏转置和裁剪

    std::map<std::string, std::string> headers; //mesh: 传递headers进行路由匹配
    
    // ltvq_multi_class
    std::vector<uint32_t> ltvq_multi_class_untrusty_area_left_vector;
    std::vector<uint32_t> ltvq_multi_class_untrusty_area_right_vector;
    std::vector<float> ltvq_multi_class_untrusty_area_bid_ratio_vector;

    // sdk profile
    std::string sdk_total_profile;
    std::string sdk_cmatch_profile;
    std::string sdk_trade_profile;
    std::string sdk_brand_profile;
    std::string sdk_apppkg_profile;
    std::string sdk_gamename_profile;
    std::string sdk_gametag_profile;

    // 是否需要访问material获取新的落地页url
    bool need_new_download_url;
    
    bool is_need_remove_title_wildcard;

    std::set<uint64_t> vc_upin_user_dedup_set;

    uint64_t game_crowd_id; // 游戏人群id

    std::map<std::string, feeduserq_if::FeedUserqRes> bes_ann_info_map;
    uint32_t timeout_truncate_adv_num;

    bool has_freq_loc;
    bool is_offsite_crowd;

    bool not_request_feedpat = false;

    bool is_antisend = false;

    // 实时时序特征
    std::unordered_map<std::string, uint32_t> realtime_subject_eshow_sequence_map;
    std::unordered_map<std::string, uint32_t> realtime_subject_click_sequence_map;
    std::unordered_map<std::string, uint32_t> realtime_entity_eshow_sequence_map;
    std::unordered_map<std::string, uint32_t> realtime_entity_click_sequence_map;
    std::unordered_map<std::string, uint32_t> realtime_brand_eshow_sequence_map;
    std::unordered_map<std::string, uint32_t> realtime_brand_click_sequence_map;

    video_entity_profile_t video_entity_profile;
    video_mmdict_profile_t video_mmdict_profile;
    bool is_need_video_mmdict_profile;
    bool is_need_proxy_assistq;

    video_content_tag_profile_t video_content_tag_profile;
    MriAdvMonitor mri_adv_monitor;
    bool skip_lite_intent;
    char device_id_cache[NORMAL_BUFFER_LEN];

    // 观星 pair schema 使用的一些数据
    std::vector<std::string> cmatch_transtype_list_vector;
    bool cmatch_first;
    uint32_t clk_num_last_pv;
    bsl::string roiq_cmatch_tower_idx_str;
    bsl::string cmatch_tower_idx_str;
    std::vector<std::string> transtype_list_vector;
    bool hit_tu_level;

    // cputime
    std::atomic<int64_t> query_cputime;
    int64_t main_search_thread_cputime;

    // all xbox model to is_used
    std::map<AssistQUnionModelInfo, uint32_t> xbox_model_configs;
    // AssistQUnionModelInfo has assistq_type + "_" + model_id, need request xbox
    std::vector<AssistQUnionModelInfo> need_request_xbox_models;
    // key is assistq_type + "_" + model_id, xbox result 
    std::map<AssistQUnionModelInfo, float> xbox_qvalue_by_cuid;
    std::map<AssistQUnionModelInfo, float> xbox_qvalue_by_modelid;

    // pv assistq model in user_embedding_phase;
    std::set<AssistQUnionModelInfo> pv_assistq_models;
    // assistq_type + modelid  to AssistqPredictorType
    std::map<AssistQUnionModelInfo, uint32_t> modelid_predictor_mapping;

    int32_t mri_need_trace;
    std::set<uint32_t> online_list_set;
    bool get_empty_cache;

    bool invalid_deviceid;
    
    ParallelStrategyPluginStats* new_strategy_framework_stats;
    bool tu_in_empty_blacklist;
    uint32_t cache_empty_by_epvq;

    // 一键继承相关
    uint32_t inheritor_to_be_bound_num;
    uint32_t inheritor_bound_num;
    uint32_t inheritor_orphan_adv_num;
    uint32_t inheritor_parent_filtered_adv_num;
    uint32_t inheritor_parent_preempted_adv_num;
    uint32_t inheritor_adv_dedup_num;
    uint32_t being_inherited_adv_dedup_num;
    bool is_satisfy_q_inheritance_condition;

    // prices of phone
    uint32_t device_selling_price;
    uint32_t device_current_price;
    uint64_t device_selling_timestamp;

    // pa设备md5/base64
    std::string md5_device_id;
    std::string base64_device_id;
    uint32_t device_id_type;
    
    // time
    time_t now;
    tm now_tm;

    //记录人群包状态
    uint32_t c_stat;

    // winq adx brand
    uint32_t winq_request_model_tag;
    std::string winq_adx_brand;
    uint32_t winq_adx_bucket_left;
    uint32_t winq_adx_bucket_right;
    uint32_t winq_param1;
    uint32_t winq_param2;
    uint32_t adx_winq_stra;
    std::vector<uint32_t> survival_winq_list;

    // winq flow label
    uint32_t winq_efc_label;

    // winsever info to afdbes
    std::string winserver_info;
    
    // query context for besproxy nanoservice, from besproxy repo, not AServer
    im::aserver::Session<bes::proxy::BesProxyDescriptor, FeedasNsheadService> besproxy_nanosvr_qctx;
    im::aserver::Completion<decltype(besproxy_nanosvr_qctx)>* besproxy_completion;
    std::unique_ptr<im::gst::QueryEnvInitializer<QueryEnv>> _env_initializer;
    im::zcopy::MemoryRegionAdapter<im::GlobalMempool> _zcopy_region;

    RtaserverBidClient rtaserver_bid_client;

    SonarManager* sonar_mgr; 
    bes::proxy::ProxySonarHandler* proxy_sonar_handler;

    // SmartFlow
    std::shared_ptr<im::smart_flow::GraphInstance> data_prepare_stra_sf_instance;
    std::shared_ptr<im::smart_flow::GraphInstance> besas_main_sf_instance;

    FlowControlManager flow_control_manager;
    // xbox::QueryContext _xbox_query_context;

    // user_id曝光次数频控
    std::unordered_map<uint64_t, uint32_t> userid_adv_show_map;
    std::set<uint32_t> userid_show_control_cmatches;


    // nearline 相关
    std::vector<FeedBsInfoItem> nearline_adv_items;

    // nearline redis handler
    typedef bes::nearline::NLHandler<NearlineRedisWriter> nearline_redis_handler_t;

    nearline_redis_handler_t *_write_handler;
    //eyeserver
    bes::eyeserver::EyeServerResponse* default_eyeserver_resp;
    std::map<std::string, bes::eyeserver::EyeServerResponse *> eyeserver_resp_ques;

    uint32_t nl_write_2_redis_count;
    bool has_write_pv_com_cache;

    bsl::string stra_adv_stat;

    std::set<std::string> monitor_exposure_url_black_wildcards;
public:
    ThreadData();
    ~ThreadData();
    
    static void env_constructor_fn(void* d) {
        static_cast<ThreadData*>(d)->env_constructor();
    }

    static void env_reset_fn(void* d) {
        static_cast<ThreadData*>(d)->env_reset();
    }

    void env_constructor() {
        // call QueryEnvInitializer reset
        _env_initializer->reset();
        CDEBUG_LOG("env_constructor %p %p:%p [%s:%p]", this, _env_initializer->operator->(), im::gst::g_tls_query_env,
                (*_env_initializer)->_sid, (*_env_initializer)->_td_ptr);
        // call QueryEnv construct
        (*_env_initializer)->construct();
    }
    
    void env_reset() {
        // call QueryEnv reset
        CDEBUG_LOG("env_reset %p %p:%p [%s:%p]", this, _env_initializer->operator->(), im::gst::g_tls_query_env,
                (*_env_initializer)->_sid, (*_env_initializer)->_td_ptr);
        return (*_env_initializer)->reset();
    }

protected:
    ThreadData (const ThreadData&);
    ThreadData& operator=(const ThreadData&);

};

}
}
    

#endif  //APP_ECOM_FEED_FEEDAS_FEEDAS_THREAD_DATA_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
