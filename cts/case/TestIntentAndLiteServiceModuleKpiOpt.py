#!/usr/bin/env python
# -*- coding: gbk -*-
"""
测试：厂商意图平响优化
"""
from lib.feedasmodule.feedas_import import *
import datetime
import time

class TestIntentServiceModuleKpiOptCase(FeedAsCase):
    """
    test intentservice module
    """
    OWNER = "baisichen"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ 全局配置
        """
        confdict = {
                "DYNC_notice_add_tu_appsid_fix":"1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_uas":"1",
                "DYNC_enable_intentservice":"1",
                "DYNC_enable_uc2intentserivce":"1",
                "DYNC_enable_lite_intentservice":"1",
                "DYNC_enable_intent_req_alignment_by_flag": "1",
                "DYNC_tianlu_ignore_req":"1",
                "DYNC_add_intent_title_bidword":"1",
                "DYNC_use_intent_pid_cid":"1",
                "DYNC_set_no_upin_srcids":"1",
                "DYNC_fix_use_intent_pid_cid":"1",
                "DYNC_uas_by_intent":"1",
                "DYNC_set_as_product_type":"1",
                "DYNC_need_ignore_uas_low_logic_switch":"1",
                "DYNC_elastic_framework_use_feedproxy_timeout":"1",
                "DYNC_asplog_record_latency":"1",
                "DYNC_mri_add_besas_tmo": "1",
                "DYNC_elastic_framework":"1",
                "DYNC_elastic_framework_use_intentservice_timeout":"1",
                "DYNC_mri_add_intentservice_tmo":"1",
                "DYNC_liteintent_parse_uas_switch":"1",
                "DYNC_liteintent_parse_rewrite_switch":"1"
        }

        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "usercenter_srcids", "1301,1250")
        self.t.feedas.ModifyConfByCfmod("global_params", "no_upin_srcids", "1301")
        self.t.feedas.ModifyConfByCfmod("global_params", "lite_intentservice_srcids", "1301")

        self.t.feedas.ModifyConfByCfmod("modules",
                "phase[4].module[4].identifier", "IntentServiceProcessModule")
        self.t.feedas.ModifyConfByCfmod("modules",
                "phase[4].module[5].identifier", "UserCenterProcessModule")
        self.t.feedas.ModifyConfByCfmod("modules",
                "phase[4].module[6].identifier", "UpinProcessModule")
        self.t.feedas.ModifyConfByCfmod("modules",
                "phase[4].module[7].identifier", "KaiwuProcessModule")
        self.t.feedas.ModifyConfByCfmod("modules",
                "phase[4].module[8].identifier", "LiteKaiwuProcessModule")
        self.t.feedas.ModifyConfByCfmod("modules",
                "phase[4].module[9].identifier", "UmsProcessModule")

        # 请求
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"",
            "elastic_id":130,
            "elastic_ignore_downstream":1,
            "elastic_timeout":130,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
            ,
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
            "adx_req_trans": "{\"id\":\"123\","
                "\"is_intent_feature\":false,"
                "\"is_intent_prefetch\":true"
                "}",
            
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def testIntentServiceModuleKpiOpt(self):
        """概述：意图kpi&平响优化
           预期：intentServerModule模块不请求idm，设置level_info=2
        """
        self._setup_intentservice_stub()

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[fill_uas] ignore idm req param"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[fill_dmp] ignore idm req param"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[kpi_opt] set intent level_info[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testLiteIntentServiceModuleParseUasRewrite(self):
        """
        概述：测试lite意图模块是否能够正常解析use和rewrite数据
        """
        confdict = {
                "DYNC_notice_add_tu_appsid_fix":"1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_uas":"1",
                "DYNC_enable_intentservice":"1",
                "DYNC_enable_uc2intentserivce":"1",
                "DYNC_enable_lite_intentservice":"1",
                "DYNC_enable_intent_req_alignment_by_flag": "1",
                "DYNC_tianlu_ignore_req":"1",
                "DYNC_add_intent_title_bidword":"0", #关闭intentservice的解析，模拟intentservice模块不返回title_rewrite_bidword_list的情况
                "DYNC_use_intent_pid_cid":"1",
                "DYNC_set_no_upin_srcids":"1",
                "DYNC_fix_use_intent_pid_cid":"1",
                "DYNC_uas_by_intent":"1",
                "DYNC_set_as_product_type":"1",
                "DYNC_need_ignore_uas_low_logic_switch":"1",
                "DYNC_elastic_framework_use_feedproxy_timeout":"1",
                "DYNC_asplog_record_latency":"1",
                "DYNC_mri_add_besas_tmo": "1",
                "DYNC_elastic_framework":"1",
                "DYNC_elastic_framework_use_intentservice_timeout":"1",
                "DYNC_mri_add_intentservice_tmo":"1",
                "DYNC_liteintent_parse_uas_switch":"1",
                "DYNC_liteintent_parse_rewrite_switch":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self._setup_intentservice_stub()
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "begin parse uas rewrite data in lite intent"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "liteintent parse uas_profile response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bidword [ad_intent] is not added into searchkeyword, timestamp [10000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "outer liteintent title bidword, length [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testLiteIntentWithSeachkeyword(self):
        """
        概述:
        1. 测试模拟title_rewrite_bidword_list在intentService不返回的情况
        2. 模拟测试searchkeyword时间戳在一周内的情况
        """
        cur_time = int(time.mktime(datetime.datetime.now().timetuple()))
        self._setup_intentservice_stub(search_query_rewrite_feedbw_list_timestamp=cur_time)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "lite_intent length of searchkeyword [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bidword [ad_intent] is added into searchkeyword, timestamp [{}]".format(cur_time)
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        

    def testHitElastic(self):
        """
        概述：测试lite意图模块命中弹性框架uas降级逻辑时不解析uas
        """
        self._setup_intentservice_stub()

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "elastic_framework set intent level_info[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testHitTrochi(self):
        """
        概述：测试lite意图模块命中通路框架uas降级逻辑时不解析uas
        """
        self.t.feedas.setGflag("besas_trochi_framework")

        confdict = {
                "src_num":1,
                "src_id_0":1301,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"",
                "elastic_id":180,
                "trochi_index": 1301,
                "elastic_ignore_downstream":1,
                "elastic_timeout":130,
                "shown_info":"",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2"
                ,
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
                "adx_req_trans": "{\"id\":\"123\","
                    "\"is_intent_feature\":false,"
                    "\"is_intent_prefetch\":true"
                    "}",
                
            }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        switches = {
                "DYNC_parse_trochi_index":"1",
                "DYNC_trochi_framework":"1",
                "DYNC_trochi_framework_strategy":"1",
                "DYNC_need_ignore_uas_low_logic_switch":"0",
                }
        self.t.feedas.setConfsValue("switches", **switches)

        self._setup_intentservice_stub()

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "trochi_framework set intent level_info[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testAddIntentPvLevelInfoMriSucc(self):
        """
        测试添加pvinfo和levelinfo下的请求意图成功率情况
        """
        confdict = {
                "DYNC_notice_add_tu_appsid_fix":"1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_uas":"1",
                "DYNC_enable_intentservice":"1",
                "DYNC_enable_uc2intentserivce":"1",
                "DYNC_enable_lite_intentservice":"1",
                "DYNC_enable_intent_req_alignment_by_flag": "1",
                "DYNC_tianlu_ignore_req":"1",
                "DYNC_add_intent_title_bidword":"1",
                "DYNC_use_intent_pid_cid":"1",
                "DYNC_set_no_upin_srcids":"1",
                "DYNC_fix_use_intent_pid_cid":"1",
                "DYNC_uas_by_intent":"1",
                "DYNC_set_as_product_type":"1",
                "DYNC_need_ignore_uas_low_logic_switch":"1",
                "DYNC_elastic_framework_use_feedproxy_timeout":"1",
                "DYNC_asplog_record_latency":"1",
                "DYNC_mri_add_besas_tmo": "1",
                "DYNC_elastic_framework":"1",
                "DYNC_elastic_framework_use_intentservice_timeout":"0",
                "DYNC_mri_add_intentservice_tmo":"1",
                "DYNC_liteintent_parse_uas_switch":"1",
                "DYNC_liteintent_parse_rewrite_switch":"1",
                "DYNC_intent_add_level_mri_tmo_switch":"1",
        }

        self.t.feedas.setConfsValue("switches", **confdict)

        self._setup_intentservice_stub()

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "add_low_tmo_mri_log"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testSetLevelInfoWithTmo(self):
        """
        测试通过tmo设置levelinfo
        """
        confdict = {
                "DYNC_notice_add_tu_appsid_fix":"1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_uas":"1",
                "DYNC_enable_intentservice":"1",
                "DYNC_enable_uc2intentserivce":"1",
                "DYNC_enable_lite_intentservice":"1",
                "DYNC_enable_intent_req_alignment_by_flag": "1",
                "DYNC_tianlu_ignore_req":"1",
                "DYNC_add_intent_title_bidword":"1",
                "DYNC_use_intent_pid_cid":"1",
                "DYNC_set_no_upin_srcids":"1",
                "DYNC_fix_use_intent_pid_cid":"1",
                "DYNC_uas_by_intent":"1",
                "DYNC_set_as_product_type":"1",
                "DYNC_need_ignore_uas_low_logic_switch":"1",
                "DYNC_elastic_framework_use_feedproxy_timeout":"1",
                "DYNC_asplog_record_latency":"1",
                "DYNC_mri_add_besas_tmo": "1",
                "DYNC_elastic_framework":"1",
                "DYNC_elastic_framework_use_intentservice_timeout":"0",
                "DYNC_mri_add_intentservice_tmo":"1",
                "DYNC_liteintent_parse_uas_switch":"1",
                "DYNC_liteintent_parse_rewrite_switch":"1",
                "DYNC_intent_add_level_mri_tmo_switch":"1",
                "DYNC_intent_set_level_with_tmo_switch":"1"
        }

        self.t.feedas.setConfsValue("switches", **confdict)

        self._setup_intentservice_stub()

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "set intent level_info with tmo, levelinfo:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def _setup_intentservice_stub(self, search_query_rewrite_feedbw_list_timestamp=10000):
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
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
                "app_list":{
                    "userid":"cuid46717A6ED7C4D88BAFC9032D9BD5A84E|V56R335JD",
                    "installed_app_list":[
                        {
                            "id":11411106028070926334,
                            "name":"爱奇艺",
                            "category_list": [91200301],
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
                        "last_ts":1644508800
                    },
                    {
                        "tag":"饮食健康",
                        "weight":1.0,
                        "last_ts":1644608800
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
            },
            "uas_response":{
                "status":"SUCCESS",
                "user_id": {
                    "type": "CUID",
                    "id": "46717A6ED7C4D88BAFC9032D9BD5A84E|V56R335JD"
                },
                "cookie_level_dt":[
                    {
                        "gender_id":1,
                        "gender_weight":30,
                        "age_id":2,
                        "age_v2_id":2,
                        "age_weight":40,
                        "update_time":1648199714,
                        "query_profile":"蛋糕 鲜花",
                        "other_attribute":[
                            {
                                "item":[
                                    {
                                        "id":70280001
                                    }
                                ],
                                "description":{
                                    "name":"收入水平v5"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "id":70111500
                                    }
                                ],
                                "description":{
                                    "name":"所在行业"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "id":70301200
                                    }
                                ],
                                "description":{
                                    "name":"星座"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "id":70111700
                                    }
                                ],
                                "description":{
                                    "name":"人生阶段"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "id":70010200
                                    }
                                ],
                                "description":{
                                    "name":"婚姻状况"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "id":26
                                    }
                                ],
                                "description":{
                                    "name":"年龄点"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "id":70130202
                                    }
                                ],
                                "description":{
                                    "name":"资产状况"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "id":4
                                    }
                                ],
                                "description":{
                                    "name":"教育水平"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "id":70120200
                                    }
                                ],
                                "description":{
                                    "name":"职业水平"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "id":70050200
                                    }
                                ],
                                "description":{
                                    "name":"消费水平"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "id":70240100
                                    },
                                    {
                                        "id":70240300
                                    }
                                ],
                                "description":{
                                    "name":"消费意愿"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "value":0.04773513227701187
                                    }
                                ],
                                "description":{
                                    "name":"fsu_model_1"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "value":17.54946517944336
                                    },
                                    {
                                        "value":18.143707275390626
                                    }
                                ],
                                "description":{
                                    "name":"fsu_normal_score_v1"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "value":14.743934631347657
                                    },
                                    {
                                        "value":17.638626098632814
                                    },
                                    {
                                        "value":24.684371948242189
                                    },
                                    {
                                        "value":43.462501525878909
                                    }
                                ],
                                "description":{
                                    "name":"fsu_normal_score_v2"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "value":0.5243887305259705
                                    }
                                ],
                                "description":{
                                    "name":"fsu_AccidentInsurance_underwrite_za_v1"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "value":0.20128069818019868
                                    },
                                    {
                                        "value":0.4740082919597626
                                    }
                                ],
                                "description":{
                                    "name":"fsu_model_risk_intelli_v1"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "value":50.130001068115237
                                    },
                                    {
                                        "value":34.380001068115237
                                    }
                                ],
                                "description":{
                                    "name":"fsu_wx_fstreload_v1"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "value":856
                                    }
                                ],
                                "description":{
                                    "name":"个人征信"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "value":4
                                    }
                                ],
                                "description":{
                                    "name":"违约模型"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "value":48
                                    }
                                ],
                                "description":{
                                    "name":"反作弊模型分"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "value":268
                                    }
                                ],
                                "description":{
                                    "name":"中额贷违约分（穿越）"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "value":291
                                    }
                                ],
                                "description":{
                                    "name":"中额贷违约分"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "value":46917
                                    }
                                ],
                                "description":{
                                    "name":"综合意外险风险识别（含自驾意外）分"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "value":"高端消费指数",
                                        "weight":50
                                    },
                                    {
                                        "value":"职业稳定指数",
                                        "weight":10
                                    }

                                ],
                                "description":{
                                    "name":"金融画像因子"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "value":"应用列表详情/{\"cuid46717A6ED7C4D88BAFC9032D9BD5A84E|"\
                                        "V56R335JD\":{\"APPLIST\":{\"爱奇艺\":{},\"华为云\":{\"TYPE\":1},\"自由幻想\":{}}}}"
                                    }
                                ],
                                "description":{
                                    "name":"应用列表"
                                }
                            },
                            {
                                "item":[
                                    {
                                        "value":"设备详情/{\"brand\":\"vivo\",\"model\":\"Y70s\"}"
                                    },
                                    {
                                        "value":"设备详情/{\"brand\":\"oppo\",\"model\":\"reno7\"}"
                                    }
                                ],
                                "description":{
                                    "name":"设备信息v2"
                                }
                            }
                        ],
                        "intent":[
                            {
                                "word": "汽车",
                                "update_time": 1515554194,
                                "type": 13000000,
                                "weight": 31,
                                "source": 0
                            }
                        ],
                        "interest": [
                            {
                                "id":18000000,
                                "weight":28252
                            },
                            {
                                "id":18290000,
                                "weight":90
                            }
                        ]
                    }
                ],
                "video_profile_attribute":[
                    {
                        "attentions":[
                            {
                                "tag":"健康养生",
                                "weight":1.0,
                                "last_ts":1644508800
                            },
                            {
                                "tag":"饮食健康",
                                "weight":1.0,
                                "last_ts":1644608800
                            }
                        ],
                        "update_time":1644608800
                    }
                ]
            },
            "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent", 
                        "timestamp": search_query_rewrite_feedbw_list_timestamp, "predict_cpm": 1.0}
                    ],
                    "title_rewrite_bidword_list": [
                        {"rewrite_intent": "ad_intent_title", "timestamp": 10000, "predict_cpm": 1.0, "source": 1}
                    ]
            }
        }

        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)


