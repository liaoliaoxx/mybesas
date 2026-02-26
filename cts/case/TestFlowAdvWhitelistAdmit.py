#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: gaoyinglei
@copyright: Baidu Inc
@date: 2023.10.27
"""
from lib.feedasmodule.feedas_import import *
import time

class TestFlowAdvWhitelistAdmit(FeedAsCase):
    """
    flow adv whitelist admit
    """
    OWNER = "gaoyinglei"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """Common Configures"""
        # set plugin param value
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 72)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=72].stra_desc[name=admit].plugin_desc[plugin_name=flow_adv_whitelist_admit].alive", 1)
        # open dict's switch
        confdict = {
                "DYNC_get_enetity_id_from_proxy":"1",
                "DYNC_notice_add_tu_appsid_fix": "1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set bes 
        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1111, "entity_id":11111, "bid":1000, "ad_type":4},
            {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2222, "entity_id":22222, "bid":2000, "ad_type":4},
            {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3333, "entity_id":33333, "bid":3000, "ad_type":4},
            {"idea_id":4444, "unit_id":333, "plan_id":33, "user_id":4444, "entity_id":44444, "bid":3000, "ad_type":4}
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
    def testTuAdvWhitelistAdmit(self):
        """test tu adv whitelist admit"""

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"bes_device_type","value":"3"},' \
                '{"key":"app_sid", "value":"test_app_sid_9999"},' \
                '{"key":"tu", "value":"test_tu_9999"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1408,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                "wnettype:2;ua:hewu_ua_11;" \
                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        # test adv filter
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "app_sid[test_app_sid_9999] tu[test_tu_9999] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "app_sid[test_app_sid_9999] tu[test_tu_9999] entity_id_new[33333] user_id[3333] not in dict, delete"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAppsidAdvWhitelistAdmit(self):
        """test appsid adv whitelist admit"""

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"bes_device_type","value":"3"},' \
                '{"key":"app_sid", "value":"test_app_sid_9999"},' \
                '{"key":"tu", "value":"test_tu_8888"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1408,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                "wnettype:2;ua:hewu_ua_11;" \
                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        # test adv filter
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "app_sid[test_app_sid_9999] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "app_sid[test_app_sid_9999] tu[0] entity_id_new[33333] user_id[3333] not in dict, delete"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testNoAdvWhitelistAdmit(self):
        """test no adv whitelist admit"""

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"bes_device_type","value":"3"},' \
                '{"key":"app_sid", "value":"test_app_sid_7777"},' \
                '{"key":"tu", "value":"test_tu_7777"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1408,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                "wnettype:2;ua:hewu_ua_11;" \
                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        # test adv filter
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "app_sid[test_app_sid_7777] tu[test_tu_7777] not in dict, return"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
