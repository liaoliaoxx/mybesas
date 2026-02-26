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


    def testIntentServiceWithGetui(self):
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
                    "DYNC_enable_add_getui_applist": "1",
                    "DYNC_add_new_intent":"1"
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
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "getui_add_iad"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add getui iad before: iad_id[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "chage iad_id by getui applist: bid[1] appid[111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "chage iad_id by getui applist: bid[2] appid[222]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "chage iad_id by getui applist: bid[3] appid[333]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add getui iad after: iad_id[15]"#Binary system[1111]
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "getui applist flag is [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "getui applist num is [3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "getui=0|0|1|0|0|3"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))


    def testGetuiApplistFlagAsplog(self):
        """testGetuiApplistFlagAsplog"""
        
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
                    "DYNC_enable_add_getui_applist": "1",
                    "DYNC_add_new_intent":"1",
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
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "im_res_print:getui_applist_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
