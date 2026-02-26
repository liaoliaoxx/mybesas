#! /usr/bin/env python:
# -*- coding: gbk -*-
"""
@author: jianghaohao
@copyright: Baidu Inc
@date: 2018.10.26
"""
from lib.feedasmodule.feedas_import import *

import time

class TestGeed(FeedAsCase):
    """ TestGeed """

    OWNER = "jianghaohao"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ["testGeedBesForceOccupyCpc", "testGeedNoOccupyCpc", "testShowMonitor", "testShowMonitor_1",
            "testShowMonitor_2"] # TODO: need fix

    def setUp(self):
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"refresh_req_num\",\"value\":\"30\"},"
                "{\"key\":\"gd_extra_info\",\"value\":\"{\\\"gd_order_freq\\\":\\\"22279\\\",\\\"gd_trade_freq\\\":\\\"64\\\"}\"},"
                "{\"key\":\"go_gd\", \"value\":\"1\"}]}",
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.setGflag("enable_geed", "yes")

    def testGeedNoOccupyCpc(self):
        """
        testGeedNoOccupyCpc
        """
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"news_attention\",\"value\":\"qiche\"},"
                "{\"key\":\"passport_user_id_ums\",\"value\":\"1234567890\"},"
                "{\"key\":\"go_gd\", \"value\":\"1\"}]}",
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_enable_geed": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        feedproxydata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":111, "ad_type":188},
                  {"idea_id":222, "ad_type":188},
                  {"idea_id":333, "ad_type":2000, "gd_src_id":1092},
                  {"idea_id":444, "ad_type":2000, "gd_src_id":1092}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "feedproxy gd advlist, advlist.size:2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before merge geed, src_id=[1092] show_advlist size=[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "geed merge adv to src_id[1092] adv[333]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "geed merge adv to src_id[1092] adv[444]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after merge geed, src_id=[1092] show_advlist size=[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "res=(4,)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))

    def testAddGeedBes(self):
        """
        testAddGeedExtInfo
        """
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"gd_extra_info\",\"value\":\"{\\\"ext_info\\\":\\\"ext_info_info\\\"}\"},"
                "{\"key\":\"go_gd\", \"value\":\"1\"}]}",
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_enable_geed": "1",
                    "DYNC_geed_bes": "1",
                    "DYNC_add_geed_ext_info":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info",
               "src_infos[src_id=1288].product_type",
               "5")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "geed to bes flow type"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testGeedBesForceOccupyCpc(self):
        """
        testGeedBesForceOccupyCpc
        """
        mt_group = "[{'mt':'16515','size_group':[{'width':'1140','height':'640'}, \
                {'width':'960','height':'640'}]}, \
                {'mt':'3176','size_group':[{'width':'300','height':'200'},\
                {'width':'200','height':'100'}]}, \
                {'mt':'3177','size_group':[{'width':'300','height':'200'},\
                {'width':'200','height':'100'}]} ]"
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"go_gd","value":"1"},' \
                '{"key":"mt_group","value":"%s"} ]}' % (mt_group)
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_enable_geed": "1",
                    "DYNC_geed_bes": "1",
                    "DYNC_add_mt_whitelist_new":"1",
                    "DYNC_mt_mulit_size_info":"1",
                    "DYNC_feedproxy_switch":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info",
               "src_infos[src_id=1288].product_type",
               "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1288].gid",
                "43")
        feedproxydata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":111, "ad_type":188},
                  {"idea_id":222, "ad_type":188},
                  {"idea_id":333, "ad_type":2000, "gd_src_id":1288}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "geed ad adv to src_id[1288] adv[333]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "geed occupy adv to src_id[1288] delete_num[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "gd_res=1"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))

    def testNewGoGd1(self):
        """
        testNewGoGd1
        """
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"gd_extra_info\",\"value\":\"{\\\"ext_info\\\":\\\"ext_info_info\\\"}\"},"
                "{\"key\":\"go_gd\", \"value\":\"0\"}]}",
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_enable_geed": "1",
                    "DYNC_geed_bes": "1",
                    "DYNC_new_go_gd": "1",
                    "DYNC_add_geed_ext_info":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info",
               "src_infos[src_id=1288].product_type",
               "5")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "geed not to gd"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testNewGoGd2(self):
        """
        testNewGoGd2
        """
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"gd_extra_info\",\"value\":\"{\\\"ext_info\\\":\\\"ext_info_info\\\"}\"},"
                "{\"key\":\"go_gd\", \"value\":\"1\"}]}",
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_enable_geed": "1",
                    "DYNC_geed_bes": "1",
                    "DYNC_new_go_gd": "1",
                    "DYNC_add_geed_ext_info":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info",
               "src_infos[src_id=1288].product_type",
               "5")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "geed to bes flow type"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testShowMonitor(self):
        """
        testShowMonitor
        """
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"news_attention\",\"value\":\"qiche\"},"
                "{\"key\":\"passport_user_id_ums\",\"value\":\"1234567890\"},"
                "{\"key\":\"go_gd\", \"value\":\"1\"}]}",
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_enable_monitor_bsroiq_as_asroiq_ratio": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        feedproxydata = FeedAsFeedProxyStubData() 
        update = [
            # level 4 unitid
            {"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 4,
             "idea_id": 1, "bid": 300, "bid_type": 3, "ocpc_level":2,
             "ocpc_bid":15000, "roi_q_value":80000, "trans_type": 1},
            {"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 4,
             "idea_id": 30033, "bid": 300, "bid_type": 3, "ocpc_level":2,
             "ocpc_bid": 15000, "roi_q_value": 80000, "trans_type": 1}
                  ]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "show_adv_to_bvar, true"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "show_adv_bsroiq_as_asroiq, bq: [0], aq: [0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "show_adv_bsroiq_as_asroiq, false"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testShowMonitor_1(self):
        """
        testShowMonitor
        """
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"news_attention\",\"value\":\"qiche\"},"
                "{\"key\":\"passport_user_id_ums\",\"value\":\"1234567890\"},"
                "{\"key\":\"go_gd\", \"value\":\"1\"}]}",
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_enable_monitor_bsroiq_as_asroiq_ratio": "1",
                    "DYNC_enable_media_id_substituting":"1" }
        self.t.feedas.setConfsValue("switches", **confdict)

        feedproxydata = FeedAsFeedProxyStubData() 
        update = [
            # level 4 unitid
            {"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 4,
             "idea_id": 1, "bid": 300, "bid_type": 3, "ocpc_level":2,
             "ocpc_bid":15000, "roi_q_value":80000, "trans_type": 1},
            {"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 4,
             "idea_id": 30033, "bid": 300, "bid_type": 3, "ocpc_level":2,
             "ocpc_bid": 15000, "roi_q_value": 80000, "trans_type": 1}
                  ]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        # set feed dict stub
        media_id_mapping_dict = MediaIdMappingDict()
        media_id_mapping_dict.append(**{"wosid":0, "userid": 1, "cur_media_id": 0, \
                                    "tu": "*", "media_id_list": "1000,1001,1002,1003,1004,1005", \
                                                        "probability": "0.0,0.0,0.0,0.0,0.0,1.0"})
        self.t.feedas.setReloadFile(MediaIdMappingDict, media_id_mapping_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "media_id: src_id[1092] userid[1] cur_media_id[0] media_id[1005]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set asplog media_id[1092]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testShowMonitor_2(self):
        """
        testShowMonitor
        """
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"news_attention\",\"value\":\"qiche\"},"
                "{\"key\":\"passport_user_id_ums\",\"value\":\"1234567890\"},"
                "{\"key\":\"go_gd\", \"value\":\"1\"}]}",
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_media_id_mapping_by_userid": "1",
                    "DYNC_media_id_update_in_asp":"1" }
        self.t.feedas.setConfsValue("switches", **confdict)

        feedproxydata = FeedAsFeedProxyStubData() 
        update = [
            # level 4 unitid
            {"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 4,
             "idea_id": 1, "bid": 300, "bid_type": 3, "ocpc_level":2,
             "ocpc_bid":15000, "roi_q_value":80000, "trans_type": 1},
            {"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 4,
             "idea_id": 30033, "bid": 300, "bid_type": 3, "ocpc_level":2,
             "ocpc_bid": 15000, "roi_q_value": 80000, "trans_type": 1}
                  ]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        # set feed dict stub
        media_id_mapping_dict = MediaIdMappingDict()
        media_id_mapping_dict.append(**{"wosid":0, "userid": 1, "cur_media_id": 0, \
                                    "tu": "*", "media_id_list": "1000,1001,1002,1003,1004,1005", \
                                                        "probability": "0.0,0.0,0.0,0.0,0.0,1.0"})
        self.t.feedas.setReloadFile(MediaIdMappingDict, media_id_mapping_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "media_id_replace in asp: from cur_media_id[0] to media_id[1005]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set asplog media_id[1092]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
