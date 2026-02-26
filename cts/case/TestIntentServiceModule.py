#!/usr/bin/env python
# -*- coding: gbk -*-
from lib.feedasmodule.feedas_import import *
import datetime
import time

class TestIntentServiceModuleCase(FeedAsCase):
    """
    test intentservice module
    """
    OWNER = "menjunyi"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist =['testIntentServiceVideqemb', \
                'testIntentServiceVideqemb2', \
                'testIntentServiceWithFcClickAd', \
                'testIntentServiceWithFcConvAd', \
                'testIntentServiceWithLongFeedInfo', \
                'testIntentServiceWithVcRealtimeAd', \
                'testIntentservice_splayprofile', \
                'testRecordCrowdIndexFromDMPResponse']

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}"
                    "]}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"
            }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                "DYNC_enable_intentservice":"1",
                "DYNC_intentservice_entity":"1",
                "DYNC_set_intent_info_to_besproxy":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        # tuappsid whitelist
        tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        tuappsid_whitelist_dict.append(**{"cmatch":700, "tu":"[\ttu1\ttu2\t]", "appsid": "[\tappdis1\tappsid2\t]"})
        self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)

    def testTuAppsidWhiteListRefuseRequest(self):
        """test TuAppsidWhiteListRefuseRequest"""
        # tuappsid whitelist
        tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        tuappsid_whitelist_dict.append(**{"cmatch":700, "tu":"[\ttu2\t]"})
        self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "intentservice ignore dmp for not in tuappsid_whitelist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testTuAppsidWhiteListRequest(self):
        """test TuAppsidWhiteListRequest1"""
        # found in whitelist dict
        tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        tuappsid_whitelist_dict.append(**{"cmatch":700, "tu":"[\ttu1\ttu2\t]"})
        self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "intentservice is go on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # not found in whitelist dict
        tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        tuappsid_whitelist_dict.append(**{"cmatch":710, "tu":"[\ttu1\ttu2\t]"})
        self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "intentservice is go on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceWithDMPResponse(self):
        """test IntentServiceWithDMPResponse"""

        confdict = {
                   }
        self.t.feedas.setConfsValue("switches", **confdict)
        tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        tuappsid_whitelist_dict.append(**{"cmatch":700, "tu":"[\ttu1\ttu2\t]"})
        self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "dmp_response": {"user_business_tag": [
                    {"type": 1, "tags": [
                        {"basic": {"id": 1}},
                        {"basic": {"id": 2}, "property": {"has_good": 1, "pa_property_list": [
                            {"trade_id": 0, "good_id": 12345, "timestamp": 22345},
                            {"trade_id": 1, "good_id": 32345, "timestamp": 22345}
                            ]}
                        }]}]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "[ignore_dmp] intentservice is go on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[make_intentservice_resquest] intentservice_request[dmp_request { client_id: 1"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'user_ids { type: CUID id: "A377367517B4C7570DE8A5B1EB191DD2" } user_ids '\
                '{ type: BAIDUID id: "9EE5CDEAA29D10B31F940C434A447B9D" } user_ids '\
                '{ type: IDFA id: "asdfasdfasdfasdfa123" }'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feature_params { type: FEED_CROWD_TAG }"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[prepare_request] prepare intentservice request sucess"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '[handle_response] get intentservice response[dmp_response { user_business_tag '\
                '{ type: CUSTOM_ID tags { basic { id: 1 } } tags { basic { id: 2 } property '\
                '{ pa_property_list { trade_id: ECOM timestamp: 22345 good_id: 12345 } pa_property_list '\
                '{ trade_id: TRAVEL timestamp: 22345 good_id: 32345 } } } } }]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '[parse_response] looklike_item[tag_id: 1 weight: 0 source: LOOKALIKE]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[parse_response] pa_user_profile[tag_id: 2 weight: 0 source: SHANTOU timestamp: 0 "\
                "openid_property { pa_property_list { trade_id: ECOM timestamp: 22345 good_id: 12345 } "\
                "pa_property_list { trade_id: TRAVEL timestamp: 22345 good_id: 32345 } }]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceWithEntity(self):
        """test IntentServiceWithEntity"""

        confdict = {
                   }
        self.t.feedas.setConfsValue("switches", **confdict)
        tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        tuappsid_whitelist_dict.append(**{"cmatch":700, "tu":"[\ttu1\ttu2\t]"})
        self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "dmp_response": {
                    "user_business_tag": [
                        {"type": 1, "tags": [
                                 {"basic": {"id": 1}},
                                 {"basic": {"id": 2}, "property": {"has_good": 1, "pa_property_list": [
                                    {"trade_id": 0, "good_id": 12345, "timestamp": 22345},
                                    {"trade_id": 1, "good_id": 32345, "timestamp": 22345}
                            ]}
                        }]}
                    ]
                },

                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },

                "user_tag_response": {
                    "it2_tags": [
                        {"text": "123456",
                            "it_tag_info": {"shows": 1001, "click": 101, "conv": 11,
                                "show_time": 1601481600, "click_time": 1601481500}
                        }
                    ],
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "[ignore_dmp] intentservice is go on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "intent_request { intent_entity_types: ALL }"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feed_ad_clk_entity_list { entity: \"ad_entity\" type: FEED_AD_CLK click: 1 }"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "search_query_entity_list { entity: \"query_entity\" type: KAIWU_WISE_QUERY click: 1 }"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "make user intention item entity[ad_entity] type[2] click[1.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "make user intention item entity[query_entity] type[3] click[1.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add user intention merged: entity [ad_entity] type [1] conv [0.000000] click [1.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add user intention merged: entity [query_entity] type [1] conv [0.000000] click [1.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceWithGetui(self):
        """test IntentServiceWithEntity"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_add_new_intent":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        getui_applist_dict = GetuiApplistDict()
        getui_applist_dict.append(**{"appid": 11579007277652786164, "id": "3"})
        getui_applist_dict.append(**{"appid": 7457780299815119501, "id": "120"})
        getui_applist_dict.append(**{"appid": 5011545345930147186, "id": "370"})
        self.t.feedas.setReloadFile(GetuiApplistDict, getui_applist_dict)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "outer adx start to get getui info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "make_getui_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get getui attribute name[life] id[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui attribute name[consume_level] id[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui device name[mobile_brand] id[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui device name[mobile_language] id[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui interest name[stock_exchange] category[financial_planning] id[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui interest name[Training_abroad] category[education] id[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui appid[11579007277652786164]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui appid[7457780299815119501]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "im_res_print set gt_consume_level[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print set gt_life_stage[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print set gt_mobile_brand[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print set gt_mobile_language[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print set gt_interest[stock_exchange:2,Training_abroad:1,]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print set gt_applist[3,120,370,]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceWithGetui1(self):
        """test IntentServiceWithEntity"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_add_new_intent":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        getui_applist_dict = GetuiApplistDict()
        getui_applist_dict.append(**{"appid": 11579007277652786164, "id": "3"})
        getui_applist_dict.append(**{"appid": 7457780299815119501, "id": "120"})
        getui_applist_dict.append(**{"appid": 5011545345930147186, "id": "370"})
        self.t.feedas.setReloadFile(GetuiApplistDict, getui_applist_dict)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "outer adx start to get getui info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "make_getui_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get getui attribute name[life] id[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui attribute name[consume_level] id[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui device name[mobile_brand] id[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui device name[mobile_language] id[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui interest name[stock_exchange] category[financial_planning] id[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui interest name[Training_abroad] category[education] id[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui appid[11579007277652786164]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui appid[7457780299815119501]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "im_res_print set gt_consume_level[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print set gt_life_stage[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print set gt_mobile_brand[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print set gt_mobile_language[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print set gt_interest[stock_exchange:2,Training_abroad:1,]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print set gt_applist[3,120,370,]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceWithRealtimeAd(self):
        """test IntentServiceWithRealtimeAd"""
        confdict = {
            "src_num": 1, "src_id_0": 1092, "req_num_0": 3, "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":[{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}]}]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "realtime_ad_cmatch_whitelist", "669,687,675,689,545,719")
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"ad_expose_list": [
                    {"cmatch": 545, "advs": [
                        {"ideaid": 9111, "unitid": 111, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30},
                        {"ideaid": 9222, "unitid": 222, "is_click": False,
                            "is_eplay": False, "play_time": 0, "video_time": 0}
                    ], "pvs": []},
                    {"cmatch": 546, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30}
                    ], "pvs": []},
                    {"cmatch": 669, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True,
                            "is_eplay": False, "play_time": 0, "video_time": 30},
                        {"ideaid": 9555, "unitid": 555, "is_click": False,
                            "is_eplay": True, "play_time": 10, "video_time": 30}
                    ], "pvs": []}]},
                    "intent_info": {"basic_profile": {"age_stage": 1}}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[ignore_dmp] intentservice is go on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "src_id[1092] in intentservice_realtime_ad_srcids"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "behavior_request { request_behavior_types: FEED_AD_CLICK "
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_click_cmatch_whitelist: 545"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "make_behavior_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "insert ad_info to _realtime_ad_list, cmatch[545] ad_info[ideaid: 9111 is_click: true " \
            "unitid: 111 is_eplay: true play_time: 10 video_time: 30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert ad_info to _realtime_ad_list, cmatch[545] ad_info[ideaid: 9222 is_click: false " \
            "unitid: 222 is_eplay: false play_time: 0 video_time: 0]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cmatch[546] not found in _realtime_ad_cmatch_whitelist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert ad_info to _realtime_ad_list, cmatch[546] ad_info[ideaid: 9333 is_click: true " \
            "unitid: 333 is_eplay: true play_time: 10 video_time: 30]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert ad_info to _realtime_ad_list, cmatch[669] ad_info[ideaid: 9444 is_click: true " \
            "unitid: 444 is_eplay: false play_time: 0 video_time: 30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert ad_info to _realtime_ad_list, cmatch[669] ad_info[ideaid: 9555 is_click: false " \
            "unitid: 555 is_eplay: true play_time: 10 video_time: 30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse_behavior_response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "send realtime_ad_list to feedproxy, size=[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add realtime_ad to feedproxy_request, cmatch[545] unitid[111] ideaid[9111] is_click[1] " \
            "is_eplay[1] play_time[10] video_time[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add realtime_ad to feedproxy_request, cmatch[669] unitid[444] ideaid[9444] is_click[1] " \
            "is_eplay[0] play_time[0] video_time[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add realtime_ad to feedproxy_request, cmatch[669] unitid[555] ideaid[9555] is_click[0] " \
            "is_eplay[1] play_time[10] video_time[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "intent_info { basic_profile { age_stage: 1 }"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = 'intent_info_binary: '
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testIntentServiceWithQueryBidword(self):
        """test IntentServiceWithEntity"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_add_intent_query_bidword":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        getui_applist_dict = GetuiApplistDict()
        getui_applist_dict.append(**{"appid": 11579007277652786164, "id": "3"})
        getui_applist_dict.append(**{"appid": 7457780299815119501, "id": "120"})
        getui_applist_dict.append(**{"appid": 5011545345930147186, "id": "370"})
        self.t.feedas.setReloadFile(GetuiApplistDict, getui_applist_dict)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "make_intent_query_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "make user intention query bidword item "\
                   "rewrite_intent[ad_intent] timestamp[10000] predict_cpm[1.000000], tag_ids[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceWithTitleBidword(self):
        """test IntentServiceWithEntity"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_add_intent_query_bidword":"1",
                    "DYNC_add_intent_title_bidword":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        getui_applist_dict = GetuiApplistDict()
        getui_applist_dict.append(**{"appid": 11579007277652786164, "id": "3"})
        getui_applist_dict.append(**{"appid": 7457780299815119501, "id": "120"})
        getui_applist_dict.append(**{"appid": 5011545345930147186, "id": "370"})
        self.t.feedas.setReloadFile(GetuiApplistDict, getui_applist_dict)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ],
                    "title_rewrite_bidword_list": [
                        {"rewrite_intent": "ad_intent_title", "timestamp": 10000, "predict_cpm": 1.0, "source": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "title_bidword, make_intent_query_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "make user intention title bidword item "\
                   "rewrite_intent[ad_intent_title] timestamp[10000] predict_cpm[1.000000], source[1] tag_ids[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testIntentServiceWithPassportPassThroughAndIdmRequest(self):
        """test testIntentServiceWithPassportPassThroughAndIdmRequest"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "general_trans_data": '{"data_type":"feedas","trans_info_list":'\
                    '[{"key":"android_id","value":"gavEoYyl2oN3u2zhNy-6fqqqB"},'\
                    '{"key":"device_id","value":"12345678901234567890123456789012"},'\
                    '{"key":"os_version","value":"6.2"},{"key":"mobile_model","value":"MHA-AL00"}]}',
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_add_intent_query_bidword":"1",
                    "DYNC_enable_unified_flow_info_and_idm_request":"1",
                    "DYNC_enable_cmatch_wbwsid_in_flow_info":"1",
                    "DYNC_enable_passport_id_pass_through":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        getui_applist_dict = GetuiApplistDict()
        getui_applist_dict.append(**{"appid": 11579007277652786164, "id": "3"})
        getui_applist_dict.append(**{"appid": 7457780299815119501, "id": "120"})
        getui_applist_dict.append(**{"appid": 5011545345930147186, "id": "370"})
        self.t.feedas.setReloadFile(GetuiApplistDict, getui_applist_dict)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "make_intent_query_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "make user intention query bidword item "\
                   "rewrite_intent[ad_intent] timestamp[10000] predict_cpm[1.000000], tag_ids[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fill wbwsid[800] in flow info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fill 1 cmatch in flow info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fill idm request succ"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'user_ids { type: ANDROID_ID id: "gavEoYyl2oN3u2zhNy-6fqqqB" }'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'user_ids { type: USERID id: "32432432" }'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceWithUnifiedFlowInfoAndIdmRequest(self):
        """test testIntentServiceWithUnifiedFlowInfoAndIdmRequest"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_add_intent_query_bidword":"1",
                    "DYNC_enable_unified_flow_info_and_idm_request":"1",
                    "DYNC_enable_cmatch_wbwsid_in_flow_info":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        getui_applist_dict = GetuiApplistDict()
        getui_applist_dict.append(**{"appid": 11579007277652786164, "id": "3"})
        getui_applist_dict.append(**{"appid": 7457780299815119501, "id": "120"})
        getui_applist_dict.append(**{"appid": 5011545345930147186, "id": "370"})
        self.t.feedas.setReloadFile(GetuiApplistDict, getui_applist_dict)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "make_intent_query_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "make user intention query bidword item "\
                   "rewrite_intent[ad_intent] timestamp[10000] predict_cpm[1.000000], tag_ids[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fill wbwsid[800] in flow info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fill 1 cmatch in flow info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fill idm request succ"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceGetuiWithIdmRequest(self):
        """test intentservice getui with idm request"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_add_intent_query_bidword":"1",
                    "DYNC_enable_unified_flow_info_and_idm_request":"1",
                    "DYNC_enable_cmatch_wbwsid_in_flow_info":"1",
                    "DYNC_enable_getui_add_idm": "1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        getui_applist_dict = GetuiApplistDict()
        getui_applist_dict.append(**{"appid": 11579007277652786164, "id": "3"})
        getui_applist_dict.append(**{"appid": 7457780299815119501, "id": "120"})
        getui_applist_dict.append(**{"appid": 5011545345930147186, "id": "370"})
        self.t.feedas.setReloadFile(GetuiApplistDict, getui_applist_dict)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "fill idm request succ"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add IMEI mapping succ"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceInvestWillRequest(self):
        """test intentservice invest will request"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:CUID"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_enable_unified_flow_info_and_idm_request":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                },
                "user_profile_response": {
                    "basic_profile": {
                        "invest_will": 10
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "make_user_profile_invest_will_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "intent start to get invest will info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get invest_will [10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse_invest_will_response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "portrait_tag: 10"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceWithGetuiActiveInfo(self):
        """test IntentServiceWithActiveInfo"""
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
                    "DYNC_add_new_intent":"1",
                    "DYNC_enable_getui_add_active_from_intent":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                         "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186],
                            "user_vec": {"val": [0.11579007277652786164, 0.7457780299815119501, 0.5011545345930147186]},
                            "items": [{"appid": 11579007277652786164, "idf": 0.5, \
				"act_days": [3, 7, 15, 30, 90], "notact_days": [3, 7, 15, 30, 90], "unknown_days": [3, 7, 15, 30, 90]},
                             {"appid": 7457780299815119501, "idf": 0.3, \
				"act_days": [1, 3, 8, 15, 60], "notact_days": [3, 7, 15, 30, 90], "unknown_days": [3, 7, 15, 30, 90]},
                             {"appid": 5011545345930147186, "idf": 0.8, \
 				"act_days": [2, 2, 2, 2, 2], "notact_days": [3, 7, 15, 30, 90], "unknown_days": [3, 7, 15, 30, 60]}]
                            }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "outer adx start to get getui info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "make_getui_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui user vector[0.115790]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui user vector[0.745778]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui user vector[0.501155]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui appid[11579007277652786164]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui app_idf[0.500000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui act_days[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui act_days[7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui act_days[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui act_days[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui act_days[90]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui notact_days[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui notact_days[7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui notact_days[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui notact_days[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui notact_days[90]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui unknown_days[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui unknown_days[7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui unknown_days[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui unknown_days[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui unknown_days[90]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui appid[7457780299815119501]"
	AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
	exp_str = "get getui app_idf[0.300000]"
	AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui appid[5011545345930147186]"
	AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
	exp_str = "get getui app_idf[0.800000]"
	AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceVideqemb(self):
        """test IntentServiceVideqemb"""
        curr_time = int(time.time()) - 20
        confdict = {
            "src_num": 1, "src_id_0": 1306, "req_num_0": 3, "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":[{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}]}]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].gid", 51)
        confdict = {
                    "DYNC_enable_videoq_title_emb": "1",
                    "DYNC_move_videofeedasq": "1",
                    "DYNC_move_feedeplayq": "1",
                    "DYNC_enable_videofeedasq_feedeplayq": "1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "realtime_ad_cmatch_whitelist", "669,687,675,689,545,719")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=videofeedasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=" \
                "videofeedasq].predict_condition", "default_no_condition")
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=videofeedasq].adv_list_name", "videoq")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=only_videofeedasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=videofeedasq_feedeplayq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=smallvideoasq_eplayq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=only_smallvideoasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "videofeedasq_srcids", "1244,1306")
        self.t.feedas.ModifyConfByCfmod("global_params", "smallvideoasq_srcids", "1306")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedeplayq_srcids", "1306")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=51].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=51].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_before_predictor].plugin_params.is_needed_eplayq", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=51].stra_desc[name=prepare].plugin_desc[plugin_name=" \
                "transfer_ratio].plugin_params.is_ctrq_as_eplayq", 0)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"ad_expose_list": [
                    {"cmatch": 719, "advs": [
                        {"ideaid": 9111, "unitid": 111, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30,
                            "show_time": curr_time, "is_ctr_eplay": True},
                        {"ideaid": 9222, "unitid": 222, "is_click": False,
                            "is_eplay": True, "play_time": 0, "video_time": 0,
                            "show_time": curr_time - 40, "is_ctr_eplay": True},
                        {"ideaid": 9223, "unitid": 333, "is_click": True,
                            "is_eplay": True, "play_time": 0, "video_time": 0,
                            "show_time": curr_time, "is_ctr_eplay": False},
                        {"ideaid": 9225, "unitid": 444, "is_click": True,
                            "is_eplay": True, "play_time": 0, "video_time": 0,
                            "show_time": 0, "is_ctr_eplay": True}
                    ], "pvs": []},
                    {"cmatch": 546, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30}
                    ], "pvs": []},
                    {"cmatch": 669, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True,
                            "is_eplay": False, "play_time": 0, "video_time": 30},
                        {"ideaid": 9555, "unitid": 555, "is_click": False,
                            "is_eplay": True, "play_time": 10, "video_time": 30}
                    ], "pvs": []}]},
                    "intent_response": {"intent_vec_list": [
                        {"src_value_int": 9111, "vector": [1.0, 1.0, 1.0, 1.0, 1.0, 1.0]},
                        {"src_value_int": 9223, "vector": [2.0, 2.0, 2.0, 2.0, 2.0, 2.0]},
                        {"src_value_int": 9225, "vector": [3.0, 3.0, 3.0, 3.0, 3.0, 3.0]},
                    ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":111, "bid":4200, "ad_type":4, "mt_id": 16518},
                  {"idea_id":666, "bid":4200, "ad_type":4, "mt_id": 123}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "parse videoq_embdict, dict nums[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse_videoq_advs success  clknum[2] eplaynum[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse videoq emb_response clknums[2] eplaynums[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "videoq user title embedding:[embedding: 2 embedding: 1 embedding: 3 embedding:"\
            " 3 embedding: 3 embedding: 3 embedding: 3 embedding: 3 embedding: 1 embedding: 1 embedding:"\
                " 1 embedding: 1 embedding: 1 embedding: 1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAsReqIntentUpgrade(self):
        """test testAsReqIntentUpgrade"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "search_id":"123456",
            "passport":32432432,
            "baidu_id":"baiduid123",
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123",
            "adx_req_trans": "{\"id\":\"567\",\"search_id\":\"0000000073bbe84b\"}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_add_intent_query_bidword":"1",
                    "DYNC_enable_unified_flow_info_and_idm_request":"1",
                    "DYNC_enable_cmatch_wbwsid_in_flow_info":"1",
                    "DYNC_enable_as_req_intent_upgrade":"1",
                    "DYNC_add_adx_trans": "1",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "src_id[1301] in as_req_intent_upgrade_srcids sid16=[0000000073bbe84b] sid=[1941694539]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "src_id[1301] in as_req_intent_upgrade_srcids, is_fetch=true"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        confdict = {
            "src_id_0":1288,
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "src_id[1288] not in as_req_intent_upgrade_srcids"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "src_id[1288] not in as_req_intent_upgrade_srcids, is_fetch=false"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceWithGetuiActiveDays(self):
        """test IntentServiceWithGetuiActiveDays"""
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
                    "DYNC_add_new_intent":"1",
                    "DYNC_enable_getui_add_active_from_intent":"1",
                    "DYNC_getui_app_info_fix":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        getui_applist_dict = GetuiApplistDict()
        getui_applist_dict.append(**{"appid": 11579007277652786164, "id": "3"})
        getui_applist_dict.append(**{"appid": 7457780299815119501, "id": "120"})
        getui_applist_dict.append(**{"appid": 5011545345930147186, "id": "370"})
        self.t.feedas.setReloadFile(GetuiApplistDict, getui_applist_dict)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                         "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186],
                            "user_vec": {"val": [0.11579007277652786164, 0.7457780299815119501, 0.5011545345930147186]},
                            "items": [{"appid": 11579007277652786164, "idf": 0.5, \
				"act_days": [0, 0, 0, 0, 0], "notact_days": [0, 0, 0, 0, 0], "unknown_days": [3, 7, 15, 30, 90]},
                             {"appid": 7457780299815119501, "idf": 0.3, \
				"act_days": [1, 3, 8, 15, 60], "notact_days": [3, 7, 15, 30, 90], "unknown_days": [3, 7, 15, 30, 90]},
                             {"appid": 5011545345930147186, "idf": 0.8, \
 				"act_days": [2, 2, 2, 2, 2], "notact_days": [3, 7, 15, 30, 90], "unknown_days": [3, 7, 15, 30, 60]}]
                            }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "outer adx start to get getui info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "make_getui_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui user vector[0.115790]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui user vector[0.745778]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui user vector[0.501155]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui appid[11579007277652786164]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui app_idf[0.500000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui act_days[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui act_days[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui act_days[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui act_days[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui act_days[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui notact_days[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui notact_days[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui notact_days[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui notact_days[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui notact_days[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui unknown_days[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui unknown_days[7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui unknown_days[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui unknown_days[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui unknown_days[90]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui appid[7457780299815119501]"
	AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
	exp_str = "get getui app_idf[0.300000]"
	AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get getui appid[5011545345930147186]"
	AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'im_res_print set gt_applist["3;0;0",'\
                  '"120;1,3,8,15,60;3,7,15,30,90","370;2,2,2,2,2;3,7,15,30,90"]'
	AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceWithRealtimeAdMonitor(self):
        """test IntentServiceWithRealtimeAdMonitor"""
        confdict = {
            "src_num": 1, "src_id_0": 1092, "req_num_0": 3, "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":[{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}]}]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "realtime_ad_cmatch_whitelist", "669,687,675,689,545,719")
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"ad_expose_list": [
                    {"cmatch": 545, "advs": [
                        {"ideaid": 9111, "unitid": 111, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30},
                        {"ideaid": 9222, "unitid": 222, "is_click": False,
                            "is_eplay": False, "play_time": 0, "video_time": 0}
                    ], "pvs": []},
                    {"cmatch": 546, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30}
                    ], "pvs": []},
                    {"cmatch": 669, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True,
                            "is_eplay": False, "play_time": 0, "video_time": 30},
                        {"ideaid": 9555, "unitid": 555, "is_click": False,
                            "is_eplay": True, "play_time": 10, "video_time": 30}
                    ], "pvs": []}]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "add realtime_ad_list_len monitor: [3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add realtime_ad_proxy_len monitor: [3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "add realtime_ad_goldengate_len monitor: [3]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceWithLongFeedInfo(self):
        """test IntentServiceWithLongFeedInfo"""
        confdict = {
            "src_num": 1,
            "src_id_0": 1306,
            "req_num_0": 1,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": '{"data_type":"feedas","trans_info_list":'\
                    '[{"key":"android_id","value":"test_android_id"},'\
                    '{"key":"device_id","value":"12345678901234567890123456789012"},'\
                    '{"key":"os_version","value":"6.2"},{"key":"mobile_model","value":"MHA-AL00"}]}',
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].gid", 51)
        confdict = {"DYNC_enable_long_wise_query": "1",
                    "DYNC_enable_long_feed_ad_eplay": "1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_kaiwu_30day_wise_query":"1",
                    "DYNC_ums_srcids":"1",
                    "DYNC_add_new_intent":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("bda_test")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "long_wise_query_limit", "5")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "realtime_query_num_limit", "2")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "long_feed_ad_eplay_limit", "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
            "src_infos[src_id=1306].src_params.long_realtime_eplay_ad_cmatch_list", "545,669")
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
            "behavior_response": {
                "ad_expose_list": [
                    {"cmatch": 545, "advs": [
                        {"ideaid": 9100, "unitid": 100, "is_click": True,
                            "is_eplay": True, "play_time": 5, "video_time": 30},
                        {"ideaid": 9111, "unitid": 111, "is_click": True,
                            "is_eplay": True, "play_time": 29, "video_time": 30},
                        {"ideaid": 9222, "unitid": 222, "is_click": False,
                            "is_eplay": True, "play_time": 0, "video_time": 0}
                    ], "pvs": []},
                    {"cmatch": 546, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True,
                            "is_eplay": True, "play_time": 9, "video_time": 30}
                    ], "pvs": []},
                    {"cmatch": 669, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True,
                            "is_eplay": False, "play_time": 29, "video_time": 30},
                        {"ideaid": 9555, "unitid": 555, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30},
                        {"ideaid": 9666, "unitid": 666, "is_click": False,
                            "is_eplay": True, "play_time": 29, "video_time": 30},
                        {"ideaid": 9777, "unitid": 777, "is_click": True,
                            "is_eplay": True, "play_time": 30, "video_time": 30}
                    ], "pvs": []}],
                    "long_wise_query_list":{
                        "query_items": [
                            {"query": "百度", "score": 111},
                            {"query": "原生", "score": 222},
                            {"query": "手百", "score": 333}
                        ]
                    },
                    "ad_eplay_list":[
                        {"unitid": 123456, "is_eplay": True, "score": 666},
                        {"unitid": 234567, "is_eplay": True, "score": 777},
                        {"unitid": 345678, "is_eplay": True, "score": 888}
                    ]
            },
            "dmp_response": {
                "user_query": [
                    { "basic": {"id": 0, "text": "仁王 枪加点", "timestamp": 1617595200} },
                    { "basic": {"id": 0, "text": "哥斯拉", "timestamp": 1618027255} },
                    { "basic": {"id": 0, "text": "钢琴 柴可夫斯基", "timestamp": 1618027200} },
                    { "basic": {"id": 0, "text": "哈尔西中将", "timestamp": 1617940800} }
                ]
            }
        }

        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "add wise_query[仁王 枪加点] timestamp[1617595200] fail for : realtime_wise_query_interval[345600]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feed_info add realtime_query[哥斯拉]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feed_info add realtime_query[钢琴 柴可夫斯基]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feed_info add long_wise_query[百度]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feed_info add long_wise_query[原生]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feed_info add long_wise_query[手百]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "realtime_eplay_ad[100] been filtered playtime[5] min_playtime[10] play_ratio[16] min_play_ratio[95]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feed_info add realtime_eplay_ad[111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "eplay ad[222] video_time is 0!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feed_info add realtime_eplay_ad[444]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "realtime_eplay_ad[555] been filtered playtime[10] " \
            "min_playtime[10] play_ratio[33] min_play_ratio[95]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feed_info add realtime_eplay_ad[666]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feed_info add realtime_eplay_ad[777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feed_info add long_feed_ad_eplay[123456]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feed_info add long_feed_ad_eplay[234567]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "long_feed_ad_eplay_list size[5] has reach limit:5."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testIntentServiceWithFcClickAd(self):
        """test IntentServiceWithFcClickAd"""
        confdict = {
            "src_num": 1,
            "src_id_0": 1306,
            "req_num_0": 1,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": '{"data_type":"feedas","trans_info_list":'\
                    '[{"key":"android_id","value":"test_android_id"},'\
                    '{"key":"device_id","value":"12345678901234567890123456789012"},'\
                    '{"key":"os_version","value":"6.2"},{"key":"mobile_model","value":"MHA-AL00"}]}',
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].gid", 51)
        confdict = {"DYNC_enable_intentservice":"1",
                    "DYNC_user_intention":"1",
                    "DYNC_enable_fc_conv_ad":"1",
                    "DYNC_enable_fc_click_ad":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info",
            "src_infos[src_id=1306].src_params.fc_click_ad_limit", 2)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
            "behavior_response": {
                "fc_click_list": [
                        {"unitid": 123456, "cmatch": 222},
                        {"unitid": 234567, "cmatch": 223},
                        {"unitid": 345678, "cmatch": 333}
                ]
            }
        }

        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "fc_click_ad_list add unitid[234567]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fc_click_ad_list add unitid[123456]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fc_click_ad_list add unitid[345678]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "as_general_trans_info set fc_click_ad 234567 succ"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "as_general_trans_info set fc_click_ad 123456 succ"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceWithFcConvAd(self):
        """test IntentServiceWithFcConvAd"""
        confdict = {
            "src_num": 1,
            "src_id_0": 1306,
            "req_num_0": 1,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": '{"data_type":"feedas","trans_info_list":'\
                    '[{"key":"android_id","value":"test_android_id"},'\
                    '{"key":"device_id","value":"12345678901234567890123456789012"},'\
                    '{"key":"os_version","value":"6.2"},{"key":"mobile_model","value":"MHA-AL00"}]}',
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].gid", 51)
        confdict = {"DYNC_enable_intentservice":"1",
                    "DYNC_user_intention":"1",
                    "DYNC_enable_fc_conv_ad":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info",
            "src_infos[src_id=1306].src_params.fc_conv_ad_limit", 2)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
            "behavior_response": {
                "fc_conv_list": [
                    {"product": 1, "type": 1, "userid": 123456, "planid": 123456, "unitid": 123456,
                    "cmatch": 222, "ideaid": 123456, "winfoid": 123456, "query": '123456',
                    "bidword": '123456', "timestamp": 123456789},
                    {"product": 1, "type": 1, "userid": 123456, "planid": 123456, "unitid": 34567,
                    "cmatch": 223, "ideaid": 123456, "winfoid": 123456, "query": '123456',
                    "bidword": '123456', "timestamp": 123456789},
                    {"product": 1, "type": 1, "userid": 123456, "planid": 123456, "unitid": 67890,
                    "cmatch": 222, "ideaid": 123456, "winfoid": 123456, "query": '123456',
                    "bidword": '123456', "timestamp": 123456789},
                ]
            }
        }

        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "fc_conv_ad_list add unitid[123456]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fc_conv_ad_list add unitid[34567]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fc_conv_ad_list add unitid[67890]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "as_general_trans_info set fc_conv_ad 123456 succ"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "as_general_trans_info set fc_conv_ad 34567 succ"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceAgileCardInfo(self):
        """
        testIntentServiceAgileCardInfo
        author: pengpeiyan
        src: framework/src/intentservice_process_module.cpp::parse_agile_card_feedback
        proto: baidu/im-goldengate/intentservice-interface/blob/stable:proto/intent_service.proto::IntentAllResponse
               baidu/im-goldengate/intentservice-interface/blob/stable:proto/behavior_response.proto::BehaviorResponse
        """

        confdict = {
                    "DYNC_agile_feedback_control": "1",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "behavior_response": {
                    "ad_agilecard_feedback_list": {
                        "adv_list": [
                            {"log_type": 103, "cmatch": 545, "plan_id": 111, "unit_id": 222,
                                "idea_id": 333, "user_id": 444, "timestamp": 555,
                                "feedback_type": "aaa", "abandon_reason": "bbb"
                            },
                            {"log_type": 808, "cmatch": 545, "plan_id": 100, "unit_id": 200,
                                "idea_id": 300, "user_id": 400, "timestamp": 500,
                                "feedback_type": "xxx", "abandon_reason": "yyy"
                            },
                            {"log_type": 809, "cmatch": 545, "plan_id": 123, "unit_id": 234,
                                "idea_id": 345, "user_id": 456, "timestamp": 567,
                                "feedback_type": "abc", "abandon_reason": "cba"
                            }
                        ]
                    }
                },
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "get agile_card_list from intentservice"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "agile log_type cmatch plan_id unit_id idea_id user_id: [103|545|111|222|333|444]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "agile adv has timestamp [555]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceJfSmallExpose(self):
        """
        test IntentService Jf Small expose handle
        author: pengpeiyan@baidu.com
        func: framework/src/intentservice_process_module.cpp:parse_ad_jianfang_behavior_use_entity
        """
        # req info
        confdict = {
            "src_num": 1, "src_id_0": 1092, "req_num_0": 3, "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":[{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}]}]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # switch.conf
        confdict = {"DYNC_enable_intentservice_realtime_ad":"1",
                    "DYNC_enable_intentservice_jianfang":"1",
                    "DYNC_dynamic_jianfang_entity_control":"1",
                    "DYNC_dynamic_jianfang_entity_control_notice":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("bda_test")
        # global_params.conf
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "realtime_ad_cmatch_whitelist", "669,687,675,689,545,719")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_jianfang_expo_srcids", "1092,1249,1250,1251,1526,1301")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "jianfang_cmatch_whitelist", "669,687,675,689,545,719")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "dynamic_jf_seconds_delta", "43200")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "dynamic_jf_entity_show_thr", "1")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "dynamic_jf_entity_percent_thr", "0.4")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "dynamic_jf_meg_trade_list", "200101,200111")
        # response from intentservice
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"ad_expose_list": [
                    {"cmatch": 545, "advs": [
                        {"ideaid": 9111, "unitid": 111, "userid":1234, "is_click": True, "eshow_time":1640140000,
                            "is_eplay": True, "is_small_expose":True, "play_time": 10, "video_time": 30,
                            "entity":"Apple", "trade2":200101},
                        {"ideaid": 9222, "unitid": 222, "userid":2345, "is_click": False, "eshow_time":1640120000,
                            "is_eplay": False, "is_small_expose":True, "play_time": 0, "video_time": 0,
                            "entity":"Google", "trade2":200102}
                        ], "pvs": []},
                    {"cmatch": 546, "advs": [
                        {"ideaid": 9333, "unitid": 333, "userid":1111, "is_click": True, "eshow_time":30,
                            "is_eplay": True, "is_small_expose":True, "play_time": 10, "video_time": 30,
                            "entity":"Microsoft", "trade2":200201}
                        ], "pvs": []},
                    {"cmatch": 666, "advs": [
                        {"ideaid": 9444, "unitid": 444, "userid":2222, "is_click": True, "eshow_time":40,
                            "is_eplay": False, "is_small_expose":True, "play_time": 0, "video_time": 30},
                        {"ideaid": 9555, "unitid": 555, "userid":3333, "is_click": False, "eshow_time":50,
                            "is_eplay": True, "is_small_expose":False, "play_time": 10, "video_time": 30}
                        ], "pvs": []
                    }
                ]
            }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        # start
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "get_jf_global_parameter [43200|1|0.40|200101,200111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "jf_cur_time ad_expose_info [1640141000|2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "jf_adv_check_state [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "jf_adv_check_info [1|1|1640140000|200101|Apple]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "jf_adv_check_info [1|0|1640120000|200102|Google]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "jf_entity_check_state [1|Apple|1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "jf_entity_filt_info [7813868777962995813]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str_notice = "jfe=(2|1|1)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str_notice))

    def testBesRtprofileExpand(self):
        """test testBesRtprofileExpand """
        confdict = {
           "DYNC_enable_uc2intentserivce": "1",
           "DYNC_enable_freq_sess_intentserivce": "1",
           "DYNC_enable_show_sess_intentserivce":"1",
           "DYNC_enable_agg_sess_intentserivce":"1",
           "DYNC_enable_entity_intentserivce":"1",
           "DYNC_enable_bes_tag_intentserivce":"1",
           "DYNC_jump_usercenter":"1",
           "DYNC_enable_add_bes_realtime_total_info_expand_to_asp_log":"1",
           "DYNC_enable_add_bes_realtime_total_info_expand_max_length":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1092].product_type",
                "5")
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
                        "wbwsver:IE_explorer;wosver:windows;wbwsid:800;"
                        "wpt:2;cuid:CDD45B163D32D97FB59F48B9B9819E8565CD828B1FCIHJGCNKR"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"ad_expose_list": [
                    {"cmatch": 672, "advs": [
                        {"ideaid": 9111, "unitid": 111, "is_click": True, "tu": "089",
                            "mt_id": [12, 224], "is_expose": True, "userid": 23444, "app_sid":"fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 9222, "unitid": 222, "is_click": False, "tu": "089",
                            "mt_id": [12, 223], "is_expose": True, "userid": 23444, "app_sid": "fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 9223, "unitid": 333, "is_click": False, "tu": "090", # tu over max_num
                            "mt_id": [12, 223], "is_expose": True, "userid": 2323344, "app_sid": "fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 9224, "unitid": 444, "is_click": False, "tu": "090",
                            "mt_id": [12, 223], "is_expose": True, "userid": 2323344, "app_sid": "fc9d1511",#userid not satisfiy eshownum
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 9225, "unitid": 444, "is_click": False, "tu": "090",
                            "mt_id": [12, 224], "is_expose": True, "userid": 23444, "app_sid": "fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 9226, "unitid": 444, "is_click": False, "tu": "090",
                            "mt_id": [12, 225], "is_expose": True, "userid": 23444, "app_sid": "fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 9227, "unitid": 444, "is_click": False, "tu": "088",
                            "mt_id": [12, 226], "is_expose": True, "userid": 23444, "app_sid": "fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832}
                    ], "pvs": []},
                    {"cmatch": 713, "advs": [
                        {"ideaid": 8111, "unitid": 111, "is_click": False, "tu": "090",
                            "mt_id": [12, 223], "is_expose": True, "userid": 33444, "app_sid": "fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 8222, "unitid": 222, "is_click": False, "tu": "088",
                            "mt_id": [12, 223], "is_expose": True, "userid": 33222, "app_sid": "fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 8223, "unitid": 333, "is_click": True, "tu": "088",
                            "mt_id": [12, 224], "is_expose": True, "userid": 23444, "app_sid": "fc9d1511",
                            "title_sign": 521209556008416130, "brand_sign": 140446667327832},#title over max_length
                        {"ideaid": 8225, "unitid": 444, "is_click": False, "tu": "088",
                            "mt_id": [12, 223], "is_expose": True, "userid": 23444, "app_sid": "fc9d1511",
                            "title_sign": 521209556008416130, "brand_sign": 140446667327832},
                    ], "pvs": []},
                    {"cmatch": 546, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30}
                    ], "pvs": []},
                    {"cmatch": 669, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True,
                            "is_eplay": False, "play_time": 0, "video_time": 30,
                            "is_expose": True},
                        {"ideaid": 9555, "unitid": 555, "is_click": False,
                            "is_eplay": True, "play_time": 10, "video_time": 0,
                            "is_expose": True},
                        {"ideaid": 9555, "unitid": 555, "is_click": True,
                            "is_eplay": True, "play_time": 1, "video_time": 10,
                            "is_expose": True}
                    ], "pvs": []}]},
                    "intent_response": {"intent_vec_list": [
                        {"src_value_int": 9111, "vector": [1.0, 1.0, 1.0, 1.0, 1.0, 1.0]},
                        {"src_value_int": 9223, "vector": [2.0, 2.0, 2.0, 2.0, 2.0, 2.0]},
                        {"src_value_int": 9225, "vector": [3.0, 3.0, 3.0, 3.0, 3.0, 3.0]},
                    ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "cmatch[546] not in parse_bes_agg_info_cmatchs"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur_total_length:[23], cur_item_length:[22], over max_length[30], break"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



    def testIntentServiceWithTitleSearchkeyword(self):
        """test IntentServiceWithEntity"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_lite_module_parallel":"1",
                    "DYNC_add_intent_query_bidword":"1",
                    "DYNC_move_search_keyword_to_as":"1",
                    "DYNC_new_branch_info": "1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        getui_applist_dict = GetuiApplistDict()
        getui_applist_dict.append(**{"appid": 11579007277652786164, "id": "3"})
        getui_applist_dict.append(**{"appid": 7457780299815119501, "id": "120"})
        getui_applist_dict.append(**{"appid": 5011545345930147186, "id": "370"})
        self.t.feedas.setReloadFile(GetuiApplistDict, getui_applist_dict)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent1", "timestamp": 1635060569, "predict_cpm": 1.0},
                        {"rewrite_intent": "ad_intent2", "timestamp": 1635060560, "predict_cpm": 1.0},
                        {"rewrite_intent": "ad_intent3", "timestamp": 1634542169, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        cur_time = time.mktime(datetime.datetime.now().timetuple())
        one_week = 24 * 3600 * 7

        count = 0

        exp_str = "outer intent query bidword"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
#        exp_str = "make user intention query bidword item "\
#                   "rewrite_intent[ad_intent] timestamp[10000] predict_cpm[1.000000], tag_ids[0]"
#        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        if cur_time - 1635060569 < one_week:
            exp_str = "bidword [ad_intent1] is added into searchkeyword, timestamp [1635060569]"
            count += 1
        else:
            exp_str = "bidword [ad_intent1] is not added into searchkeyword, timestamp [1635060569]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        if cur_time - 1635060560 < one_week:
            exp_str = "bidword [ad_intent2] is added into searchkeyword, timestamp [1635060560]"
            count += 1
        else:
            exp_str = "bidword [ad_intent2] is not added into searchkeyword, timestamp [1635060560]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        if cur_time - 1634542169 < one_week:
            exp_str = "bidword [ad_intent3] is added into searchkeyword, timestamp [1634542169]"
            count += 1
        else:
            exp_str = "bidword [ad_intent3] is not added into searchkeyword, timestamp [1634542169]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str= "length of searchkeyword [%d]" % count
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str= "length of searchkeyword is [%d]" % count
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentservice_splayprofile(self):
        """testIntentservice_splayprofile"""
        curr_time = int(time.time()) - 20
        confdict = {
            "src_num": 1, "src_id_0": 1244, "req_num_0": 3, "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":[{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}]}]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].gid", 33)
        confdict = {"DYNC_enable_intentservice_realtime_ad": "1",
                    "DYNC_enable_uc2intentserivce": "1",
                    "DYNC_enable_freq_sess_intentserivce": "1",
                    "DYNC_enable_show_sess_intentserivce":"1",
                    "DYNC_enable_agg_sess_intentserivce":"1",
                    "DYNC_enable_entity_intentserivce":"1",
                    "DYNC_jump_usercenter":"1",
                    "DYNC_add_interest_meg_trade_to_session":"1",
                    "DYNC_uc_agg_session_info": "1",
                    "DYNC_enable_video_agg_session_feas": "1",
                    "DYNC_enable_splay_profile": "1",
                    "DYNC_use_user_trade_precise": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1306].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "usercenter_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "realtime_ad_cmatch_whitelist", "669,687,675,689,545,719")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=videofeedasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "videofeedasq_srcids", "1244,1306")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=33].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=33].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_user_trade_new].alive", 1)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"ad_expose_list": [
                    {"cmatch": 719, "advs": [
                        {"ideaid": 9111, "unitid": 111, "brand_sign": 2331,
                            "is_eplay": True, "play_time": 10, "video_time": 30,
                            "eshow_time": curr_time - 1, "mt_id": [12, 223],
                            "mt_id": [122, 223], "is_expose": True, "userid": 123},
                        {"ideaid": 9222, "unitid": 222, "brand_sign": 2331,
                            "is_eplay": True, "play_time": 0, "video_time": 100,
                            "eshow_time": curr_time - 106, "mt_id": [12, 2232],
                            "is_expose": True, "userid": 456},
                        {"ideaid": 9223, "unitid": 333, "brand_sign": 2332,
                            "is_eplay": True, "play_time": 10, "video_time": 30,
                            "eshow_time": curr_time - 1800, "mt_id": [12, 223],
                            "is_expose": True, "userid": 123},
                        {"ideaid": 9225, "userid": 123, "brand_sign": 2332,
                            "is_eplay": True, "play_time": 2, "video_time": 9,
                            "eshow_time": 0, "mt_id": [121, 3223],
                            "is_expose": True}
                    ], "pvs": []},
                    {"cmatch": 546, "advs": [
                        {"ideaid": 9333, "unitid": 333, "brand_sign": 2331,
                            "is_eplay": True, "play_time": 10, "video_time": 30}
                    ], "pvs": []},
                    {"cmatch": 669, "advs": [
                        {"ideaid": 9444, "userid": 123, "brand_sign": 23311,
                            "mt_id": [121, 223], "play_time": 0, "video_time": 30,
                            "is_expose": True, "eshow_time": curr_time - 3600},
                        {"ideaid": 9555, "userid": 456, "brand_sign": 23312,
                            "mt_id": [12, 223], "play_time": 10, "video_time": 0,
                            "is_expose": True, "eshow_time": curr_time - 28700},
                        {"ideaid": 9555, "userid": 123, "brand_sign": 23311,
                            "mt_id": [12, 2223], "play_time": 1, "video_time": 10,
                            "is_expose": True, "eshow_time": curr_time - 14400}
                    ], "pvs": []}]},
                    "intent_response": {"intent_vec_list": [
                        {"src_value_int": 9111, "vector": [1.0, 1.0, 1.0, 1.0, 1.0, 1.0]},
                        {"src_value_int": 9223, "vector": [2.0, 2.0, 2.0, 2.0, 2.0, 2.0]},
                        {"src_value_int": 9225, "vector": [3.0, 3.0, 3.0, 3.0, 3.0, 3.0]},
                    ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":111, "bid":4200, "ad_type":4, "mt_id": 16518,
                    "user_id":123, "brand_sign": 2331},
                  {"idea_id":666, "bid":4200, "ad_type":4, "mt_id": 123,
                    "user_id":456, "brand_sign": 2332}]
        feedbsdata.setAd(len(update), update)
        # set meg_user_trade dict stub
        user_trade_dict = UserTradeMegNew()
        user_trade_dict.append(**{"user_id": 123, "trade1": 116, "trade2": 11026, "trade3": "[\t110203\t]"})
        user_trade_dict.append(**{"user_id": 456, "trade1": 226, "trade2": 22026, "trade3": "[\t220203\t]"})
        user_trade_dict.append(**{"user_id": 33, "trade1": 336, "trade2": 33026, "trade3": "[\t330203\t]"})
        self.t.feedas.setReloadFile(UserTradeMegNew, user_trade_dict)

        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "parse splay profile, adv nums[6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get splay_mt_id_profile_8hour[12:3-2,223:3-1,121:1-1,2223:1-1,2232:1-1,122:1-0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get splay_trade2_profile_8hour[11026:4-2,22026:1-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get splay_total_profile_8hour[5-3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get splay_bucket_nums[1_2,2_1,3_0,4_0,5_2,6_0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_brand_playtime_list[1_10,2_0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_brand_playtime_list[1_10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceBesTimegapProfileRequest(self):
        """test intentservice invest will request"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"123460000010429\"},"
                "{\"key\":\"imei\",\"value\":\"863955041439796\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}"
                    "]}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"
            }

        self.t.feedas.setConfsValue("imas_tester", **confdict)


        confdict = {
                    "DYNC_enable_unified_flow_info_and_idm_request":"1",
                    "DYNC_enable_bes_roiq_short_click_cv_session":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                },
                "user_profile_response": {
                    "bes_clk_cvt_profile": {
                        "userid_timegap_profile_week": "1:1:1:0",
                        "planid_timegap_profile_week": "1:1:1:0",
                        "unitid_timegap_profile_week": "1:1:1:0",
                        "ideaid_timegap_profile_week": "1:1:1:0",
                        "mtid_timegap_profile_week": "1:1:1:0",
                        "brand_timegap_profile_week": "1:1:1:0",
                        "subject_timegap_profile_week": "1:1:1:0",
                        "megtrade_timegap_profile_week": "1:1:1:0",
                        "cmatch_rank_timegap_profile_week": "1:1:1:0",
                        "tu_timegap_profile_week": "1:1:1:0",
                        "transtype_timegap_profile_week": "1:1:1:0",
                        "deviceidpv_timegap_profile_week": "1:1:1:0"
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "make_bes_user_profile_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = " intent start to get user_profile_response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_userid_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_planid_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_unitid_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_ideaid_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_mtid_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_brand_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_subject_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_megtrade_timegap_clk_conv_profile_week[1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_cmatch_rank_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_tu_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_transtype_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_deviceidpv_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_session set asplog: bes_cmatch_rank_timegap_clk_conv_profile_week[1:1:1:0]"


    def testIntentServiceBesDeepSessionRequest(self):
        """test intentservice invest will request"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"123460000010429\"},"
                "{\"key\":\"imei\",\"value\":\"863955041439796\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}"
                    "]}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"
            }

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1249,1288,1301")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=process_xbox_before_predictor]"
                ".alive", 1)   
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=data_prepare]"
                    ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        # self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
        #         "gid_conf[gid=1].stra_desc[name=smart_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=smart_bid].plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)

        # self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
        #         "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        # self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
        #         "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        # self.t.feedas.InsertConfByCfmod("src_info",
        #         "src_infos[src_id=1378].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "bes_appstore_search_query_limit", "10")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_short", "7")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_long", "30")

        confdict = {
                    "DYNC_enable_unified_flow_info_and_idm_request":"1",
                    "DYNC_enable_bes_roiq_short_click_cv_session":"1",
                    "DYNC_enable_bes_deep_cv_session":"1",
                    "DYNC_enable_bes_deep_cv_session_asplog":"1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_enable_lite_intentservice": "1",
                    "DYNC_ocpc_first_level_request_feedroiq": "1",
                    "DYNC_add_bes_related_field":"1",
                    "DYNC_enable_parse_bes_appstore_search_query":"1",
                    "DYNC_enable_parse_bes_appstore_search_query_lite_intent":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "behavior_response": {
                "bes_appstore_search_query_list_30day": [
                        {"title": "bes_title1", "search_time":1671946014, "userid": 111, "query":"1"}, # > 30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"测试"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title4", "search_time":1673242014, "userid": 111, "query":"4"},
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
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                },
                "user_profile_response": {
                    "bes_clk_cvt_profile": {
                        "userid_timegap_profile_week": "1:1:1:0",
                        "planid_timegap_profile_week": "1:1:1:0",
                        "unitid_timegap_profile_week": "1:1:1:0",
                        "ideaid_timegap_profile_week": "1:1:1:0",
                        "mtid_timegap_profile_week": "1:1:1:0",
                        "brand_timegap_profile_week": "1:1:1:0",
                        "subject_timegap_profile_week": "1:1:1:0",
                        "megtrade_timegap_profile_week": "1:1:1:0",
                        "cmatch_rank_timegap_profile_week": "1:1:1:0",
                        "tu_timegap_profile_week": "1:1:1:0",
                        "transtype_timegap_profile_week": "1:1:1:0",
                        "deviceidpv_timegap_profile_week": "1:1:1:0"
                    },
                    "bes_clk_deepcvt_session": {
                        "subject_deep_session": "428411208\001428411208",
                        "brand_deep_session": "七猫小说\001快手极速版",
                        "userid_deep_session": "31136466\00131136466\00131136466",
                        "unitid_deep_session": "7445290936\0017488689178\0017036299455\0017031269025",
                        "ideaid_deep_session": "493344260915\001498669428941",
                        "feed_ori_mtid_deep_session": "16538\00116542",
                        "transtype_deep_session": "20\00120\00120",
                        "cmatch_deep_session": "672\001672",
                        "charge_name_deep_session": "b9de3992_cpr",
                        "media_category_deep_session": "3\00110\0012",
                        "wnettype_deep_session": "1\0012",
                        "ad_app_id_deep_session": "2992358003567352643\0012992358003567352643"
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "make_bes_user_profile_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = " intent start to get user_profile_response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_userid_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_planid_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_unitid_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_ideaid_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_mtid_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_brand_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_subject_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_megtrade_timegap_clk_conv_profile_week[1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_cmatch_rank_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_tu_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_transtype_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_deviceidpv_timegap_clk_conv_profile_week [1:1:1:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #parse deep_session response
        exp_str = "intent start to get user_bes_deep_session_response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_subject_deep_session [428411208\001428411208]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_brand_deep_session [七猫小说\001快手极速版]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_userid_deep_session [31136466\00131136466\00131136466]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_unitid_deep_session [7445290936\0017488689178\0017036299455\0017031269025]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_ideaid_deep_session [493344260915\001498669428941]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_feed_ori_mtid_deep_session [16538\00116542]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_transtype_deep_session [20\00120\00120]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_cmatch_deep_session [672\001672]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_charge_name_deep_session [b9de3992_cpr]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_app_sid_deep_session"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_tu_deep_session"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_media_category_deep_session [3\00110\0012]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_wnettype_deep_session [1\0012]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_ad_app_id_deep_session [2992358003567352643\0012992358003567352643]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # get_schema
        exp_str = "get_schema_bes_subject_deep_session [428411208\001428411208]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_schema_bes_brand_deep_session [七猫小说\001快手极速版]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_schema_bes_userid_deep_session [31136466\00131136466\00131136466]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_schema_bes_unitid_deep_session [7445290936\0017488689178\0017036299455\0017031269025]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_schema_bes_ideaid_deep_session [493344260915\001498669428941]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_schema_bes_feed_ori_mtid_deep_session [16538\00116542]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_schema_bes_transtype_deep_session [20\00120\00120]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_schema_bes_cmatch_deep_session [672\001672]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_schema_bes_charge_name_deep_session [b9de3992_cpr]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_schema_bes_app_sid_deep_session [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_schema_bes_tu_deep_session [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_schema_bes_media_category_deep_session [3\00110\0012]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_schema_bes_wnettype_deep_session [1\0012]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_schema_bes_ad_app_id_deep_session [2992358003567352643\0012992358003567352643]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testIntentServiceBesDeepLongSessionRequest(self):
        """test intentservice invest will request"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"123460000010429\"},"
                "{\"key\":\"imei\",\"value\":\"863955041439796\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}"
                    "]}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"
            }

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1249,1288,1301")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=process_xbox_before_predictor]"
                ".alive", 1)   
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=data_prepare]"
                    ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=smart_bid].plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)

        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "bes_appstore_search_query_limit", "10")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_short", "7")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_long", "30")

        confdict = {
                    "DYNC_enable_unified_flow_info_and_idm_request":"1",
                    "DYNC_enable_bes_roiq_short_click_cv_session":"1",
                    "DYNC_enable_bes_deep_cv_session":"1",
                    "DYNC_enable_bes_deep_cv_session_asplog":"1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_enable_lite_intentservice": "1",
                    "DYNC_ocpc_first_level_request_feedroiq": "1",
                    "DYNC_add_bes_related_field":"1",
                    "DYNC_enable_parse_bes_appstore_search_query":"1",
                    "DYNC_enable_parse_bes_appstore_search_query_lite_intent":"1",
                    "DYNC_enable_compute_bes_deep_long_cvt":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "behavior_response": {
                "bes_appstore_search_query_list_30day": [
                        {"title": "bes_title1", "search_time":1671946014, "userid": 111, "query":"1"}, # > 30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"测试"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                        {"title": "bes_title4", "search_time":1673242014, "userid": 111, "query":"4"},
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
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                },
                "user_profile_response": {
                    "bes_clk_cvt_profile": {
                        "userid_timegap_profile_week": "1:1:1:0",
                        "planid_timegap_profile_week": "1:1:1:0",
                        "unitid_timegap_profile_week": "1:1:1:0",
                        "ideaid_timegap_profile_week": "1:1:1:0",
                        "mtid_timegap_profile_week": "1:1:1:0",
                        "brand_timegap_profile_week": "1:1:1:0",
                        "subject_timegap_profile_week": "1:1:1:0",
                        "megtrade_timegap_profile_week": "1:1:1:0",
                        "cmatch_rank_timegap_profile_week": "1:1:1:0",
                        "tu_timegap_profile_week": "1:1:1:0",
                        "transtype_timegap_profile_week": "1:1:1:0",
                        "deviceidpv_timegap_profile_week": "1:1:1:0"
                    },
                    "bes_clk_deepcvt_session": {
                        "subject_deep_session": "428411208\001428411208",
                        "brand_deep_session": "七猫小说\001快手极速版",
                        "userid_deep_session": "31136466\00131136466\00131136466",
                        "unitid_deep_session": "7445290936\0017488689178\0017036299455\0017031269025",
                        "ideaid_deep_session": "493344260915\001498669428941",
                        "feed_ori_mtid_deep_session": "16538\00116542",
                        "transtype_deep_session": "20\00120\00120",
                        "cmatch_deep_session": "672\001672",
                        "charge_name_deep_session": "b9de3992_cpr",
                        "media_category_deep_session": "3\00110\0012",
                        "wnettype_deep_session": "1\0012",
                        "ad_app_id_deep_session": "2992358003567352643\0012992358003567352643"
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        # get_schema
        exp_str = "get_schema_bes_app_sid_deep_session [-]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "enable long-time-window deepsession, get_schema_bes_app_sid_deep_session [-\002-\002-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_schema_bes_tu_deep_session [-]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "enable long-time-window deepsession, get_schema_bes_tu_deep_session [-\002-\002-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testIntentServiceWithVcRealtimeAd(self):
        """test IntentServiceWithRealtimeAd"""
        confdict = {
            "src_num": 1, "src_id_0": 1308, "req_num_0": 3, "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":[{\"key\":\"tu\",\"value\":\"tu1\"},"
                "{\"key\":\"app_sid\",\"value\":\"appsid1\"}]}]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
                "DYNC_enable_intentservice_realtime_vc_ad": "1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params",
                "intentservice_realtime_ad_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
                "realtime_ad_cmatch_whitelist", "669,687,675,689,545,719")
        self.t.feedas.ModifyConfByCfmod("global_params",
                "intentservice_realtime_ad_vc_srcids", "1308,1893,2121")
        self.t.feedas.ModifyConfByCfmod("global_params",
                "realtime_ad_vc_cmatch_whitelist", "545,1230,720")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1308].intentservice_id", "3")
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"ad_expose_list": [{"cmatch": 545, "advs": [
                {"ideaid": 9111, "unitid": 111, "is_click": True,
                    "is_eplay": True, "play_time": 10, "video_time": 30},
                {"ideaid": 9222, "unitid": 222, "is_click": False,
                    "is_eplay": False, "play_time": 0, "video_time": 0}
                ], "pvs": []}, {"cmatch": 546, "advs": [{"ideaid": 9333, "unitid": 333, "is_click": True,
                    "is_eplay": True, "play_time": 10, "video_time": 30}
                ], "pvs": []},
                {"cmatch": 1230, "advs": [{"ideaid": 9444, "unitid": 444, "is_click": True,
                    "is_eplay": False, "play_time": 0, "video_time": 30},
                {"ideaid": 9555, "unitid": 555, "is_click": False,
                    "is_eplay": True, "play_time": 10, "video_time": 30}
                ], "pvs": []}]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[ignore_dmp] intentservice is go on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "src_id[1308] in intentservice_realtime_ad_srcids"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "behavior_request { request_behavior_types: FEED_AD_CLICK "
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_click_cmatch_whitelist: 545"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "make_behavior_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "insert ad_info to _realtime_ad_list, cmatch[545] ad_info[ideaid: 9111 is_click: true " \
            "unitid: 111 is_eplay: true play_time: 10 video_time: 30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert ad_info to _realtime_ad_list, cmatch[545] ad_info[ideaid: 9222 is_click: false " \
            "unitid: 222 is_eplay: false play_time: 0 video_time: 0]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cmatch[546] not found in _realtime_ad_cmatch_whitelist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert ad_info to _realtime_ad_list, cmatch[546] ad_info[ideaid: 9333 is_click: true " \
            "unitid: 333 is_eplay: true play_time: 10 video_time: 30]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert ad_info to _realtime_ad_list, cmatch[1230] ad_info[ideaid: 9444 is_click: true " \
            "unitid: 444 is_eplay: false play_time: 0 video_time: 30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert ad_info to _realtime_ad_list, cmatch[1230] ad_info[ideaid: 9555 is_click: false " \
            "unitid: 555 is_eplay: true play_time: 10 video_time: 30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse_behavior_response"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "send realtime_ad_list to goldengate, size=[3]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "add realtime_ad to goldengate_request, cmatch[545] unitid[111] ideaid[9111] is_click[1] " \
        #     "is_eplay[1] play_time[10] video_time[30]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "add realtime_ad to goldengate_request, cmatch[1230] unitid[444] ideaid[9444] is_click[1] " \
        #     "is_eplay[0] play_time[0] video_time[30]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "add realtime_ad to goldengate_request, cmatch[1230] unitid[555] ideaid[9555] is_click[0] " \
        #     "is_eplay[1] play_time[10] video_time[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "send realtime_ad_list to feedproxy, size=[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add realtime_ad to feedproxy_request, cmatch[545] unitid[111] ideaid[9111] is_click[1] " \
            "is_eplay[1] play_time[10] video_time[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add realtime_ad to feedproxy_request, cmatch[1230] unitid[444] ideaid[9444] is_click[1] " \
            "is_eplay[0] play_time[0] video_time[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add realtime_ad to feedproxy_request, cmatch[1230] unitid[555] ideaid[9555] is_click[0] " \
            "is_eplay[1] play_time[10] video_time[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testBesWiseQuery(self):
        """test IntentServiceWiseQueryAndFeedAsInfo"""
        confdict = {
            "src_num": 1,
            "src_id_0": 1251,
            "req_num_0": 1,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": '{"data_type":"feedas","trans_info_list":'\
                    '[{"key":"android_id","value":"test_android_id"},'\
                    '{"key":"device_id","value":"12345678901234567890123456789012"},'\
                    '{"key":"os_version","value":"6.2"},{"key":"mobile_model","value":"MHA-AL00"}]}',
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
                    "DYNC_enable_long_feed_ad_eplay": "1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_kaiwu_30day_wise_query":"1",
                    "DYNC_ums_srcids":"1",
                    "DYNC_add_new_intent":"1",
            	    "DYNC_user_search_info": "1",
            	    "DYNC_enable_bes_wise_query_list": "1",
	                "DYNC_enable_parse_fc_query": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("bda_test")
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
            "behavior_response": {
                "ad_expose_list": [
                    {"cmatch": 545, "advs": [
                        {"ideaid": 9100, "unitid": 100, "is_click": True,
                            "is_eplay": True, "play_time": 5, "video_time": 30},
                        {"ideaid": 9111, "unitid": 111, "is_click": True,
                            "is_eplay": True, "play_time": 29, "video_time": 30},
                        {"ideaid": 9222, "unitid": 222, "is_click": False,
                            "is_eplay": True, "play_time": 0, "video_time": 0}
                    ], "pvs": []},
                    {"cmatch": 672, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True,
                            "is_eplay": True, "play_time": 9, "video_time": 30}
                    ], "pvs": []},
                    {"cmatch": 713, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True,
                            "is_eplay": False, "play_time": 29, "video_time": 30},
                        {"ideaid": 9555, "unitid": 555, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30},
                        {"ideaid": 9666, "unitid": 666, "is_click": False,
                            "is_eplay": True, "play_time": 29, "video_time": 30},
                        {"ideaid": 9777, "unitid": 777, "is_click": True,
                            "is_eplay": True, "play_time": 30, "video_time": 30}
                    ], "pvs": []}],
                    "long_wise_query_list":{
                        "query_items": [
                            {"query": "百度", "score": 111},
                            {"query": "原生", "score": 222},
                            {"query": "手百", "score": 333}
                        ]
                    },
                    "wise_query_list": {
                        "query_items": [
                            {"query": "wise_query1", "timestamp":1642418472, "score": 111},
                            {"query": "wise_query2", "timestamp":1642411472, "score": 111},
                            {"query": "wise_query3", "timestamp":1639740071, "score": 111},
                            {"query": "wise_query1", "timestamp":1642411472, "score": 111},
                        ]
                    },
                    "ad_eplay_list": [
                        {"unitid": 123456, "is_eplay": True, "score": 666},
                        {"unitid": 234567, "is_eplay": True, "score": 777},
                        {"unitid": 345678, "is_eplay": True, "score": 888}
                    ],
                    "conversion_list": [
                        {"product": 2, "type": 1, "userid": 222222, "planid": 222222,
                            "unitid": 222222, "ideaid": 222222, "winfoid": 222222, "query": "222222",
                            "bidword": "222222", "timestamp": 222222, "cmatch": 672},
                        {"product": 2, "type": 1, "userid": 999999, "planid": 222222,
                            "unitid": 222222, "ideaid": 222222, "winfoid": 222222, "query": "222222",
                            "bidword": "222222", "timestamp": 222222, "cmatch": 672},
                        {"product": 2, "type": 1, "userid": 333333, "planid": 333333,
                            "unitid": 333333, "ideaid": 333333, "winfoid": 333333, "query": "333333",
                            "bidword": "333333", "timestamp": 333333, "cmatch": 545},
                        {"product": 2, "type": 1, "userid": 444444, "planid": 444444,
                            "unitid": 444444, "ideaid": 444444, "winfoid": 444444, "query": "444444",
                            "bidword": "444444", "timestamp": 444444, "cmatch": 713}
                    ]
            },
            "dmp_response": {
                "user_query": [
                    { "basic": {"id": 0, "text": "仁王 枪加点", "timestamp": 1617595200} },
                    { "basic": {"id": 0, "text": "哥斯拉", "timestamp": 1618027255} },
                    { "basic": {"id": 0, "text": "钢琴 柴可夫斯基", "timestamp": 1618027200} },
                    { "basic": {"id": 0, "text": "哈尔西中将", "timestamp": 1617940800} }
                ]
            }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1251].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306")
        self.t.feedas.restart()
        self.t.tester.sendReq()

	cur_time = time.mktime(datetime.datetime.now().timetuple())
	intervals = 24 * 3600 * 10
	count = 0


        exp_str = "parse bes fc_query from behavior_response"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

 	exp_str = "wise_query_list_limit [10] of srcid [1251]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

	exp_str = "before inserting, length of bes_wise_query_list [0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        if cur_time - 1639740071 <= intervals:
	    exp_str = "bes_wise_query_list query[wise_query3] is added"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
	    count += 1
	else:
	    exp_str = "query [wise_query3] is not added into wise_query_list, timestamp [1639740071]"
	    AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

	    exp_str = "bes wise_query_list add query[wise_query3] to feed_info"
            AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))



        if cur_time - 1642418472 <= intervals:
	    exp_str = "bes_wise_query_list query[wise_query1] is added"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
	    count += 1

	    exp_str = "add bes fc query i:0 query:wise_query1"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

	    exp_str = "bes wise_query_list add query[wise_query1] to feed_info"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
	else:
	    exp_str = "query [wise_query1] is not added into wise_query_list, timestamp [1642418472]"
	    AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        if cur_time - 1642411472 <= intervals:
	    exp_str = "bes_wise_query_list query[wise_query2] is added"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
	    count += 1

	    exp_str = "add bes fc query i:1 query:wise_query2"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

	    exp_str = "bes wise_query_list add query[wise_query2] to feed_info"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

	else:
	    exp_str = "query [wise_query2] is not added into wise_query_list, timestamp [1642411472]"
	    AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        if cur_time - 1642411472 <= intervals:
	    exp_str = "dedup, query [wise_query1] is not added into wise_query_list, timestamp [1642411472]"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

	exp_str = "after inserting, length of bes_wise_query_list [%d]" % count
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

	exp_str = "entry bes query"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

	exp_str = "wise_query_list_to_adplus_limit [10] of srcid [1251]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testRecordCrowdIndexFromDMPResponse(self):
        """testRecordCrowdIndexFromDMPResponse"""

        confdict = {
                "DYNC_record_crowd_info":"1",
                "DYNC_fix_looklike":"1",
                "DYNC_enable_unified_flow_info_and_idm_request":"1",
                "DYNC_add_new_intent":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        confdict = {
                "src_num":1,
                "src_id_0":1092,
                "req_num_0":3,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"imei\",\"value\":\"863955041439796\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"}"
                "]}",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
                "wbwsver:IE_explorer;wosver:windows;wbwsid:800;"
                "wpt:2;cuid:CDD45B163D32D97FB59F48B9B9819E8565CD828B1FCIHJGCNKR"
                }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        record_crowd_info_dict = RecordCrowdInfoDict()
        record_crowd_info_dict.append(**{"crowd_id": 1, "record_index": 2})
        record_crowd_info_dict.append(**{"crowd_id": 2, "record_index": 3})
        self.t.feedas.setReloadFile(RecordCrowdInfoDict, record_crowd_info_dict)

        # tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        # tuappsid_whitelist_dict.append(**{"cmatch":700, "tu":"[\ttu1\ttu2\t]"})
        # self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "dmp_response": {"user_business_tag": [
                    {"type": 1, "tags": [
                        {"basic": {"id": 1}},
                        {"basic": {"id": 2}, "property": {"has_good": 1, "pa_property_list": [
                            {"trade_id": 0, "good_id": 12345, "timestamp": 22345},
                            {"trade_id": 1, "good_id": 32345, "timestamp": 22345}
                            ]}
                        }]}]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "insert record crowd index, crowd=1 record_index=2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert record crowd index, crowd=2 record_index=3"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "crowd_idx=2_3_"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "idfa=test5"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
    def testIntentServiceVideqemb2(self):
        """test IntentServiceVideqemb2"""
        curr_time = int(time.time()) - 20
        confdict = {
            "src_num": 1, "src_id_0": 1306, "req_num_0": 3, "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":[{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}]}]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].gid", 51)
        confdict = {"DYNC_enable_videoq_title_emb": "1",
                    "DYNC_move_videofeedasq": "1",
                    "DYNC_move_feedeplayq": "1",
                    "DYNC_enable_videofeedasq_feedeplayq": "1",
                    "DYNC_enable_videoroiq": "1",
                    "DYNC_enable_uid_title_emb": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "videoroiq_srcids", "1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=videoroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("global_params",
            "realtime_ad_cmatch_whitelist", "669,687,675,689,545,719")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=videofeedasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=" \
                "videofeedasq].predict_condition", "default_no_condition")
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=videofeedasq].adv_list_name", "videoq")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=only_videofeedasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=videofeedasq_feedeplayq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=smallvideoasq_eplayq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=only_smallvideoasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "videofeedasq_srcids", "1244,1306")
        self.t.feedas.ModifyConfByCfmod("global_params", "smallvideoasq_srcids", "1306")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedeplayq_srcids", "1306")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=51].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=51].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_before_predictor].plugin_params.is_needed_eplayq", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=51].stra_desc[name=prepare].plugin_desc[plugin_name=" \
                "transfer_ratio].plugin_params.is_ctrq_as_eplayq", 0)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"ad_expose_list": [
                    {"cmatch": 719, "advs": [
                        {"ideaid": 9111, "unitid": 111, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30,
                            "show_time": curr_time, "is_ctr_eplay": True},
                        {"ideaid": 9222, "unitid": 222, "is_click": False,
                            "is_eplay": True, "play_time": 0, "video_time": 0,
                            "show_time": curr_time - 40, "is_ctr_eplay": True},
                        {"ideaid": 9223, "unitid": 333, "is_click": True,
                            "is_eplay": True, "play_time": 0, "video_time": 0,
                            "show_time": curr_time, "is_ctr_eplay": False},
                        {"ideaid": 9225, "unitid": 444, "is_click": True,
                            "is_eplay": True, "play_time": 0, "video_time": 0,
                            "show_time": 0, "is_ctr_eplay": True}
                    ], "pvs": []},
                    {"cmatch": 546, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30}
                    ], "pvs": []},
                    {"cmatch": 669, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True,
                            "is_eplay": False, "play_time": 0, "video_time": 30},
                        {"ideaid": 9555, "unitid": 555, "is_click": False,
                            "is_eplay": True, "play_time": 10, "video_time": 30}
                    ], "pvs": []}]},
                    "intent_response": {"intent_vec_list": [
                        {"src_value_int": 9111, "vector": [1.0, 1.0, 1.0, 1.0, 1.0, 1.0]},
                        {"src_value_int": 9223, "vector": [2.0, 2.0, 2.0, 2.0, 2.0, 2.0]},
                        {"src_value_int": 9225, "vector": [3.0, 3.0, 3.0, 3.0, 3.0, 3.0]},
                    ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":111, "bid":4200, "ad_type":4, "mt_id": 16518},
                  {"idea_id":666, "bid":4200, "ad_type":4, "mt_id": 123}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "parse videoq_embdict, dict nums[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse_videoq_advs success  clknum[2] eplaynum[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse videoq emb_response clknums[2] eplaynums[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "uid_title_emb embedding:[embedding: 0 embedding: 0"\
            " embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: "\
            "0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0"\
            " embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 "\
            "embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0"\
            " embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 "\
            "embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 "\
            "embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 "\
            "embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 "\
            "embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 "\
            "embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 "\
            "embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 "\
            "embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 "\
            "embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 "\
            "embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 "\
            "embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 "\
            "embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 "\
            "embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 0 embedding: 2 "\
            "embedding: 1 embedding: 3 embedding: 3 embedding: 3 embedding: 3 embedding: 3 "\
            "embedding: 3 embedding: 1 embedding: 1 embedding: 1 embedding: 1 embedding: 1 embedding: 1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testBesWiseQueryInLiteIntentService(self):
        """test IntentServiceWiseQueryAndFeedAsInfo"""
        confdict = {
            "src_num": 1,
            "src_id_0": 1301,
            "req_num_0": 1,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": '{"data_type":"feedas","trans_info_list":'\
                    '[{"key":"android_id","value":"test_android_id"},'\
                    '{"key":"device_id","value":"12345678901234567890123456789012"},'\
                    '{"key":"os_version","value":"6.2"},{"key":"mobile_model","value":"MHA-AL00"}]}',
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
                    "DYNC_enable_long_feed_ad_eplay": "1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_enable_lite_intentservice": "1",
                    "DYNC_kaiwu_30day_wise_query":"1",
                    "DYNC_ums_srcids":"1",
                    "DYNC_add_new_intent":"1",
            	    "DYNC_user_search_info": "1",
            	    "DYNC_enable_bes_wise_query_list": "1",
	                "DYNC_enable_parse_fc_query_in_lite_intentservice": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("bda_test")
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
            "behavior_response": {
                "ad_expose_list": [
                    {"cmatch": 545, "advs": [
                        {"ideaid": 9100, "unitid": 100, "is_click": True,
                            "is_eplay": True, "play_time": 5, "video_time": 30},
                        {"ideaid": 9111, "unitid": 111, "is_click": True,
                            "is_eplay": True, "play_time": 29, "video_time": 30},
                        {"ideaid": 9222, "unitid": 222, "is_click": False,
                            "is_eplay": True, "play_time": 0, "video_time": 0}
                    ], "pvs": []},
                    {"cmatch": 672, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True,
                            "is_eplay": True, "play_time": 9, "video_time": 30}
                    ], "pvs": []},
                    {"cmatch": 713, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True,
                            "is_eplay": False, "play_time": 29, "video_time": 30},
                        {"ideaid": 9555, "unitid": 555, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30},
                        {"ideaid": 9666, "unitid": 666, "is_click": False,
                            "is_eplay": True, "play_time": 29, "video_time": 30},
                        {"ideaid": 9777, "unitid": 777, "is_click": True,
                            "is_eplay": True, "play_time": 30, "video_time": 30}
                    ], "pvs": []}],
                    "long_wise_query_list":{
                        "query_items": [
                            {"query": "百度", "score": 111},
                            {"query": "原生", "score": 222},
                            {"query": "手百", "score": 333}
                        ]
                    },
                    "wise_query_list": {
                        "query_items": [
                            {"query": "wise_query1", "timestamp":1650351300, "score": 111},
                            {"query": "wise_query2", "timestamp":1650351300, "score": 111},
                            {"query": "wise_query3", "timestamp":1651221926, "score": 111},
                            {"query": "wise_query1", "timestamp":1650351300, "score": 111},
                        ]
                    },
                    "ad_eplay_list": [
                        {"unitid": 123456, "is_eplay": True, "score": 666},
                        {"unitid": 234567, "is_eplay": True, "score": 777},
                        {"unitid": 345678, "is_eplay": True, "score": 888}
                    ],
                    "conversion_list": [
                        {"product": 2, "type": 1, "userid": 222222, "planid": 222222,
                            "unitid": 222222, "ideaid": 222222, "winfoid": 222222, "query": "222222",
                            "bidword": "222222", "timestamp": 222222, "cmatch": 672},
                        {"product": 2, "type": 1, "userid": 999999, "planid": 222222,
                            "unitid": 222222, "ideaid": 222222, "winfoid": 222222, "query": "222222",
                            "bidword": "222222", "timestamp": 222222, "cmatch": 672},
                        {"product": 2, "type": 1, "userid": 333333, "planid": 333333,
                            "unitid": 333333, "ideaid": 333333, "winfoid": 333333, "query": "333333",
                            "bidword": "333333", "timestamp": 333333, "cmatch": 545},
                        {"product": 2, "type": 1, "userid": 444444, "planid": 444444,
                            "unitid": 444444, "ideaid": 444444, "winfoid": 444444, "query": "444444",
                            "bidword": "444444", "timestamp": 444444, "cmatch": 713}
                    ]
            },
            "dmp_response": {
                "user_query": [
                    { "basic": {"id": 0, "text": "仁王 枪加点", "timestamp": 1617595200} },
                    { "basic": {"id": 0, "text": "哥斯拉", "timestamp": 1618027255} },
                    { "basic": {"id": 0, "text": "钢琴 柴可夫斯基", "timestamp": 1618027200} },
                    { "basic": {"id": 0, "text": "哈尔西中将", "timestamp": 1617940800} }
                ]
            }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1301].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        cur_time = time.mktime(datetime.datetime.now().timetuple())
        intervals = 24 * 3600 * 10
        count = 0


        exp_str = "parse_lite_intentservice_response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

#        exp_str = "parse bes fc_query from behavior_response"
#        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
#
        exp_str = "wise_query_list_limit [10] of srcid [1301]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    	exp_str = "before inserting, length of bes_wise_query_list [0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        if cur_time - 1651221926 <= intervals:
            exp_str = "bes_wise_query_list query[wise_query3] is added"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
            count += 1
        else:
            exp_str = "query [wise_query3] is not added into wise_query_list, timestamp [1651221926]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "bes wise_query_list add query[wise_query3] to feed_info"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        if cur_time - 1650351300 <= intervals:
            exp_str = "bes_wise_query_list query[wise_query1] is added"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
            count += 1
            exp_str = "add bes fc query i:0 query:wise_query1"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        else:
            exp_str = "query [wise_query1] is not added into wise_query_list, timestamp [1650351300]"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        if cur_time - 1650351300 <= intervals:
            exp_str = "bes_wise_query_list query[wise_query2] is added"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
            count += 1
            exp_str = "add bes fc query i:1 query:wise_query2"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        else:
            exp_str = "query [wise_query2] is not added into wise_query_list, timestamp [1650351300]"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        if cur_time - 1650351300 <= intervals:
            exp_str = "dedup, query [wise_query1] is not added into wise_query_list, timestamp [1650355300]"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after inserting, length of bes_wise_query_list [%d]" % count
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "entry bes query"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "wise_query_list_to_adplus_limit [10] of srcid [1301]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes feed_info ori_querys size1[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes feed_info ori_querys size2[%d]" % count
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesFixFreqControl(self):
        """
        testBesFixFreqControl
        """
        confdict = {
                "DYNC_enable_intentservice": "1",
                "DYNC_enable_uc2intentserivce": "1",
                "DYNC_enable_freq_sess_intentserivce": "1",
                "DYNC_enable_show_sess_intentserivce":"1",
                "DYNC_enable_agg_sess_intentserivce":"1",
                "DYNC_enable_entity_intentserivce":"1",
                "DYNC_enable_bes_tag_intentserivce":"1",
                "DYNC_jump_usercenter":"1",
                "DYNC_debug_uc_ctx":"1",
                "DYNC_exp_notice_test":"1",
                "DYNC_deeplink_user_freq": "1",
                "DYNC_enable_usercenter": "1",
                "DYNC_uc_ideaid_to_duration_map": "1",
                "DYNC_add_bes_freq_select": "1",
                "DYNC_add_bes_level": "1",
                "DYNC_uc_asp_show_session": "1",
                "DYNC_ub_monitor_update": "1",
                "DYNC_upin_query_dedup_v2": "1",
                "DYNC_upin_userid_freq_control_time": "1",
                "DYNC_upin_subject_freq_control": "1",
                "DYNC_user_deeplink_nature_day": "1", 
                "DYNC_same_company_deeplink_freq": "1",
                "DYNC_same_company_deeplink_freq_new": "1",
                "DYNC_deeplink_plan_winfo_freq": "1",
                "DYNC_fix_bda_diff": "1",
                "DYNC_enable_intentservice_eshow2click": "1",
                "DYNC_bes_fix_freq_control": "1",
                "DYNC_use_user_trade_precise": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("bda_test")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "usercenter_srcids", "1288,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")

        # intentservice_response
        now = 172000
        eshow_time1 = now - 38
        eshow_time2 = now - 86700  # yesterday click
        click_time1 = (now - 38) * 1000
        click_time2 = (now - 86700) * 1000
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
            "behavior_response": {
                "ad_expose_list":[
                {"cmatch":700, "advs":[{"eshow_time":eshow_time1,
                                        "is_click":True, "click_time":click_time1,
                                        "userid": 111, "planid": 11, "winfoid": 111},
                                        {"eshow_time":eshow_time1,
                                        "is_click":True, "click_time":click_time1,
                                        "userid": 222, "planid": 22, "winfoid": 222},
                                        {"eshow_time":eshow_time1,
                                        "is_click":True, "click_time":click_time1,
                                        "userid": 333, "planid": 33, "winfoid": 333},
                                        {"eshow_time":eshow_time2,
                                        "is_click":True, "click_time":click_time2,
                                        "userid": 444, "planid": 44, "winfoid": 444},
                                        {"is_expose":True, "eshow_time":eshow_time1,
                                        "click_time":click_time1,
                                        "userid": 555, "planid": 55, "winfoid": 555}]},
                {"cmatch":700, "advs":[{"eshow_time":eshow_time1,
                                        "is_click":True, "click_time":click_time1,
                                        "is_show":True, "userid": 111, "planid": 11, "winfoid": 111},
                                        {"eshow_time":eshow_time1,
                                        "is_click":True, "click_time":click_time1,
                                        "is_show":True, "userid": 222, "planid": 22, "winfoid": 222},
                                        {"eshow_time":eshow_time1,
                                        "is_click":True, "click_time":click_time1,
                                        "is_show":True, "userid": 333, "planid": 33, "winfoid": 333},
                                        {"eshow_time":eshow_time2,
                                        "is_click":True, "click_time":click_time2,
                                        "is_show":True, "userid": 444, "planid": 44, "winfoid": 444},
                                        {"is_expose":True, "eshow_time":eshow_time1,
                                        "click_time":click_time1,
                                        "is_show":True, "userid": 555, "planid": 55, "winfoid": 555}]},
                {"cmatch":700, "advs":[{"eshow_time":eshow_time1,
                                        "is_click":True, "click_time":click_time1,
                                        "is_show":True, "userid": 111, "planid": 11, "winfoid": 111},
                                        {"eshow_time":eshow_time1,
                                        "is_click":True, "click_time":click_time1,
                                        "is_show":True, "userid": 222, "planid": 22, "winfoid": 222},
                                        {"eshow_time":eshow_time1,
                                        "is_click":True, "click_time":click_time1,
                                        "is_show":True, "userid": 333, "planid": 33, "winfoid": 333},
                                        {"eshow_time":eshow_time2,
                                        "is_click":True, "click_time":click_time2,
                                        "is_show":True, "userid": 444, "planid": 44, "winfoid": 444},
                                        {"is_expose":True, "eshow_time":eshow_time1,
                                        "click_time":click_time1,
                                        "is_show":True, "userid": 555, "planid": 55, "winfoid": 555}]}
                ]},
            "user_tag_response":{"union_user_tags":[{"id":111}, {"id":333}]},
            "intent_response":{
                "feed_short_ad_entity_list":[
                    {"entity":"1_e802", "type":2, "click":1, "show":2,
                        "conv":3, "click_timestamp":32324, "show_timestamp":6454}
                    ]
            }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "parse_freq_session bes_fix_freq_control click not continue"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "srcid[1288] userid[333] click_time[171962000] nature_day_freq[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        

    def testBesWiseQuery180dayInLiteIntentService(self):
        """test IntentServiceWiseQueryAndFeedAsInfo"""
        confdict = {
            "src_num": 1,
            "src_id_0": 1378,
            "req_num_0": 1,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": '{"data_type":"feedas","trans_info_list":'\
                    '[{"key":"android_id","value":"test_android_id"},'\
                    '{"key":"device_id","value":"12345678901234567890123456789012"},'\
                    '{"key":"os_version","value":"6.2"},{"key":"mobile_model","value":"MHA-AL00"}]}',
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
                    "DYNC_enable_long_feed_ad_eplay": "1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_enable_lite_intentservice": "1",
                    "DYNC_kaiwu_30day_wise_query":"1",
                    "DYNC_ums_srcids":"1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_enable_winserver_info":"1",
                    "DYNC_enable_compet_winserver":"1",
                    "DYCN_bes_change_winlose_source":"1",
                    "DYNC_bes_change_winlose_source_v1":"1",
            	    "DYNC_user_search_info": "1",
                    "DYNC_enable_winserver_info_to_adx": "1",
            	    "DYNC_enable_bes_wise_query_list": "1",
            	    "DYNC_enable_wise_query_list_180day": "1",
	                "DYNC_enable_parse_fc_query_in_lite_intentservice": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("bda_test")
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
            "behavior_response": {
                "bes_win_lose": [
                    {"timestamp": 1234, 
                    "log_type": 0, 
                    "ec": 203, 
                    "s": "1234", 
                    "wnid": "1234",
                     "app_id": "1234", 
                     "ad_block_id": "1234", 
                    "buyer_id": 1234, 
                    "win_info": "134000#3#abcd#3210"}],
                "ad_expose_list": [
                    {"cmatch": 545, "advs": [
                        {"ideaid": 9100, "unitid": 100, "is_click": True,
                            "is_eplay": True, "play_time": 5, "video_time": 30},
                        {"ideaid": 9111, "unitid": 111, "is_click": True,
                            "is_eplay": True, "play_time": 29, "video_time": 30},
                        {"ideaid": 9222, "unitid": 222, "is_click": False,
                            "is_eplay": True, "play_time": 0, "video_time": 0}
                    ], "pvs": []},
                    {"cmatch": 672, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True,
                            "is_eplay": True, "play_time": 9, "video_time": 30}
                    ], "pvs": []},
                    {"cmatch": 713, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True,
                            "is_eplay": False, "play_time": 29, "video_time": 30},
                        {"ideaid": 9555, "unitid": 555, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30},
                        {"ideaid": 9666, "unitid": 666, "is_click": False,
                            "is_eplay": True, "play_time": 29, "video_time": 30},
                        {"ideaid": 9777, "unitid": 777, "is_click": True,
                            "is_eplay": True, "play_time": 30, "video_time": 30}
                    ], "pvs": []}],
                    "long_wise_query_list":{
                        "query_items": [
                            {"query": "百度", "score": 111},
                            {"query": "原生", "score": 222},
                            {"query": "手百", "score": 333}
                        ]
                    },
                    "wise_query_list_180day": {
                        "query_items": [
                            {"query": "wise_query1", "timestamp":1650351300, "score": 111},
                            {"query": "wise_query2", "timestamp":1650351300, "score": 111},
                            {"query": "wise_query3", "timestamp":1651221926, "score": 111},
                            {"query": "wise_query1", "timestamp":1650351300, "score": 111},
                        ]
                    },
                    "ad_eplay_list": [
                        {"unitid": 123456, "is_eplay": True, "score": 666},
                        {"unitid": 234567, "is_eplay": True, "score": 777},
                        {"unitid": 345678, "is_eplay": True, "score": 888}
                    ],
                    "conversion_list": [
                        {"product": 2, "type": 1, "userid": 222222, "planid": 222222,
                            "unitid": 222222, "ideaid": 222222, "winfoid": 222222, "query": "222222",
                            "bidword": "222222", "timestamp": 222222, "cmatch": 672},
                        {"product": 2, "type": 1, "userid": 999999, "planid": 222222,
                            "unitid": 222222, "ideaid": 222222, "winfoid": 222222, "query": "222222",
                            "bidword": "222222", "timestamp": 222222, "cmatch": 672},
                        {"product": 2, "type": 1, "userid": 333333, "planid": 333333,
                            "unitid": 333333, "ideaid": 333333, "winfoid": 333333, "query": "333333",
                            "bidword": "333333", "timestamp": 333333, "cmatch": 545},
                        {"product": 2, "type": 1, "userid": 444444, "planid": 444444,
                            "unitid": 444444, "ideaid": 444444, "winfoid": 444444, "query": "444444",
                            "bidword": "444444", "timestamp": 444444, "cmatch": 713}
                    ]
            },
            "dmp_response": {
                "user_query": [
                    { "basic": {"id": 0, "text": "仁王 枪加点", "timestamp": 1617595200} },
                    { "basic": {"id": 0, "text": "哥斯拉", "timestamp": 1618027255} },
                    { "basic": {"id": 0, "text": "钢琴 柴可夫斯基", "timestamp": 1618027200} },
                    { "basic": {"id": 0, "text": "哈尔西中将", "timestamp": 1617940800} }
                ]
            }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1378].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        cur_time = time.mktime(datetime.datetime.now().timetuple())
        intervals = 24 * 3600 * 180
        count = 0


        exp_str = "parse_lite_intentservice_response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "lite intentservice parse bes_win_lose_info from behavior_response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "winserver_info set win_idx[1] win_size[1] wins_s[1234] win_wnid[1234] win_app_sid[1234] " \
            "win_tu[1234] win_inner_dsp[1234] win_ecpm[134000] win_ourter_dsp[3]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "asp_res_idl set winserver_info[1&1&1234&1234&1234&1234&1234&134000&3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

#        exp_str = "parse bes fc_query from behavior_response"
#        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
#
        exp_str = "wise_query_list_limit [10] of srcid [1378]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    	exp_str = "before inserting, length of bes_wise_query_list [0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        if cur_time - 1651221926 <= intervals:
            exp_str = "bes_wise_query_list query[wise_query3] is added in 180day"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
            count += 1
            exp_str = "bes wise_query_list add query[wise_query3] to feed_info"
            AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        else:
            exp_str = "query [wise_query3] is not added into wise_query_list, timestamp [1651221926] in 180day"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        


        if cur_time - 1650351300 <= intervals:
            exp_str = "bes_wise_query_list query[wise_query1] is added in 180day"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
            count += 1
            exp_str = "add bes fc query i:0 query:wise_query1"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        else:
            exp_str = "query [wise_query1] is not added into wise_query_list, timestamp [1650351300]"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        if cur_time - 1650351300 <= intervals:
            exp_str = "bes_wise_query_list query[wise_query2] is added in 180day"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
            count += 1
            exp_str = "add bes fc query i:1 query:wise_query2"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        else:
            exp_str = "query [wise_query2] is not added into wise_query_list, timestamp [1650351300] in 180day"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        if cur_time - 1650351300 <= intervals:
            exp_str = "dedup, query [wise_query1] is not added into wise_query_list, timestamp [1650351300] in 180day"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after inserting, length of bes_wise_query_list [%d]" % count
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "entry bes query"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "wise_query_list_to_adplus_limit [10] of srcid [1378]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes feed_info ori_querys size1[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes feed_info ori_querys size2[%d]" % count
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesAppstoreSearchQueryInLiteIntentService(self):
        """test IntentServiceWiseQueryAndFeedAsInfo"""
        confdict = {
            "src_num": 1,
            "src_id_0": 1378,
            "req_num_0": 1,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": '{"data_type":"feedas","trans_info_list":'\
                    '[{"key":"android_id","value":"test_android_id"},'\
                    '{"key":"device_id","value":"12345678901234567890123456789012"},'\
                    '{"key":"os_version","value":"6.2"},{"key":"mobile_model","value":"MHA-AL00"}]}',
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
                    "DYNC_enable_long_feed_ad_eplay": "1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_enable_lite_intentservice": "1",
                    "DYNC_kaiwu_30day_wise_query":"1",
                    "DYNC_ums_srcids":"1",
                    "DYNC_add_new_intent":"1",
            	    "DYNC_user_search_info": "1",
            	    "DYNC_enable_bes_wise_query_list": "1",
	                "DYNC_enable_parse_bes_feed_fc_clk_title": "1",
                    "DYNC_enable_parse_bes_feed_fc_clk_title_lite_intent": "1",
	                "DYNC_enable_parse_bes_appstore_search_query": "1",
	                "DYNC_enable_parse_bes_appstore_search_query_fix": "1",
	                "DYNC_enable_parse_bes_appstore_search_query_lite_intent": "1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("bda_test")
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
            "behavior_response": {
                    "long_wise_query_list":{
                        "query_items": [
                            {"query": "百度", "score": 111},
                            {"query": "原生", "score": 222},
                            {"query": "手百", "score": 333}
                        ]
                    },
                    "bes_appstore_search_query_list_30day": [
                            {"title": "bes_title1", "search_time":1671946014, "userid": 111, "query":"1"}, # > 30days
                            {"title": "bes_title2", "search_time":1672550814, "userid": 111, "query":"2"}, # 7~30days
                            {"title": "bes_title3", "search_time":1673242014, "userid": 111, "query":"3"}, #  7~30days
                            {"title": "bes_title4", "search_time":1673242014, "userid": 111, "query":"4"},
                       ],
                    ## feature end 
                    "ad_eplay_list": [
                        {"unitid": 123456, "is_eplay": True, "score": 666},
                        {"unitid": 234567, "is_eplay": True, "score": 777},
                        {"unitid": 345678, "is_eplay": True, "score": 888}
                    ],
                    "conversion_list": [
                        {"product": 2, "type": 1, "userid": 222222, "planid": 222222,
                            "unitid": 222222, "ideaid": 222222, "winfoid": 222222, "query": "222222",
                            "bidword": "222222", "timestamp": 222222, "cmatch": 672},
                        {"product": 2, "type": 1, "userid": 999999, "planid": 222222,
                            "unitid": 222222, "ideaid": 222222, "winfoid": 222222, "query": "222222",
                            "bidword": "222222", "timestamp": 222222, "cmatch": 672},
                        {"product": 2, "type": 1, "userid": 333333, "planid": 333333,
                            "unitid": 333333, "ideaid": 333333, "winfoid": 333333, "query": "333333",
                            "bidword": "333333", "timestamp": 333333, "cmatch": 545},
                        {"product": 2, "type": 1, "userid": 444444, "planid": 444444,
                            "unitid": 444444, "ideaid": 444444, "winfoid": 444444, "query": "444444",
                            "bidword": "444444", "timestamp": 444444, "cmatch": 713}
                    ]
            },
            "dmp_response": {
                "user_query": [
                    { "basic": {"id": 0, "text": "仁王 枪加点", "timestamp": 1617595200} },
                    { "basic": {"id": 0, "text": "哥斯拉", "timestamp": 1618027255} },
                    { "basic": {"id": 0, "text": "钢琴 柴可夫斯基", "timestamp": 1618027200} },
                    { "basic": {"id": 0, "text": "哈尔西中将", "timestamp": 1617940800} }
                ]
            }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1378].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "bes_appstore_search_query_limit", "10")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_short", "7")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_long", "30")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        cur_time = int(time.mktime(datetime.datetime.now().timetuple()))

        intervals = 24 * 3600 * 180
        count = 0

        exp_str = "lite intentservice parse bes_appstore_search_query from behavior_response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "length of appstore_search_query_list_short"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "length of appstore_search_query_list_long"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testBesAppstoreSearchQueryInLiteIntentService2(self):
        """test IntentServiceWiseQueryAndFeedAsInfo"""
        confdict = {
            "src_num": 1,
            "src_id_0": 1378,
            "req_num_0": 1,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": '{"data_type":"feedas","trans_info_list":'\
                    '[{"key":"android_id","value":"test_android_id"},'\
                    '{"key":"device_id","value":"12345678901234567890123456789012"},'\
                    '{"key":"os_version","value":"6.2"},{"key":"mobile_model","value":"MHA-AL00"}]}',
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
                    "DYNC_enable_long_feed_ad_eplay": "1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_enable_lite_intentservice": "1",
                    "DYNC_kaiwu_30day_wise_query":"1",
                    "DYNC_ums_srcids":"1",
                    "DYNC_add_new_intent":"1",
            	    "DYNC_user_search_info": "1",
            	    "DYNC_enable_bes_wise_query_list": "1",
	                "DYNC_enable_parse_bes_feed_fc_clk_title": "1",
                    "DYNC_enable_parse_bes_feed_fc_clk_title_lite_intent": "1",
	                "DYNC_enable_parse_bes_appstore_search_query": "1",
	                "DYNC_enable_parse_bes_appstore_search_query_lite_intent": "1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("bda_test")
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
            "behavior_response": {
                    "long_wise_query_list":{
                        "query_items": [
                            {"query": "百度", "score": 111},
                            {"query": "原生", "score": 222},
                            {"query": "手百", "score": 333}
                        ]
                    },
                    "bes_appstore_search_query_list_30day": [
                       ],
                    ## feature end 
                    "ad_eplay_list": [
                        {"unitid": 123456, "is_eplay": True, "score": 666},
                        {"unitid": 234567, "is_eplay": True, "score": 777},
                        {"unitid": 345678, "is_eplay": True, "score": 888}
                    ],
                    "conversion_list": [
                        {"product": 2, "type": 1, "userid": 222222, "planid": 222222,
                            "unitid": 222222, "ideaid": 222222, "winfoid": 222222, "query": "222222",
                            "bidword": "222222", "timestamp": 222222, "cmatch": 672},
                        {"product": 2, "type": 1, "userid": 999999, "planid": 222222,
                            "unitid": 222222, "ideaid": 222222, "winfoid": 222222, "query": "222222",
                            "bidword": "222222", "timestamp": 222222, "cmatch": 672},
                        {"product": 2, "type": 1, "userid": 333333, "planid": 333333,
                            "unitid": 333333, "ideaid": 333333, "winfoid": 333333, "query": "333333",
                            "bidword": "333333", "timestamp": 333333, "cmatch": 545},
                        {"product": 2, "type": 1, "userid": 444444, "planid": 444444,
                            "unitid": 444444, "ideaid": 444444, "winfoid": 444444, "query": "444444",
                            "bidword": "444444", "timestamp": 444444, "cmatch": 713}
                    ]
            },
            "dmp_response": {
                "user_query": [
                    { "basic": {"id": 0, "text": "仁王 枪加点", "timestamp": 1617595200} },
                    { "basic": {"id": 0, "text": "哥斯拉", "timestamp": 1618027255} },
                    { "basic": {"id": 0, "text": "钢琴 柴可夫斯基", "timestamp": 1618027200} },
                    { "basic": {"id": 0, "text": "哈尔西中将", "timestamp": 1617940800} }
                ]
            }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1378].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "bes_appstore_search_query_limit", "10")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_short", "7")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_long", "30")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        cur_time = int(time.mktime(datetime.datetime.now().timetuple()))

        intervals = 24 * 3600 * 180
        count = 0

        exp_str = "set_bes_appstore_search_short succeed: [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceBesEshowClickSessionRequest(self):
        """test intentservice invest will request"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"123460000010429\"},"
                "{\"key\":\"imei\",\"value\":\"863955041439796\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}"
                    "]}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"
            }

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1249,1288,1301")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=process_xbox_before_predictor]"
                ".alive", 1)   
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=data_prepare]"
                    ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        # self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
        #         "gid_conf[gid=1].stra_desc[name=smart_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=smart_bid].plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)


        confdict = {
                    "DYNC_enable_unified_flow_info_and_idm_request":"1",
                    "DYNC_enable_bes_roiq_short_click_cv_session":"1",
                    "DYNC_enable_bes_eshow_click_session":"1",
                    "DYNC_enable_bes_eshow_click_session_asplog":"1",
                    "DYNC_enable_bes_click_session_asplog":"1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_ocpc_first_level_request_feedroiq": "1",
                    "DYNC_add_bes_related_field":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                },
                "user_profile_response": {
                    "bes_eshow_click_session_48hour": {
                        "cmatch_eshow_click_session_48hour": "710#0:1_1\001672#0:1_1\001719#0:1_1",
                        "userid_eshow_click_session_48hour": "31453188#0:2_2\00136551463#0:1_1",
                        "ideaid_eshow_click_session_48hour": "335495379953#0:2_2\001344568264838#0:1_1",
                        "rank_eshow_click_session_48hour": "1#0:2_2\0012#0:1_1",
                        "query_eshow_click_session_48hour": "133#0:2_2\0012#0:1_2",
                        "brand_eshow_click_session_48hour": "134#0:2_2\0012#0:1_3",
                        "planid_eshow_click_session_48hour": "161837888#0:2_2\001174766354#0:1_1",
                        "unitid_eshow_click_session_48hour": "1837888#0:2_2\00117454#0:1_1",
                        "appid_eshow_click_session_48hour": "b9de3992#0:2_2",
                        "app_sid_eshow_click_session_48hour": "e3992#0:2_2",
                        "mt_id_eshow_click_session_48hour": "3177#0:2_2\00116515#16514#0:1_1",
                        "bes_deviceid_pv_eshow_click_session_48hour": "88#0:2_2\001174766354#0:1_1",
                        "video_id_eshow_click_session_48hour": "429265526#0:1_1",
                        "subject_sign_eshow_click_session_48hour": "9265526#0:1_1",
                        "app_trade2_eshow_click_session_48hour": "526#0:1_1"
                    },
                    "bes_click_session_48hour": {
                        "cmatch_click_session_48hour": "710#0:1",
                        "userid_click_session_48hour": "36551463#0:1",
                        "ideaid_click_session_48hour": "4568264838#0:1",
                        "unitid_click_session_48hour": "264838#0:1",
                        "appid_click_session_48hour": "b9de3992#0:2",
                        "app_sid_click_session_48hour": "e3992#0:2"
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "make_bes_user_profile_request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_cmatch_eshow_click_session_48hour [710#0:1_1\001672#0:1_1\001719#0:1_1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_userid_eshow_click_session_48hour [31453188#0:2_2\00136551463#0:1_1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_ideaid_eshow_click_session_48hour [335495379953#0:2_2\001344568264838#0:1_1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_rank_eshow_click_session_48hour [1#0:2_2\0012#0:1_1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_query_eshow_click_session_48hour [133#0:2_2\0012#0:1_2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_brand_eshow_click_session_48hour [134#0:2_2\0012#0:1_3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_planid_eshow_click_session_48hour [161837888#0:2_2\001174766354#0:1_1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_unitid_eshow_click_session_48hour [1837888#0:2_2\00117454#0:1_1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_unitid_eshow_click_session_48hour [1837888#0:2_2\00117454#0:1_1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_appid_eshow_click_session_48hour [b9de3992#0:2_2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_app_sid_eshow_click_session_48hour [e3992#0:2_2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_mt_id_eshow_click_session_48hour [3177#0:2_2\00116515#16514#0:1_1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_video_id_eshow_click_session_48hour [429265526#0:1_1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_subject_sign_eshow_click_session_48hour [9265526#0:1_1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_app_trade2_eshow_click_session_48hour [526#0:1_1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_cmatch_click_session_48hour [710#0:1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_userid_click_session_48hour [36551463#0:1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_ideaid_click_session_48hour [4568264838#0:1"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_unitid_click_session_48hour [264838#0:1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_appid_click_session_48hour [b9de3992#0:2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_app_sid_click_session_48hour [e3992#0:2]"


    def testHierarchySignal(self):
        """test IntentServiceWiseQueryAndFeedAsInfo"""
        confdict = {
            "src_num": 1,
            "src_id_0": 1378,
            "req_num_0": 1,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": '{"data_type":"feedas","trans_info_list":'\
                    '[{"key":"android_id","value":"test_android_id"},'\
                    '{"key":"device_id","value":"12345678901234567890123456789012"},'\
                    '{"key":"os_version","value":"6.2"},{"key":"mobile_model","value":"MHA-AL00"}]}',
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
                    "DYNC_enable_long_feed_ad_eplay": "1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_enable_lite_intentservice": "1",
                    "DYNC_kaiwu_30day_wise_query":"1",
                    "DYNC_ums_srcids":"1",
                    "DYNC_add_new_intent":"1",
            	    "DYNC_user_search_info": "1",
                    "DYNC_enable_bes_tag_intentserivce":"1",
                    "DYNC_enable_uc2intentserivce": "1",
            	    "DYNC_enable_bes_wise_query_list": "1",
            	    "DYNC_enable_wise_query_list_180day": "1",
	                "DYNC_enable_parse_fc_query_in_lite_intentservice": "1",
	                "DYNC_enable_parse_bes_feed_fc_clk_title": "1",
                    "DYNC_enable_parse_bes_feed_fc_clk_title_lite_intent": "1",
                    "DYNC_enable_hierarchy_store_query_30day":"1",
                    "DYNC_enable_parse_hierarchy_singals": "1",
                    "DYNC_enable_hierarchy_query_180day": "1",
                    "DYNC_enable_parse_bes_appstore_search_query": "1",
                    "DYNC_enable_parse_bes_appstore_search_query_fix": "1",
                    "DYNC_enable_parse_bes_appstore_search_query_lite_intent": "1",
                    "DYNC_enable_user_understand_signal_xbox": "1",
                    "add_adplus_trans_info": "1",
                    "DYNC_ums_srcids":"1",
                    "DYNC_add_user_xbox_center": "1",
                    "DYNC_enable_new_device_to_adplus":"1",
                    "DYNC_enable_new_device_revise_with_gtapplist":"1",
                    "DYNC_enable_new_device_revise_with_query":"1",
                    "DYNC_add_adplus_trans_info":"1",
                    "DYNC_enable_besannq": "1",
                    "DYNC_add_bes_related_field": "1",
                    "DYNC_url_willcard_original_oaid": 1,
                    "DYNC_url_wildcard_oaid": 1,
                    "DYNC_enable_uas": 1,
                    "DYNC_uas_bes_oaid": 1,
                    "DYNC_enable_wangzhuan_feature": 1,
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_bes_device_id_info": 1,
                    "DYNC_enable_clique_graph_use_new_devid": 1,
                    "DYNC_enable_clique_graph_use_similar_users": 1,
                    "DYNC_enable_device_id_ori_type": 1,
                    "DYNC_enable_clique_graph_queryq": 1,

                    "DYNC_enable_bes_assistq_simulation":"1",
                    "DYNC_simulation_pblog":"1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("bda_test")
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
            "behavior_response": {
                "ad_expose_list": [
                    {"cmatch": 545, "advs": [
                        {"ideaid": 9100, "unitid": 100, "is_click": True,
                            "is_eplay": True, "play_time": 5, "video_time": 30},
                        {"ideaid": 9111, "unitid": 111, "is_click": True,
                            "is_eplay": True, "play_time": 29, "video_time": 30},
                        {"ideaid": 9222, "unitid": 222, "is_click": False,
                            "is_eplay": True, "play_time": 0, "video_time": 0}
                    ], "pvs": []},
                    {"cmatch": 672, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True,
                            "is_eplay": True, "play_time": 9, "video_time": 30}
                    ], "pvs": []},
                    {"cmatch": 713, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True,
                            "is_eplay": False, "play_time": 29, "video_time": 30},
                        {"ideaid": 9555, "unitid": 555, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30},
                        {"ideaid": 9666, "unitid": 666, "is_click": False,
                            "is_eplay": True, "play_time": 29, "video_time": 30},
                        {"ideaid": 9777, "unitid": 777, "is_click": True,
                            "is_eplay": True, "play_time": 30, "video_time": 30}
                    ], "pvs": []}],
                    "long_wise_query_list":{
                        "query_items": [
                            {"query": "百度", "score": 111},
                            {"query": "原生", "score": 222},
                            {"query": "手百", "score": 333}
                        ]
                    },
                    "wise_query_list_180day": {
                        "query_items": [
                            {"query": "wise_query1", "timestamp":1675911236, "score": 111},
                            {"query": "wise_query2", "timestamp":1675911236, "score": 111},
                            {"query": "wise_query3", "timestamp":1677120836, "score": 111},
                            {"query": "wise_queryxx", "timestamp":1677466436, "score": 111},
                        ]
                    },
                    "bes_appstore_search_query_list_30day": [
                            {"title": "bes_title1", "search_time":1675911236, "userid": 111, "query":"sd_query1"}, # > 30days
                            {"title": "bes_title2", "search_time":1675911236, "userid": 111, "query":"sd_query2"}, # 7~30days
                            {"title": "bes_title3", "search_time":1677120836, "userid": 111, "query":"sd_query3"}, #  7~30days
                            {"title": "bes_title4", "search_time":1677466436, "userid": 111, "query":"sd_query44"},
                       ],
                    "fc_ad_click_title_list_180day": [
                            {"title": "fc_title1", "click_time":1667923200, "userid": 111},
                            {"title": "fc_title2", "click_time":1667923200, "userid": 111},
                            {"title": "fc_title3", "click_time":1667923200, "userid": 111},
                            {"title": "bes_title4", "click_time":1667923200, "userid": 111},
                       ],
                    "feed_ad_click_title_list_180day": [
                            {"title": "feed_title1", "click_time":1667923200, "userid": 111},
                            {"title": "feed_title2", "click_time":1667923200, "userid": 111},
                            {"title": "feed_title3", "click_time":1667923200, "userid": 111},
                            {"title": "bes_title4", "click_time":1667923200, "userid": 111},
                       ],
                    "bes_ad_click_title_list_180day": [
                            {"title": "bes_title1", "click_time":1667923200, "userid": 111},
                            {"title": "bes_title2", "click_time":1667923200, "userid": 111},
                            {"title": "bes_title3", "click_time":1667836800, "userid": 111},
                            {"title": "bes_title4", "click_time":1667836800, "userid": 111},
                       ],
                    "ad_eplay_list": [
                        {"unitid": 123456, "is_eplay": True, "score": 666},
                        {"unitid": 234567, "is_eplay": True, "score": 777},
                        {"unitid": 345678, "is_eplay": True, "score": 888}
                    ],
                    "conversion_list": [
                        {"product": 2, "type": 1, "userid": 222222, "planid": 222222,
                            "unitid": 222222, "ideaid": 222222, "winfoid": 222222, "query": "222222",
                            "bidword": "222222", "timestamp": 222222, "cmatch": 672},
                        {"product": 2, "type": 1, "userid": 999999, "planid": 222222,
                            "unitid": 222222, "ideaid": 222222, "winfoid": 222222, "query": "222222",
                            "bidword": "222222", "timestamp": 222222, "cmatch": 672},
                        {"product": 2, "type": 1, "userid": 333333, "planid": 333333,
                            "unitid": 333333, "ideaid": 333333, "winfoid": 333333, "query": "333333",
                            "bidword": "333333", "timestamp": 333333, "cmatch": 545},
                        {"product": 2, "type": 1, "userid": 444444, "planid": 444444,
                            "unitid": 444444, "ideaid": 444444, "winfoid": 444444, "query": "444444",
                            "bidword": "444444", "timestamp": 444444, "cmatch": 713}
                    ]
            },
            "dmp_response": {
                "user_query": [
                    { "basic": {"id": 0, "text": "仁王 枪加点", "timestamp": 1617595200} },
                    { "basic": {"id": 0, "text": "哥斯拉", "timestamp": 1618027255} },
                    { "basic": {"id": 0, "text": "钢琴 柴可夫斯基", "timestamp": 1618027200} },
                    { "basic": {"id": 0, "text": "哈尔西中将", "timestamp": 1617940800} }
                ]
            },
            "user_tag_response": {
                "user_understand_signals": [
                    {"signal_type": "fc_query1", "signals": ["query11", "query22", "query33"]},
                    {"signal_type": "fc_title1", "signals": ["title11", "title22", "title33"]},
                ]
            }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1378].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "user_click_title_days", "180")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        cur_time = time.mktime(datetime.datetime.now().timetuple())
        intervals = 24 * 3600 * 180
        count = 0

        exp_str ="xbox user signal_type [fc_query1], singal_value length [3] is insert"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceBesUserAction(self):
        """test intentservice invest will request"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"b4447_idfa_v2", "type":5, "crypto":1, "source":1},'  # idfa
                '{"id":"9EE5CDEAA29D10B31F940C434A447B9D", "type":8, "crypto":3, "source":1},' # baidu_id
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"123460000010429\"},"
                "{\"key\":\"imei\",\"value\":\"863955041439796\"},"
                "{\"key\":\"app_sid\",\"value\":\"appsid1\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}"
                    "]}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"
            }

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1249,1288,1301")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=process_xbox_before_predictor]"
                ".alive", 1)   
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=data_prepare]"
                    ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=smart_bid].plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "bes_appstore_search_query_limit", "10")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_short", "7")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_long", "30")

        confdict = {
                    "DYNC_enable_bes_device_id_info": 1,
                    "DYNC_enable_intent_user_action":"1",
                    "DYNC_enable_user_action_asp_log":"1",
                    "DYNC_enable_user_action_fea_shift":"1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_lite_intentservice": "0",
                    "DYNC_enable_intentservice": "1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_feedbesroihq": "1",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                },
                "user_profile_response": {
                    "common_profile": {
                        "bes_user_action_info": \
                                "110,0,1,1,0,0,01,0,1,0,0,0,011nhnhnh6,0,13,00,0,1,1,0,0,0"\
                        "20230316appsid3110,0,1,1,0,0,01,0,1,0,0,0,011nhnhnh6,0,13,00,0,1,1,0,0,020230316appsid1"
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "set_intent_flow_info_with_deviceIdV2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "begin to parse user_action_info in intentservice"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before_parse_user_action, appsid:[appsid1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user_action recv_size:[2], succ_parse_size:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_user_action set asplog: "\
            "[110,0,1,1,0,0,01,0,1,0,0,0,011nhnhnh6,0,13,00,0,1,1,0,0,020230316appsid3"\
            "110,0,1,1,0,0,01,0,1,0,0,0,011nhnhnh6,0,13,00,0,1,1,0,0,020230316appsid1]"
        exp_str = "get_is_shop:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_days:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_hours:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_days_last_week:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_hours_last_week:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_cur_weekday"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_d1_hours_by_weekday raw:[0,0,1,1,0,0,0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_top_freq_visit_weekday:[3,0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_top_freq_visit_hour:[6,0,1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_hours_holiday:[nh]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_seq_last_week_by_time:[1,0,1,0,0,0,0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_seq_last_week_by_weekday:[0,0,1,1,0,0,0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testLiteIntentServiceBesUserAction(self):
        """test lite intentservice invest will request"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"b4447_idfa_v2", "type":5, "crypto":1, "source":1},'  # idfa
                '{"id":"9EE5CDEAA29D10B31F940C434A447B9D", "type":8, "crypto":3, "source":1},' # baidu_id
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"123460000010429\"},"
                "{\"key\":\"imei\",\"value\":\"863955041439796\"},"
                "{\"key\":\"app_sid\",\"value\":\"appsid1\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}"
                    "]}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"
            }

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1249,1288,1301")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=process_xbox_before_predictor]"
                ".alive", 1)   
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=data_prepare]"
                    ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=smart_bid].plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)

        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "bes_appstore_search_query_limit", "10")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_short", "7")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_long", "30")

        confdict = {
                    "DYNC_enable_bes_device_id_info": 1,
                    "DYNC_enable_intent_user_action":"1",
                    "DYNC_enable_user_action_asp_log":"1",
                    "DYNC_enable_user_action_fea_shift":"1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_lite_intentservice": "1",
                    "DYNC_enable_intentservice": "0",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                },
                "user_profile_response": {
                    "common_profile": {
                        "bes_user_action_info": \
                        "110,0,1,1,0,0,01,0,1,0,0,0,011nhnhnh6,0,13,00,0,1,1,0,0,020230316"\
                         "appsid3110,0,1,1,0,0,01,0,1,0,0,0,011nhnhnh6,0,13,00,0,1,1,0,0,020230316appsid1"
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "set_lite_intent_flow_info_with_deviceIdV2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "begin to parse user_action_info in lite intentservice"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before_parse_user_action, appsid:[appsid1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user_action recv_size:[2], succ_parse_size:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_is_shop:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_days:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_hours:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_days_last_week:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_hours_last_week:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_cur_weekday"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_d1_hours_by_weekday raw:[0,0,1,1,0,0,0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_top_freq_visit_weekday:[3,0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_top_freq_visit_hour:[6,0,1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_hours_holiday:[nh]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_seq_last_week_by_time:[1,0,1,0,0,0,0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_seq_last_week_by_weekday:[0,0,1,1,0,0,0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testLiteIntentServiceOperatorid(self):
        """test lite intentservice invest will request"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"b4447_idfa_v2", "type":5, "crypto":1, "source":1},'  # idfa
                '{"id":"9EE5CDEAA29D10B31F940C434A447B9D", "type":8, "crypto":3, "source":1},' # baidu_id
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"123460000010429\"},"
                "{\"key\":\"imei\",\"value\":\"863955041439796\"},"
                "{\"key\":\"app_sid\",\"value\":\"appsid1\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}"
                    "]}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"
            }

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1249,1288,1301")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=process_xbox_before_predictor]"
                ".alive", 1)   
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=data_prepare]"
                    ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=smart_bid].plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)

        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "bes_appstore_search_query_limit", "10")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_short", "7")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_long", "30")

        confdict = {
                    "DYNC_enable_bes_device_id_info": 1,
                    "DYNC_enable_intent_user_action":"1",
                    "DYNC_enable_user_action_asp_log":"1",
                    "DYNC_enable_user_action_fea_shift":"1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_lite_intentservice": "1",
                    "DYNC_enable_intentservice": "0",
                    "DYNC_enable_parse_operators": "1",
                    "DYNC_enable_parse_operators_lite_intent": "1",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                },
                "user_profile_response": {
                    "common_profile": {
                        "bes_user_action_info": \
                        "110,0,1,1,0,0,01,0,1,0,0,0,011nhnhnh6,0,13,00,0,1,1,0,0,020230316"\
                         "appsid3110,0,1,1,0,0,01,0,1,0,0,0,011nhnhnh6,0,13,00,0,1,1,0,0,020230316appsid1"
                    },
                    "devices": [
                        {"operators": ["中国联通"], "operator_last_tm":[20231031]},
                        {"operators": ["中国联通", "中国移动"], "operator_last_tm":[20231031, 20240102]},
                        ]
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "lite intentservice parse operatores from user_profile_response."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "operator value is [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "operator value is [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "td.operator_id set [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testIntentServiceOperatorid(self):
        """test intentservice invest will request"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"b4447_idfa_v2", "type":5, "crypto":1, "source":1},'  # idfa
                '{"id":"9EE5CDEAA29D10B31F940C434A447B9D", "type":8, "crypto":3, "source":1},' # baidu_id
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"123460000010429\"},"
                "{\"key\":\"imei\",\"value\":\"863955041439796\"},"
                "{\"key\":\"app_sid\",\"value\":\"appsid1\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}"
                    "]}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"
            }

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1249,1288,1301")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=process_xbox_before_predictor]"
                ".alive", 1)   
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=data_prepare]"
                    ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=smart_bid].plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "bes_appstore_search_query_limit", "10")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_short", "7")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_long", "30")

        confdict = {
                    "DYNC_enable_bes_device_id_info": 1,
                    "DYNC_enable_intent_user_action":"1",
                    "DYNC_enable_user_action_asp_log":"1",
                    "DYNC_enable_user_action_fea_shift":"1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_lite_intentservice": "0",
                    "DYNC_enable_intentservice": "1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_parse_operators": "1",
                    "DYNC_enable_parse_operators_lite_intent": "1",
                    "DYNC_enable_add_isp_id": "1",
                    "DYNC_enable_append_isp_id": "1",
                    "DYNC_enable_append_isp_id_to_asplog": "1",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                },
                "user_profile_response": {
                    "common_profile": {
                        "bes_user_action_info": \
                                "110,0,1,1,0,0,01,0,1,0,0,0,011nhnhnh6,0,13,00,0,1,1,0,0,0"\
                        "20230316appsid3110,0,1,1,0,0,01,0,1,0,0,0,011nhnhnh6,0,13,00,0,1,1,0,0,020230316appsid1"
                    },
                    "devices": [
                        {"operators": ["中国联通"], "operator_last_tm":[20231031]},
                        {"operators": ["中国联通", "中国移动"], "operator_last_tm":[20231031, 20240102]},
                        ]
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "set_intent_flow_info_with_deviceIdV2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "begin to parse user_action_info in intentservice"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before_parse_user_action, appsid:[appsid1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user_action recv_size:[2], succ_parse_size:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_user_action set asplog: "\
            "[110,0,1,1,0,0,01,0,1,0,0,0,011nhnhnh6,0,13,00,0,1,1,0,0,020230316appsid3"\
            "110,0,1,1,0,0,01,0,1,0,0,0,011nhnhnh6,0,13,00,0,1,1,0,0,020230316appsid1]"
        exp_str = "begin to parse operators in intentservice"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "operator value is [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "operator value is [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "td.operator_id set [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print set mobile_info[|0|0|1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "as_general_trans_info add isp_id [1] from intent service"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testIntentServiceBesDeviceid(self):
        """test intentservice invest will deviceid"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"b4447_idfa_v2", "type":5, "crypto":1, "source":1},'  # idfa
                '{"id":"9EE5CDEAA29D10B31F940C434A447B9D", "type":8, "crypto":3, "source":1},' # baidu_id
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"123460000010429\"},"
                "{\"key\":\"imei\",\"value\":\"863955041439796\"},"
                "{\"key\":\"app_sid\",\"value\":\"appsid1\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}"
                    "]}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"
            }

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1249,1288,1301")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=process_xbox_before_predictor]"
                ".alive", 1)   
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=data_prepare]"
                    ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=smart_bid].plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "bes_appstore_search_query_limit", "10")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_short", "7")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "days_of_appstore_search_query_long", "30")

        confdict = {
                    "DYNC_enable_bes_device_id_info": 1,
                    "DYNC_enable_intent_user_action":"1",
                    "DYNC_enable_user_action_asp_log":"1",
                    "DYNC_enable_user_action_fea_shift":"1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_lite_intentservice": "0",
                    "DYNC_enable_intentservice": "1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_intent_deviceid": "1",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                },
                "user_profile_response": {
                    "common_profile": {
                        "bes_user_action_info": \
                        "110,0,1,1,0,0,01,0,1,0,0,0,011nhnhnh6,0,13,00,0,1,1,0,0,020230316"\
                         "appsid3110,0,1,1,0,0,01,0,1,0,0,0,011nhnhnh6,0,13,00,0,1,1,0,0,020230316appsid1"
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "set_intent_flow_info_with_deviceId: [123460000010429]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



    def testFcQueryMap(self):
        """test testFcQueryMap"""
        confdict = {
            "src_num": 1,
            "src_id_0": 1378,
            "req_num_0": 1,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": '{"data_type":"feedas","trans_info_list":'\
                    '[{"key":"android_id","value":"test_android_id"},'\
                    '{"key":"device_id","value":"12345678901234567890123456789012"},'\
                    '{"key":"os_version","value":"6.2"},{"key":"mobile_model","value":"MHA-AL00"}]}',
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
                    "DYNC_enable_long_feed_ad_eplay": "1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_enable_lite_intentservice": "1",
                    "DYNC_kaiwu_30day_wise_query":"1",
                    "DYNC_ums_srcids":"1",
                    "DYNC_add_new_intent":"1",
            	    "DYNC_user_search_info": "1",
                    "DYNC_enable_bes_tag_intentserivce":"1",
                    "DYNC_enable_uc2intentserivce": "1",
            	    "DYNC_enable_bes_wise_query_list": "1",
            	    "DYNC_enable_wise_query_list_180day": "1",
	                "DYNC_enable_parse_fc_query_in_lite_intentservice": "1",
	                "DYNC_enable_parse_bes_feed_fc_clk_title": "1",
                    "DYNC_enable_parse_bes_feed_fc_clk_title_lite_intent": "1",
                    "DYNC_enable_hierarchy_store_query_30day":"1",
                    "DYNC_enable_parse_hierarchy_singals": "1",
                    "DYNC_enable_hierarchy_query_180day": "1",
                    "DYNC_enable_parse_bes_appstore_search_query": "1",
                    "DYNC_enable_parse_bes_appstore_search_query_fix": "1",
                    "DYNC_enable_parse_bes_appstore_search_query_lite_intent": "1",
                    "DYNC_enable_user_understand_signal_xbox": "1",
                    "add_adplus_trans_info": "1",
                    "DYNC_ums_srcids":"1",
                    "DYNC_add_user_xbox_center": "1",
                    "DYNC_enable_new_device_to_adplus":"1",
                    "DYNC_enable_new_device_revise_with_gtapplist":"1",
                    "DYNC_enable_new_device_revise_with_query":"1",
                    "DYNC_add_adplus_trans_info":"1",
                    "DYNC_enable_besannq": "1",
                    "DYNC_add_bes_related_field": "1",
                    "DYNC_url_willcard_original_oaid": 1,
                    "DYNC_url_wildcard_oaid": 1,
                    "DYNC_enable_uas": 1,
                    "DYNC_uas_bes_oaid": 1,
                    "DYNC_enable_wangzhuan_feature": 1,
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_bes_device_id_info": 1,
                    "DYNC_enable_clique_graph_use_new_devid": 1,
                    "DYNC_enable_clique_graph_use_similar_users": 1,
                    "DYNC_enable_device_id_ori_type": 1,
                    "DYNC_enable_clique_graph_queryq": 1,

                    "DYNC_enable_bes_assistq_simulation": "1",
                    "DYNC_simulation_pblog": "1",
                    "DYNC_fc_query_map": 1,
                    "DYNC_fc_query_new_quota": 1
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("bda_test")
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
            "behavior_response": {
                "ad_expose_list": [
                    {"cmatch": 545, "advs": [
                        {"ideaid": 9100, "unitid": 100, "is_click": True,
                            "is_eplay": True, "play_time": 5, "video_time": 30},
                        {"ideaid": 9111, "unitid": 111, "is_click": True,
                            "is_eplay": True, "play_time": 29, "video_time": 30},
                        {"ideaid": 9222, "unitid": 222, "is_click": False,
                            "is_eplay": True, "play_time": 0, "video_time": 0}
                    ], "pvs": []},
                    {"cmatch": 672, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True,
                            "is_eplay": True, "play_time": 9, "video_time": 30}
                    ], "pvs": []},
                    {"cmatch": 713, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True,
                            "is_eplay": False, "play_time": 29, "video_time": 30},
                        {"ideaid": 9555, "unitid": 555, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30},
                        {"ideaid": 9666, "unitid": 666, "is_click": False,
                            "is_eplay": True, "play_time": 29, "video_time": 30},
                        {"ideaid": 9777, "unitid": 777, "is_click": True,
                            "is_eplay": True, "play_time": 30, "video_time": 30}
                    ], "pvs": []}],
                    "wise_query_list_180day": {
                        "query_items": [
                            {"query": "wise_query1", "timestamp":1718365200, "score": 111},
                            {"query": "wise_query2", "timestamp":1718364000, "score": 111},
                            {"query": "wise_query3", "timestamp":1718361000, "score": 111},
                            {"query": "wise_query4", "timestamp":1677450000, "score": 111},
                            {"query": "wise_query5", "timestamp":1677450000, "score": 111},
                        ]
                    },
            },
        }
        # 1718365324
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1378].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "user_click_title_days", "180")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")

        dict0 = FcQueryMap()
        dict0.append(**{"query": "wise_query1", "new_query": "haha"})
        dict0.append(**{"query": "wise_query2", "new_query": "haha"})
        dict0.append(**{"query": "wise_query3", "new_query": "xixi"})
        dict0.append(**{"query": "wise_query4", "new_query": "ohoh"})
        self.t.feedas.setReloadFile(FcQueryMap, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "register new label[fc_query_30m] time_diff[1800]",
            "register new label[fc_query_1h] time_diff[3600]",
            "register new label[fc_query_3h] time_diff[10800]",

            "map query[wise_query1]->[haha]",
            "hierarchy_query query[haha] is add in fc_query_30m",
            "hierarchy_query query[haha] is add in fc_query_1h",
            "hierarchy_query query[haha] is add in fc_query_3h",

            "map query[wise_query2]->[haha]",

            "unseek query[wise_query5]",

            "hierarchy_trigger_signals add [1] fc_query_30m",
            "hierarchy_trigger_signals add [1] fc_query_1h",
            "hierarchy_trigger_signals add [2] fc_query_3h",
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
