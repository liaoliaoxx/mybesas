#!/usr/bin/env python
# -*- coding: gbk -*-
"""
test_region_bid
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBidByRegion(FeedAsCase):
    """
    TestBidByRegion
    """
    OWNER = "lvzhihao"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ 
        quanju
        """
        confdict = {
                "DYNC_notice_add_tu_appsid_fix":"1",
                "DYNC_add_bes_level": "1",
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
                "DYNC_fix_upin_wise_dt_use_uas":"1",
                "DYNC_uas_by_intent":"1",
                "DYNC_set_as_product_type":"1",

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
                "DYNC_enable_bes_phone_loc_whale_before_uas": "1"
        }

        self.t.feedas.setConfsValue("switches", **confdict)

        self.update = [
            {"user_id":100001, "winfo_id":100001, "idea_id":100001, "mt_id":3176, "bid":10000, },
            {"user_id":100002, "winfo_id":100002, "idea_id":100002, "mt_id":3176, "bid":5000, },
            {"user_id":100003, "winfo_id":100003, "idea_id":100003, "mt_id":3176, "bid":2000, },
        ]

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 44)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1301].gid", 44)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1301].product_type", 5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=adjust_bid_by_region].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=adjust_bid_by_region_operator].alive", 1)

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

        # qingqiu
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
                    "{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}"
                "]}"
            "]}",
            "adx_req_trans": "{\"id\":\"123\","
                "\"is_intent_feature\":false,"
                "\"is_intent_prefetch\":true"
            "}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


    def test_region_operator_bid(self):
        """
        test_region_bid
        """

        confdict = {
                    "DYNC_enable_bes_device_id_info": 1,
                    "DYNC_enable_intent_user_action":"1",
                    "DYNC_enable_user_action_asp_log":"1",
                    "DYNC_enable_user_action_fea_shift":"1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_lite_intentservice": "1",
                    "DYNC_enable_intentservice": "1",
                    "DYNC_enable_parse_operators": "1",
                    "DYNC_enable_parse_operators_lite_intent": "1",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)



        # tuappsid whitelist
        tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        tuappsid_whitelist_dict.append(
                **{"cmatch":713, "tu":"[\ttu1\t]", "appsid": "[\tappsid1\t]"})
        self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)

        self._setup_intentservice_stub()
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        # set dict
        dict1 = BidByRegionOperatorDict()
        dict1.append(**{"user_id":100001, 
                        "type_tag":2, "cmatch":713, "app_sid":"appsid1", \
                        "tu":"tu1", "pid":"2", "bes_operator":"1", "bid_ratio":1.5, "bid_delta":10})
        self.t.feedas.setReloadFile(BidByRegionOperatorDict, dict1)

        # dict1 = BidByRegionDict()
        # dict1.append(**{"user_id":100001, 
        #                 "type_tag":2, "cmatch":713, "app_sid":"appsid1", "tu":"tu1", "pid":2, "bid_ratio":1.5})
        # self.t.feedas.setReloadFile(BidByRegionDict, dict1)

        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(self.update), self.update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # exp_strs = [
        #     "adjust_bid_by_region_operator",
        #     "use new_merged_phone_loc_pid [2]",
        #     "use new_merged_phone_loc_pid and gps_pid [2]",
        #     "bid_ratio_max [10.0], bid_ratio_min [0.1]",
        #     "use operator_tag [1]",
        #     "region_operator_bid_ratio[1.50]",
        #     "after region operator adjust ratio : adv[100001] before_bid[10000] after_bid[15000]"
        # ]
        # for exp_str in exp_strs:
        #     AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adjust_bid_by_region_operator"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "use pid_tag_one [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "use pid_tag_two [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "use operator_tag [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "bid_ratio_max [10.0], bid_ratio_min [0.1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))        
        exp_str = "region_operator_bid_ratio[1.50], bid_delta[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "after region operator adjust ratio : adv[100001] before_bid[10000] after_bid[15015]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 

        

    def _setup_intentservice_stub(self):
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


