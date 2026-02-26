#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: suxianshuai
@copyright: Baidu Inc
@date: 2020.10.27
"""
from lib.feedasmodule.feedas_import import *
import time

class TestIntentServiceModuleCase(FeedAsCase):
    """
    test intentservice module
    """
    OWNER = "suxianshuai"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置

        general_trans_data = '{"data_type":"feedas",'\
                        '"trans_info_list":[{"key":"device_id","value":"asdfasdfasdfasdfa123" },'\
                             '{"key":"os_id","value":"2"}, ' \
                             '{"key":"fenrun_1301","value_list":['\
                             '{"key":"tu", "value":"tu1"},'\
                             '{"key":"sdk_v", "value":"4"},'\
                             '{"key":"app_sid", "value":"app_sid1"}]},'\
                        '{"key":"iadex","value":"3,3"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:2;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"
            }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                "DYNC_enable_intentservice":"1",
                "DYNC_intentservice_entity":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_intentservice", "1")

        # tuappsid whitelist
        tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        tuappsid_whitelist_dict.append(**{"cmatch":700, "tu":"[\ttu1\ttu2\t]", "appsid": "[\tappdis1\tappsid2\t]"})
        self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)



    def testRtaIadexGetui(self):
        """test IntentServiceWithEntity"""
        
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:2;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                    "DYNC_add_getui_iad_ex": "1",
                    "DYNC_enable_add_getui_applist": "1",
                    "DYNC_add_getui_iad_ex": "1",
                    "DYNC_fix_iad_ex": 1,
                    "DYNC_add_iad_ex": "1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_bes_sdkv_to_proxy":"1",
                    "DYNC_enable_sdk_access_type_api":"1"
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
                            "appid": [111, 222, 333]    
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_sdkv_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_resize_iadex_len", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sdk_access_type_api", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "proxy api iadex merge getui  and xiutan after iad_id[15]"#Binary system[1111]
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testFixIadExListSize(self):
        """test fix iad_ex list size"""
        
        general_trans_data = '{"data_type":"feedas",'\
                        '"trans_info_list":[{"key":"device_id","value":"asdfasdfasdfasdfa123" },'\
                             '{"key":"os_id","value":"2"}, ' \
                             '{"key":"fenrun_1301","value_list":['\
                             '{"key":"tu", "value":"tu1"},'\
                             '{"key":"sdk_v", "value":"4"},'\
                             '{"key":"app_sid", "value":"app_sid1"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:2;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                    "DYNC_add_getui_iad_ex": "1",
                    "DYNC_enable_add_getui_applist": "1",
                    "DYNC_add_getui_iad_ex": "1",
                    "DYNC_fix_iad_ex": 1,
                    "DYNC_add_iad_ex": "1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_bes_sdkv_to_proxy":"1",
                    "DYNC_enable_sdk_access_type_api":"1"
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
                            "appid": [111, 222, 333]    
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_sdkv_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_resize_iadex_len", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_fix_iad_ex_list_size", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sdk_access_type_api", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "proxy before resize, size[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testUseIadidFixIadex(self):
        """test use iad_id fix iad_ex"""
        
        general_trans_data = '{"data_type":"feedas",'\
                        '"trans_info_list":[{"key":"device_id","value":"asdfasdfasdfasdfa123" },'\
                             '{"key":"os_id","value":"2"}, ' \
                             '{"key":"fenrun_1301","value_list":['\
                             '{"key":"tu", "value":"tu1"},'\
                             '{"key":"sdk_v", "value":"4"},'\
                             '{"key":"app_sid", "value":"app_sid1"}]},'\
                             '{"key":"iad", "value":"123"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:2;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                    "DYNC_add_getui_iad_ex": "1",
                    "DYNC_enable_add_getui_applist": "1",
                    "DYNC_add_getui_iad_ex": "1",
                    "DYNC_fix_iad_ex": 1,
                    "DYNC_add_iad_ex": "1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_bes_sdkv_to_proxy":"1",
                    "DYNC_enable_sdk_access_type_api":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_sdkv_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_resize_iadex_len", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_iad_id_to_fix_iad_ex", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sdk_access_type_api", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "iad_ex_list add iad_id, iad_ex[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testApiNotAddGetuiApplist(self):
        """test api not add getui applist"""
        
        general_trans_data = '{"data_type":"feedas",'\
                        '"trans_info_list":[{"key":"device_id","value":"asdfasdfasdfasdfa123" },'\
                             '{"key":"os_id","value":"2"}, ' \
                             '{"key":"fenrun_1301","value_list":['\
                             '{"key":"tu", "value":"tu1"},'\
                             '{"key":"sdk_v", "value":"4"},'\
                             '{"key":"app_sid", "value":"app_sid1"}]},'\
                             '{"key":"iad", "value":"0"},'\
                             '{"key":"iadex","value":"3,3"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:2;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                    "DYNC_add_getui_iad_ex": "1",
                    "DYNC_enable_add_getui_applist": "1",
                    "DYNC_fix_iad_ex": 1,
                    "DYNC_add_iad_ex": "1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_bes_sdkv_to_proxy":"1",
                    "DYNC_enable_sdk_access_type_api":"1"
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_sdkv_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_resize_iadex_len", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_api_not_add_getui_applist", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sdk_access_type_api", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "os_id[2], sdk_v[4], src_id[1301], is_api_strategy[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "api not add getui applist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "api not add getui applist or api intersect getui applist, do nothing"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testApiJustUseGetuiApplist(self):
        """test api just user getui applist"""
        
        general_trans_data = '{"data_type":"feedas",'\
                        '"trans_info_list":[{"key":"device_id","value":"asdfasdfasdfasdfa123" },'\
                             '{"key":"os_id","value":"2"}, ' \
                             '{"key":"fenrun_1301","value_list":['\
                             '{"key":"tu", "value":"tu1"},'\
                             '{"key":"sdk_v", "value":"4"},'\
                             '{"key":"app_sid", "value":"app_sid1"}]},'\
                             '{"key":"iad", "value":"123"},'\
                             '{"key":"iadex","value":"9,9"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:2;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                    "DYNC_add_getui_iad_ex": "1",
                    "DYNC_enable_add_getui_applist": "1",
                    "DYNC_fix_iad_ex": 1,
                    "DYNC_add_iad_ex": "1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_bes_sdkv_to_proxy":"1",
                    "DYNC_enable_sdk_access_type_api":"1"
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
                            "appid": [111, 222, 333]    
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_sdkv_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_resize_iadex_len", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_api_just_use_getui_applist", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sdk_access_type_api", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "os_id[2], sdk_v[4], src_id[1301], is_api_strategy[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "api just use getui applist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "api just use getui applist, set iad_id[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testApiIntersectGetuiApplist(self):
        """test api intersect getui applist"""
        
        general_trans_data = '{"data_type":"feedas",'\
                        '"trans_info_list":[{"key":"device_id","value":"asdfasdfasdfasdfa123" },'\
                             '{"key":"os_id","value":"2"}, ' \
                             '{"key":"fenrun_1301","value_list":['\
                             '{"key":"tu", "value":"tu1"},'\
                             '{"key":"sdk_v", "value":"4"},'\
                             '{"key":"app_sid", "value":"app_sid1"}]},'\
                             '{"key":"iad", "value":"19"},'\
                             '{"key":"iadex","value":"25,25"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:2;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                    "DYNC_add_getui_iad_ex": "1",
                    "DYNC_enable_add_getui_applist": "1",
                    "DYNC_fix_iad_ex": 1,
                    "DYNC_add_iad_ex": "1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_bes_sdkv_to_proxy":"1",
                    "DYNC_enable_sdk_access_type_api":"1"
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
                            "appid": [111, 222, 333]    
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_sdkv_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_resize_iadex_len", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_api_intersect_getui_applist", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sdk_access_type_api", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "os_id[2], sdk_v[4], src_id[1301], is_api_strategy[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes api add getui iad before: iad_id[19]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "api intersect getui applist, iad_id[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "add getui iadex after:td.aspreq_data.iad_ex_list[0]:[9]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testApiGetuiApplistFirst(self):
        """test ApiGetuiApplistFirst"""
        
        general_trans_data = '{"data_type":"feedas",'\
                        '"trans_info_list":[{"key":"device_id","value":"asdfasdfasdfasdfa123" },'\
                             '{"key":"os_id","value":"2"}, ' \
                             '{"key":"fenrun_1301","value_list":['\
                             '{"key":"tu", "value":"tu1"},'\
                             '{"key":"sdk_v", "value":"4"},'\
                             '{"key":"app_sid", "value":"app_sid1"}]},'\
                             '{"key":"iad", "value":"19"},'\
                             '{"key":"iadex","value":"25,25"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:2;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                    "DYNC_add_getui_iad_ex": "1",
                    "DYNC_enable_add_getui_applist": "1",
                    "DYNC_fix_iad_ex": 1,
                    "DYNC_add_iad_ex": "1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_bes_sdkv_to_proxy":"1",
                    "DYNC_enable_sdk_access_type_api":"1"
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
                            "appid": [111, 222, 333]    
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_sdkv_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_resize_iadex_len", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_api_getui_applist_first", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sdk_access_type_api", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "os_id[2], sdk_v[4], src_id[1301], is_api_strategy[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "proxy api getui applist first, before iad_ex_list[0]:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "proxy api getui applist first, after iad_ex_list[0]:[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "proxy api getui applist first, modify iad_id[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAddAndroidInvalidGetuiApplist(self):
        """test api just user getui applist"""
        
        general_trans_data = '{"data_type":"feedas",'\
                        '"trans_info_list":[{"key":"device_id","value":"asdfasdfasdfasdfa123" },'\
                             '{"key":"os_id","value":"2"}, ' \
                             '{"key":"fenrun_1301","value_list":['\
                             '{"key":"tu", "value":"tu1"},'\
                             '{"key":"sdk_v", "value":"4"},'\
                             '{"key":"app_sid", "value":"app_sid1"}]},'\
                             '{"key":"iad", "value":"19"},'\
                             '{"key":"iadex","value":"360"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:2;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                    "DYNC_add_getui_iad_ex": "1",
                    "DYNC_enable_add_getui_applist": "1",
                    "DYNC_fix_iad_ex": 1,
                    "DYNC_add_iad_ex": "1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_bes_sdkv_to_proxy":"1",
                    "DYNC_enable_sdk_access_type_api":"1",
                    "DYNC_enable_getui_add_active_from_intent": "1"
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
                            "appid": [111],
                            "user_vec": {"val": [0.115790, 0.745778, 0.501154]},
                            "items": [
                                {"appid": 111, "idf": 0.3, 
                                    "act_days": [1, 3, 8, 15, 60], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 7]}
                            ]
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_sdkv_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_resize_iadex_len", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_getui_add_active_from_intent", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_android_invalid_getui_complement", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sdk_access_type_api", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "after merge iad_ex and getui unknown apps in android iad_id[362]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
