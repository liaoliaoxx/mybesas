#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: liuliu08
@copyright: Baidu Inc
@date: 2017.08.01
"""
from lib.feedasmodule.feedas_import import *
import time

class TestDeviceFilter(FeedAsCase):
    """
    device filter
    """
    OWNER = "liuliu08"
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
            "gid_conf[gid=72].stra_desc[name=filter].plugin_desc[plugin_name=bes_device_filter].alive", 1)
        # open dict's switch
        confdict = {
                "DYNC_notice_add_tu_appsid_fix": "1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        # reset dict
        bes_device_filter_dict = BesDeviceFilterDict()
        # current device_type is 3
        bes_device_filter_dict.append(**{"user_id":1111, "bes_device_type":"3", "is_valid":"0"}) #1111 no
        bes_device_filter_dict.append(**{"user_id":2222, "bes_device_type":"3", "is_valid":"1"}) #2222 yes
        bes_device_filter_dict.append(**{"user_id":3333, "bes_device_type":"2", "is_valid":"1"}) #3333 no
        self.t.feedas.setReloadFile(BesDeviceFilterDict, bes_device_filter_dict)
        
        
        # set bes 
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1111, "bid":1000, "ad_type":4}, #no is_valid = 0
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2222, "bid":2000, "ad_type":4}, #yes hit dict
                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3333, "bid":3000, "ad_type":4}, #no device type is incorrect
                {"idea_id":4444, "unit_id":333, "plan_id":33, "user_id":4444, "bid":3000, "ad_type":4}] #no  not hit dict
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
    def testDeviceFilter(self):
        """test device filter"""
        # set request 1408-794-72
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
        
        exp_str = "bes_device_filter current device is [3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "bes_device_filter seek user_id[1111], device_type[3], is_valid[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_device_filter seek user_id[2222], device_type[3], is_valid[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_device_filter seek user_id[3333], device_type[2], is_valid[1]"  #should not hit
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "bes_device_filter in filter user_id[2222], device_type[3], is_valid[1]" #remove 2222
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_device_filter in filter user_id[1111], device_type[3], is_valid[0]" #remove 1111 no
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_device_filter in filter user_id[3333], device_type[2], is_valid[1]" #remove 3333 no
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_device_filter in filter user_id[4444], device_type[3], is_valid[1]" #remove 4444 no
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testDeviceFilterIsEmpty(self):
        """test device filter"""
        # set request 1408-794-72
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"bes_device_type","value":""},' \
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
        
        exp_str = "bes_device_filter current device is [0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testDeviceFilterIsNone(self):
        """test device filter"""
        # set request 1408-794-72
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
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
        
        exp_str = "bes_device_filter current device is [0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
