#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: dingchunying
@copyright: Baidu Inc
@date: 2023.09.19
"""
from lib.feedasmodule.feedas_import import *
import time
 
class TestIntentServiceModuleCase(FeedAsCase):
    """
    test intentservice module
    """
    OWNER = "dingchunying"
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
                             '{"key":"os_id","value":"1"}, ' \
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
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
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
 
 
    def testApiAddIOSUnknownGetuiApplist(self):
        """test api intersect getui applist"""
        
        general_trans_data = '{"data_type":"feedas",'\
                        '"trans_info_list":[{"key":"device_id","value":"asdfasdfasdfasdfa123" },'\
                             '{"key":"os_id","value":"1"}, ' \
                             '{"key":"fenrun_1301","value_list":['\
                             '{"key":"tu", "value":"tu1"},'\
                             '{"key":"sdk_v", "value":"4"},'\
                             '{"key":"app_sid", "value":"app_sid1"}]},'\
                             '{"key":"iad", "value":"19"},'\
                             '{"key":"iadex","value":"25"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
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
                    "DYNC_enable_ios_getui_complement": "1",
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
                                    "unknown_days": [3, 7, 15, 30, 2]}
                            ]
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ios_getui_complement", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_getui_add_active_from_intent", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
 
        exp_str = "after merge iad_ex and getui unknown apps in ios iad_id[27]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testAddIOSInvalidGetuiApplist(self):
        """test ios invalid iad_ex with getui applist"""
        
        general_trans_data = '{"data_type":"feedas",'\
                        '"trans_info_list":[{"key":"device_id","value":"asdfasdfasdfasdfa123" },'\
                             '{"key":"os_id","value":"1"}, ' \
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
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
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
                    "DYNC_enable_ios_getui_complement": "1",
                    "DYNC_enable_ios_invalid_getui_complement": "1",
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
                                    "unknown_days": [3, 7, 15, 30, 2]}
                            ]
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ios_getui_complement", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ios_invalid_getui_complement", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_getui_add_active_from_intent", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()
 
        exp_str = "after merge invalid iad_ex and getui apps in ios iad_id[362]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAddIOSAppidMapGetuiApplist(self):
        """test ios appid map to complement iadex applist"""
        
        general_trans_data = '{"data_type":"feedas",'\
                        '"trans_info_list":[{"key":"device_id","value":"asdfasdfasdfasdfa123" },'\
                             '{"key":"os_id","value":"1"}, ' \
                             '{"key":"fenrun_1301","value_list":['\
                             '{"key":"tu", "value":"tu1"},'\
                             '{"key":"sdk_v", "value":"4"},'\
                             '{"key":"app_sid", "value":"app_sid1"}]},'\
                             '{"key":"iad", "value":"19"},'\
                             '{"key":"iadex","value":"25"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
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
                    "DYNC_enable_ios_getui_complement": "1",
                    "DYNC_enable_get_besprofile_activeapp_isin_features": 1,
                    "DYNC_parse_iadid_ex_for_besroiq_model": 1,
                    "DYNC_enable_gt_ios_mapping_appid": "1",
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
                            "appid": [756],
                            "user_vec": {"val": [0.115790, 0.745778, 0.501154]},
                            "items": [
                                {"appid": 756, "idf": 0.3, 
                                    "act_days": [1, 3, 8, 15, 60], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 2]}
                            ]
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ios_getui_complement", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_gt_ios_mapping_appid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_get_besprofile_activeapp_isin_features", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_iadid_ex_for_besroiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_getui_add_active_from_intent", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "map ios appid, pkg_appid:[756], schema_appid:[111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
 
        exp_str = "before append, last appid:[756]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "after append, last appid:[111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "before merge iad_ex and getui unknown apps in ios iad_id[25]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "after merge iad_ex and getui unknown apps in ios iad_id[27]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testMergeWhaleAndIntentservicePhoneLoc(self):
        """test dmp location replace to intent location success"""
        general_trans_data = '{"data_type":"feedas",'\
                        '"trans_info_list":[{"key":"device_id","value":"asdfasdfasdfasdfa123" },'\
                             '{"key":"os_id","value":"1"}, ' \
                             '{"key":"fenrun_1301","value_list":['\
                             '{"key":"tu", "value":"tu1"},'\
                             '{"key":"sdk_v", "value":"4"},'\
                             '{"key":"app_sid", "value":"app_sid1"}]},'\
                             '{"key":"iad", "value":"19"},'\
                             '{"key":"iadex","value":"25"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        confdict = {
            # others
            "DYNC_add_intent_location":"1",
            "DYNC_add_new_intent":"1",
            "DYNC_add_did":"1",
            "DYNC_clear_unused_field":"1",
            "DYNC_add_pa_interest":"1",
            "DYNC_intent_user_locations":"1",

            # mine
            "DYNC_add_getui_iad_ex": "1",
            "DYNC_add_rtabs_iad_ex": "1",
            "DYNC_enable_add_getui_applist": "1",
            "DYNC_enable_rta_add_getui_applist": "1",
            "DYNC_fix_iad_ex": 1,
            "DYNC_add_iad_ex": "1",
            "DYNC_add_new_intent":"1",
            "DYNC_bes_sdkv_to_proxy":"1",
            "DYNC_enable_sdk_access_type_api":"1",
            "DYNC_enable_ios_getui_complement": "1",
            "DYNC_enable_get_besprofile_activeapp_isin_features": 1,
            "DYNC_parse_iadid_ex_for_besroiq_model": 1,
            "DYNC_enable_getui_add_active_from_intent": "1",

            "DYNC_enable_bes_phone_loc_log": "1",
            "DYNC_add_bes_phone_location_adx": "1",
            "DYNC_enable_bes_phone_loc_whale_before_uas": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
            "location_response": {
                "status": "STATUS_OK", 
                "realtime_loc": {
                    "pid": 1, "cid": 23, "did": 111, "place_id": 12, "place_type": 1
                },
                "phone_loc_cid_list": [408]
            },
            "dmp_response": {
                "is_ready_for_bda": True
            },
            "thirdparty_response": {
                "getui": {
                    "attribute": {
                        "items": [{"name": "life", "id": 1}, 
                        {"name": "consume_level", "id": 0}]
                    },
                    "device_info": {
                        "items": [
                            {"name": "mobile_brand", "id": 5},
                            {"name": "mobile_language", "id": 4}
                            # {"name": "mobile_phone_loc", "id": 4093}
                        ]
                    },
                    "interest": {
                        "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                            {"name": "Training_abroad", "weight": 1, "category": "education"}]
                    },
                    "applist": {
                        "appid": [756],
                        "user_vec": {"val": [0.115790, 0.745778, 0.501154]},
                        "items": [
                            {"appid": 756, "idf": 0.3, 
                                "act_days": [1, 3, 8, 15, 60], "notact_days": [3, 7, 15, 30, 90], 
                                "unknown_days": [3, 7, 15, 30, 2]}
                        ]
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


        exp_str = "get uas pid: [2], cid: [408]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes phone loc pid[2], cid[408], source[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_phone_loc set asplog: [2||408||1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "as_general_trans_info add bes_mobilephone_pid [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

