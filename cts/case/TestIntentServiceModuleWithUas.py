#!/usr/bin/env python
# -*- coding: gbk -*-
"""
测试：uas与intent请求合并优化
"""
from lib.feedasmodule.feedas_import import *
import time

class TestIntentServiceModuleWithUasCase(FeedAsCase):
    """
    test intentservice module
    """
    OWNER = "wuqiubin"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['test_add_huichuan_pvinfo']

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
                "DYNC_set_as_product_type":"1"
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
            "adx_req_trans": "{\"id\":\"123\","
                "\"is_intent_feature\":false,"
                "\"is_intent_prefetch\":true"
            "}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


    def test_IgnoreDMP(self):
        """概述：厂商流量，被tuappsid_whitelist过滤掉
           预期：跳过UasProcessModule；IntentServiceModule请求intent时
                不带dmp_request和rewrite，解析user_profile_response
        """
        # 词表tuappsid whitelist
        tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        tuappsid_whitelist_dict.append(
                **{"cmatch":713, "tu":"[\ttu3\t]", "appsid": "[\t]"})
        self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)

        self._setup_intentservice_stub()

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "src=(1301,"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))

        exp_str = "get uas from Intentservice"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "intent parse uas response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "intentservice ignore dmp for not in tuappsid_whitelist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[make_intentservice_resquest] intentservice_request[flow_info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'user_ids { type: CUID id: "A377367517B4C7570DE8A5B1EB191DD2" } user_ids '\
                '{ type: BAIDUID id: "9EE5CDEAA29D10B31F940C434A447B9D" } user_ids '\
                '{ type: IMEI id: "asdfasdfasdfasdfa123" }'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "TITLE_REWRITE"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "idm_mapping_types: UDWID"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pv_info: BES_FROM_SA"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "level_info: 1"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[prepare_request] prepare intentservice request sucess"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_add_huichuan_pvinfo(self):
        """概述：huichuan请求意图使用新的pvinfo
           预期：走feedas构造intent request通路
        """
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "adx_req_trans": "{\"id\":\"123\","
                "\"is_intent_feature\":false,"
                "\"is_intent_prefetch\":false"
            "}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self._setup_intentservice_stub()

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "src=(1288"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))

        exp_str = "new fill pv_info[17]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def _setup_intentservice_stub(self):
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
                                        "value":"应用列表详情/{\"cuid46717A6ED7C4D88BAFC9032D9BD5A84E|V56R335JD\":{\"APPLIST\":{\"爱奇艺\":{},\"华为云\":{\"TYPE\":1},\"自由幻想\":{}}}}"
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
            }
        }

        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)


