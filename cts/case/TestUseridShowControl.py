#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: lilongfei02
@copyright: Baidu Inc
@date: 2023.11.01
"""
from lib.feedasmodule.feedas_import import *
import time

class TestUseridShowControl(FeedAsCase):
    """
    user show control
    """
    OWNER = "lilongfei02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """Common Configures"""

        # set bes 

        confdict = {
            "src_num": 1, "src_id_0": 1301, "req_num_0": 3, "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":[{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}]}]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set plugin param value
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=admit].plugin_desc[plugin_name=user_eshow_control_admit].alive", 1)
        # open dict's switch
        confdict = {
                "DYNC_get_enetity_id_from_proxy":"1",
                "DYNC_notice_add_tu_appsid_fix": "1",
                "DYNC_enable_userid_show_control": "1",
                "DYNC_enable_intentservice": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params",
            "userid_show_control_cmatches", "713,672,700,710,797,670,671")

    def testUseridShowControl(self):
        """test UseridShowControl """

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            {"idea_id":111, "unit_id":11, "plan_id":11, "user_id":25829250, "entity_id":11, "bid":1000, "ad_type":4},
            {"idea_id":112, "unit_id":12, "plan_id":12, "user_id":25829250, "entity_id":11, "bid":1000, "ad_type":4},
            {"idea_id":222, "unit_id":22, "plan_id":22, "user_id":49901658, "entity_id":22, "bid":2000, "ad_type":4},
            {"idea_id":221, "unit_id":21, "plan_id":21, "user_id":49901658, "entity_id":22, "bid":2000, "ad_type":4},
            {"idea_id":444, "unit_id":33, "plan_id":33, "user_id":4444, "entity_id":44444, "bid":3000, "ad_type":4}
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        intentservice_stubdata = FeedAsIntentServiceStubData()
        within_24h_show_time = int(time.time() - 24 * 60 * 60 + 100)
        within_24h_click_time = int(time.time() - 24 * 60 * 60 + 200)
        intentservice_data = {
        "behavior_response": {
            "ad_expose_list":[
            {"cmatch":713, "advs":[{"is_expose":True, "eshow_time":within_24h_show_time, 
                "is_click":True, "click_time":within_24h_click_time, 
                "trade1_meg":5430, "feed_ad_interest_tag":"5640", "entity":"ktv", "userid":25829250}]},
            {"cmatch":713, "advs":[{"is_expose":True, "eshow_time":within_24h_show_time, 
                "is_click":True, "click_time":within_24h_click_time, 
                "trade1_meg":5430, "feed_ad_interest_tag":"5640", "entity":"ktv", "userid":25829250}]},
            {"cmatch":713, "advs":[{"is_expose":True, "eshow_time":within_24h_show_time, 
                "is_click":True, "click_time":within_24h_click_time, 
                "trade1_meg":5430, "feed_ad_interest_tag":"5640", "entity":"ktv", "userid":25829250}]},
            {"cmatch":713, "advs":[{"is_expose":True, "eshow_time":within_24h_show_time, 
                "is_click":True, "click_time":within_24h_click_time, 
                "trade1_meg":5430, "feed_ad_interest_tag":"5640", "entity":"ktv", "userid":25829250}]},
            {"cmatch":672, "advs":[{"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, 
                    "is_show":True, "userid":49901658}]},
            {"cmatch":700, "advs":[{"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, 
                    "is_show":True, "userid":32819961}]},
            {"cmatch":700, "advs":[{"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, 
                    "is_show":True, "userid":47961683}]},
            {"cmatch":700, "advs":[{"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, 
                    "is_show":True, "userid":32819970}]}
            ]},
        "user_tag_response":{"union_user_tags":[{"id":111}, {"id":333}]},
        "intent_response":{
            "feed_short_ad_entity_list":[
                {"entity":"1_e802", "type":2, "click":1, "show":2,
                    "conv":3, "click_timestamp":within_24h_click_time, "show_timestamp":within_24h_show_time}
                ]
        }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'user_id[25829250], idea_id[111], show control, delete, ratio'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = 'user_id[25829250], idea_id[112], show control, direct delete'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = 'user_id[49901658], idea_id[221], show control direct remain'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testUseridShowControlNoSameUser(self):
        """test testUseridShowControlNoSameUser """

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            {"idea_id":333, "unit_id":33, "plan_id":33, "user_id":32819961, "entity_id":33, "bid":3000, "ad_type":4},
            {"idea_id":335, "unit_id":35, "plan_id":35, "user_id":32819961, "entity_id":33, "bid":3000, "ad_type":4},
            {"idea_id":444, "unit_id":33, "plan_id":33, "user_id":4444, "entity_id":44444, "bid":3000, "ad_type":4}
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        intentservice_stubdata = FeedAsIntentServiceStubData()
        within_24h_show_time = int(time.time() - 24 * 60 * 60 + 100)
        within_24h_click_time = int(time.time() - 24 * 60 * 60 + 200)
        intentservice_data = {
        "behavior_response": {
            "ad_expose_list":[
            {"cmatch":700, "advs":[{"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, 
                    "is_show":True, "userid":32819961}]}
            ]},
        "user_tag_response":{"union_user_tags":[{"id":111}, {"id":333}]},
        "intent_response":{
            "feed_short_ad_entity_list":[
                {"entity":"1_e802", "type":2, "click":1, "show":2,
                    "conv":3, "click_timestamp":within_24h_click_time, "show_timestamp":within_24h_show_time}
                ]
        }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'user_id[32819961], idea_id[335], show control direct remain'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testUseridShowControlSameUser(self):
        """test testUseridShowControlNoSameUser """

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            {"idea_id":333, "unit_id":33, "plan_id":33, "user_id":32819961, "entity_id":33, "bid":3000, "ad_type":4},
            {"idea_id":335, "unit_id":35, "plan_id":35, "user_id":32819961, "entity_id":33, "bid":3000, "ad_type":4},
            {"idea_id":444, "unit_id":33, "plan_id":33, "user_id":4444, "entity_id":44444, "bid":3000, "ad_type":4}
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        intentservice_stubdata = FeedAsIntentServiceStubData()
        within_24h_show_time = int(time.time() - 24 * 60 * 60 + 100)
        within_24h_click_time = int(time.time() - 24 * 60 * 60 + 200)
        intentservice_data = {
        "behavior_response": {
            "ad_expose_list":[
            {"cmatch":700, "advs":[{"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, 
                    "is_show":True, "userid":47961683}]},
            {"cmatch":700, "advs":[{"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, 
                    "is_show":True, "userid":32819970}]},
            {"cmatch":700, "advs":[{"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, 
                    "is_show":True, "userid":32819970}]}
            ]},
        "user_tag_response":{"union_user_tags":[{"id":111}, {"id":333}]},
        "intent_response":{
            "feed_short_ad_entity_list":[
                {"entity":"1_e802", "type":2, "click":1, "show":2,
                    "conv":3, "click_timestamp":within_24h_click_time, "show_timestamp":within_24h_show_time}
                ]
        }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'user_id[32819961], idea_id[333], show control, delete, ratio'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

