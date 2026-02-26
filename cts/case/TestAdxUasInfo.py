#!/usr/bin/env python
# -*- coding: gbk -*-
"""
测试：使用adx通过intent_all_response.user_profile_response下发的uas数据
"""
from lib.feedasmodule.feedas_import import *
import time
import json
import sys

class TestAdxUasInfoCase(FeedAsCase):
    """
    test intentservice module
    """
    OWNER = "wuqiubin"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ 全局配置
        """
        switches = {
                "DYNC_notice_add_tu_appsid_fix":"1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_uas":"1",
                "DYNC_tianlu_ignore_req":"1",
                "DYNC_use_intent_pid_cid":"1",
                "DYNC_set_no_upin_srcids":"1",
                "DYNC_fix_use_intent_pid_cid":"1",
                "DYNC_adx_uas_info":"1"
        }

        self.t.feedas.setGflag("bda_test")
        self.t.feedas.setConfsValue("switches", **switches)

        self.t.feedas.ModifyConfByCfmod("global_params", "usercenter_srcids", "1301,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "no_upin_srcids", "1301,1251")

        # 请求

        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":3,
            "ignore_kaiwu":1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"location_type\",\"value\":\"0\"},"
                "{\"key\":\"tu\",\"value\":\"tu1\"},"
                "{\"key\":\"app_sid\",\"value\":\"appsid1\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"tu\",\"value\":\"tu2\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid2\"}"
                "]}"
            "]}",
            "adx_req_trans":"{\"id\":\"123\","
                "\"is_intent_feature\":true,"
                "\"is_intent_prefetch\":false,"
                + "\"intent_all_response\":%s" % (
                    json.dumps(self._get_intentservice_data(), ensure_ascii=False)).replace(" ", "") \
            + "}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


    def test_NonPrefetchFlow(self):
        """概述：非厂商流量
           预期：使用adx下发uas数据，ignore UasProcessModule
        """
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "DYNC_add_adx_trans and DYNC_adx_uas_info on."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse_adx_uas_info res[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info update_time: 1648199714"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info age_id: 3"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info age_v2_id: 3"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info gender_id: 2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info age_weight: 40"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info gender_weight: 30"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info income_id: 70280001"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info trade_id: 70111500"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info constellation_id: 70301200"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info agepoint_id: 26"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info asset_id: 70130202"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info educational_level_id: 4"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info job_id: 70120200"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info consumption_id: 70050200"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info query_profile(sz=9): 蛋糕 鲜花"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info dt_interest_vector size: 2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "intent vector title_flag changed at size[1], fc_intent_word_size[1] title_intent_word_size[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info dt_intent_vector size: 3"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info dt_applist size: 3"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info dt_applist_new(sz=6): 爱奇艺"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info dt_applist_hfreq_vector size: 3, dt_applist_lfreq_vector size: 1"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info dt_deviceinfo: vivo#Y70s,oppo#reno7"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info dt_consum_intent_list size: 2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_paipaidai_score: 0.047735"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_paipaidai_score: 0.047735"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_za_score: 0.524389"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_person_credit: 856.000000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_small_break: 4.000000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_za_fraud: 48.000000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_after_mid_break: 268.000000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_mid_break: 291.000000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_jiexin_score: 46917.000000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_an_fraudv1_r0,1: 17.549465,18.143707"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_an_fraudv1_r0,1,2: 14.743935,17.638626,24.684372"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_baixin_r0,1: 0.201281,0.474008"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_high_consumer: 50.000000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = \
            ("upin wise_dt_attr_info video_"
        "profile_weekday_clks[3:1%024:1] video_profile_daytime_clks[5:2] video_profile_gapday_clks[3:2] "
        "video_profile_truncate[健康养生#1.000000#1575531288%02饮食健康#0.800000#1575450000]").decode('gbk').encode('utf8')
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #exp_str = "wise_dt_attr_info use uas data, skip upin parse"
        #AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def _get_intentservice_data(self):
        return {
            "user_profile_response":{
                "basic_profile":{
                    "age_stage":2,
                    "age_v2_stage":2,
                    "gender":1,
                    "age_point":26,
                    "trade":70111500,
                    "asset":70130202,
                    "job":70120200,
                    "marriage":70010200,
                    "income_level":70280001,
                    "consumption_level":70050200,
                    "age_stage_weight":40,
                    "gender_weight":30,
                    "constellation":70301200,
                    "life_stage":70111700,
                    "education":4,
                    "consume_intent":[
                        70240100,
                        70240300
                    ],
                    "life_stage_weight":95,
                    "education_weight":83
                },
                "devices":[
                    {
                        "brand":"vivo",
                        "series":"Y70s",
                        "os_version":"10"
                    },
                    {
                        "brand":"oppo",
                        "series":"reno7",
                        "os_version":"10"
                    }
                ],
                "query_profile":[
                    {
                        "query":"蛋糕",
                        "weight":4.179999828338623
                    },
                    {
                        "query":"鲜花",
                        "weight":1.4299999475479127
                    }
                ],
                "interest_profile":[
                    {
                        "id":18000000,
                        "weight":28252
                    },
                    {
                        "id":18290000,
                        "weight":90
                    }
                ],
                "intent_profile":{
                    "fc_intent_word":[
                        {
                            "type":111111,
                            "word":"美食",
                            "weight":10
                        }
                    ],
                    "title_intent_word":[
                        {
                            "type":222222,
                            "word":"旅游",
                            "weight":30
                        },
                        {
                            "type":333333,
                            "word":"电影",
                            "weight":10
                        }
                    ]
                },
                "app_list":{
                    "userid":"cuid46717A6ED7C4D88BAFC9032D9BD5A84E|V56R335JD",
                    "installed_app_list":[
                        {
                            "id":11411106028070926334,
                            "name":"爱奇艺",
                            "category_list":[91200301],
                            "type":0
                        },
                        {
                            "name":"华为云",
                            "type":1
                        },
                        {
                            "name":"自由幻想",
                            "type":0
                        }
                    ]
                },
                "interest_update_time":1648199714,
                "video_profile":[
                    {
                        "tag":"健康养生",
                        "weight":1.0,
                        "last_ts":1575531288
                    },
                    {
                        "tag":"饮食健康",
                        "weight":0.8,
                        "last_ts":1575450000
                    }
                ],
                "credit_score":{
                    "fsu_model_1":0.04773513227701187,
                    "fsu_normal_score_v1":[
                        17.54946517944336,
                        18.143707275390626
                    ],
                    "fsu_normal_score_v2":[
                        14.743934631347657,
                        17.638626098632814,
                        24.684371948242189,
                        43.462501525878909
                    ],
                    "fsu_accident_insurance_underwrite_za_v1":0.5243887305259705,
                    "fsu_model_risk_intelli_v1":[
                        0.20128069818019868,
                        0.4740082919597626
                    ],
                    "fsu_wx_fstreload_v1":[
                        50.130001068115237,
                        34.380001068115237
                    ],
                    "person_credit":856,
                    "break_score":4,
                    "anti_fraud_score":48,
                    "after_mid_break_score":268,
                    "mid_break_score":291,
                    "comprehensive_risk_score":46917
                },
                "financial_profile":[
                    {
                        "id":50010100,
                        "weight":50
                    },
                    {
                        "id":50010200,
                        "weight":10
                    }
                ]
            }
        }


    def _setup_intentservice_stub(self):
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_stubdata.setData(self._get_intentservice_data())
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
