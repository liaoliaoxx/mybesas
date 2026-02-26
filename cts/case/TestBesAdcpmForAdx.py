#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: liupeisen
@copyright: Baidu Inc
@date: 2019.09.03
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesAdcpmForAdx(FeedAsCase):
    """
    TestBesAdcpmForAdx
    """
    OWNER = "liupeisen"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                            "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                            "{\"key\":\"fenrun_1288\", \"value_list\":["
                            "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
			    "{\"key\":\"fc_mt_whitelist\", \"value_list\":["
			    "{\"key\":\"mt_whitelist_id_1\", \"value\":\"3177\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_3\", \"value\":\"3176\"}]},"
                            "{\"key\":\"pic_width\",\"value\":\"800\"},"
                            "{\"key\":\"pic_height\", \"value\":\"120\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info",
               "src_infos[src_id=1288].product_type",
               "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1288].gid",
                "43")

    def testAdcpm(self):
        """test adcpm for adx"""


        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_adcpm_for_adx].alive", 1)

        confdict = {#"DYNC_monitor_url_add_media_id":"1",
                    #"DYNC_enable_uas":"1",
                    "DYNC_notice_add_tu_appsid_fix": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            {"idea_id":1, "user_id":1, "plan_id":1, "unit_id":1, "bid":100, "q_value":32},  
            {"idea_id":2, "user_id":2, "plan_id":2, "unit_id":2, "bid":200, "q_value":200},
            {"idea_id":3, "user_id":3, "plan_id":3, "unit_id":3, "bid":300, "q_value":0}, 
            {"idea_id":4, "user_id":4, "plan_id":4, "unit_id":4, "bid":300, "q_value":0},
            {"idea_id":5, "user_id":5, "plan_id":5, "unit_id":5, "bid":300, "q_value":0}, 
            {"idea_id":6, "user_id":6, "plan_id":6, "unit_id":6, "bid":300, "q_value":0} 
        ] 
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feed dict stub
        #bes_adcpm_for_adx = BesAdcpmForAdx()
        #bes_adcpm_for_adx.append(**{"tu_ideaid": "1288_tu_1", "eshow": 2000, "ratio": 0.5, "std": 0.8})
        #bes_adcpm_for_adx.append(**{"tu_ideaid": "1288_tu_2", "eshow": 100, "ratio": 0.8, "std": 0.7})
        #bes_adcpm_for_adx.append(**{"tu_ideaid": "1288_tu_3", "eshow": 10, "ratio": 0.2, "std": 0.3})
        #bes_adcpm_for_adx.append(**{"tu_ideaid": "1288_tu_4"})
        ##bes_adcpm_for_adx.append(**{"tu_ideaid": "test_tu_3"})
        #self.t.feedas.setReloadFile(BesAdcpmForAdx, bes_adcpm_for_adx)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        ## case1 : can found in dict, eshow enough, sdt ok, adcpm = (1-ratio) x 1.0 
        exp_str = "tu_ideaid[1288_tu_1] get eshow[2000], ratio[0.500000], std[0.800000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu_ideaid[1288_tu_1] final ad_cpm_ratio is [0.500000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ## case2 : can found in dict, eshow enough, sdt not ok, adcpm = (1-ratio) x random 
        exp_str = "tu_ideaid[1288_tu_2] get eshow[100], ratio[0.800000], std[1.500000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "std is not ok, generate a random number"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ## case3 : can found in dict, eshow not enough, ratio is max 
        exp_str = "tu_ideaid[1288_tu_3] get eshow[10], ratio[0.200000], std[0.500000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu_ideaid[1288_tu_3] eshow is not enough, ad_cpm_ratio is [1.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ## case4 : final ad_cpm_ratio is max
        exp_str = "tu_ideaid[1288_tu_4] get eshow[500], ratio[-1.000000], std[0.100000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu_ideaid[1288_tu_4] final ad_cpm_ratio is [1.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ## case5 : ad_cpm_ratio is min
        exp_str = "tu_ideaid[1288_tu_5] get eshow[1000], ratio[2.200000], std[0.100000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu_ideaid[1288_tu_5] final ad_cpm_ratio is [0.200000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ## case6 : can not found!
        exp_str = "tu_ideaid[1288_tu_6] not found in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAdcpmParams(self):
        """test adcpm with params for adx"""

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_adcpm_for_adx].plugin_params.min_eshow", 200)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_adcpm_for_adx].plugin_params.max_std", 0.9)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_adcpm_for_adx].plugin_params.min_ad_cpm_ratio", 0.1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_adcpm_for_adx].plugin_params.max_ad_cpm_ratio", 0.8)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_adcpm_for_adx].alive", 1)

        confdict = {#"DYNC_monitor_url_add_media_id":"1",
                    #"DYNC_enable_uas":"1",
                    "DYNC_notice_add_tu_appsid_fix": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            {"idea_id":1, "user_id":1, "plan_id":1, "unit_id":1, "bid":100, "q_value":32},  
            {"idea_id":2, "user_id":2, "plan_id":2, "unit_id":2, "bid":200, "q_value":200},
            {"idea_id":3, "user_id":3, "plan_id":3, "unit_id":3, "bid":300, "q_value":0}, 
            {"idea_id":4, "user_id":4, "plan_id":4, "unit_id":4, "bid":300, "q_value":0}, 
            {"idea_id":5, "user_id":5, "plan_id":5, "unit_id":5, "bid":300, "q_value":0} 
        ] 
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feed dict stub
        #bes_adcpm_for_adx = BesAdcpmForAdx()
        #bes_adcpm_for_adx.append(**{"tu_ideaid": "1288_tu_1", "eshow": 2000, "ratio": 0.5, "std": 0.8})
        #bes_adcpm_for_adx.append(**{"tu_ideaid": "1288_tu_2", "eshow": 100, "ratio": 0.8, "std": 0.7})
        #bes_adcpm_for_adx.append(**{"tu_ideaid": "1288_tu_3", "eshow": 10, "ratio": 0.2, "std": 0.3})
        #bes_adcpm_for_adx.append(**{"tu_ideaid": "1288_tu_4"})
        ##bes_adcpm_for_adx.append(**{"tu_ideaid": "test_tu_3"})
        #self.t.feedas.setReloadFile(BesAdcpmForAdx, bes_adcpm_for_adx)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        ## case1 : can found in dict, eshow enough, sdt ok, adcpm = (1-ratio) x 1.0 
        exp_str = "tu_ideaid[1288_tu_1] get eshow[2000], ratio[0.500000], std[0.800000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu_ideaid[1288_tu_1] final ad_cpm_ratio is [0.500000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ## case2 : can found in dict, eshow enough, sdt not ok, adcpm = (1-ratio) x random 
        exp_str = "tu_ideaid[1288_tu_2] get eshow[100], ratio[0.800000], std[1.500000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu_ideaid[1288_tu_2] eshow is not enough, ad_cpm_ratio is [0.800000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ## case3 : can found in dict, eshow not enough, ratio is max 
        exp_str = "tu_ideaid[1288_tu_3] get eshow[10], ratio[0.200000], std[0.500000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu_ideaid[1288_tu_3] eshow is not enough, ad_cpm_ratio is [0.800000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ## case4 : final ad_cpm_ratio is max
        exp_str = "tu_ideaid[1288_tu_4] get eshow[500], ratio[-1.000000], std[0.100000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu_ideaid[1288_tu_4] final ad_cpm_ratio is [0.800000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ## case5 : ad_cpm_ratio is min
        exp_str = "tu_ideaid[1288_tu_5] get eshow[1000], ratio[2.200000], std[0.100000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu_ideaid[1288_tu_5] final ad_cpm_ratio is [0.100000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
