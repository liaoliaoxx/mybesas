#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhangyule01
@copyright: Baidu Inc
@date: 2018.09.18
"""
from lib.feedasmodule.feedas_import import *
import time

class TestOcpcMinBid(FeedAsCase):
    """
    Ocpc Min bid
    """
    OWNER = "zhangyule01"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common setup"""

        confdict = {
            "src_num":1, 
            "src_id_0":1288,
            "req_num_0":3,
            "passport":98765121,
            "baidu_id":"9EE5CDEAA29D10B31F940C14A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"32125875981\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:"
            "wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"
            "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }

        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=filter].plugin_desc"
                "[plugin_name=thr_filter].plugin_params.match_type_params[match_type=1].ctr_thr",
                0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=filter].plugin_desc"
                "[plugin_name=thr_filter].plugin_params.match_type_params[match_type=1].cpm_thr",
                0)

        confdict = {
                    "DYNC_bes_media_info":"1",
                    "DYNC_add_bes_field":"1",
                    "DYNC_notice_add_tu_appsid_fix": "1",
                    "DYNC_bes_smart_bid_fix": "1",
                    "DYNC_add_bes_related_field":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")
        self.t.feedas.restart()

    def testOcpcMinBid(self):
        """ test ocpc min bid for bes flow """
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                    "gid_conf[gid=1].stra_desc[name=data_prepare]."
                    "plugin_desc[plugin_name=set_status].plugin_params.is_set_ocpc_minbid",
                    1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                    "gid_conf[gid=1].stra_desc[name=data_prepare]."
                    "plugin_desc[plugin_name=set_status].plugin_params.ocpc_minbid",
                    3)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                    "gid_conf[gid=1].stra_desc[name=data_prepare]."
                    "plugin_desc[plugin_name=set_status].plugin_params.minbid",
                    100)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_minbid", "1")
        self.t.feedas.restart()
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1,
                   "bid":1000, "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100},
                  {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2,
                   "bid":2000, "ad_type":4, "bid_type":1, "ocpc_level":0, "ocpc_bid":100},
                  {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3,
                   "bid":3000, "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100},
                  {"idea_id":4444, "unit_id":444, "plan_id":44, "user_id":4,
                   "bid":4000, "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100}]
 
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'adv[1111] set ocpc minbid[3]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'adv[2222] set ocpc minbid[3]'
        AssertTrue(not self.t.checker.checkWfLogfromStr(exp_str))

    def testBesOcpcMinBid(self):
        """ test bes min bid for bes flow """
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status].plugin_params.is_set_adjust_ocpc_minbid",
                1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                    "gid_conf[gid=1].stra_desc[name=data_prepare]."
                    "plugin_desc[plugin_name=set_status].plugin_params.bes_danxuan_minbid",
                    3)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                                        "gid_conf[gid=1].stra_desc[name=data_prepare]."
                                         "plugin_desc[plugin_name=set_status].plugin_params.minbid",
                                        100)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_adjust_ocpc_minbid_by_ad_lib", "1")
        self.t.feedas.restart()
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1,
                   "bid":1000, "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "ad_lib_src":4},
                  {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2,
                   "bid":2000, "ad_type":4, "bid_type":1, "ocpc_level":0, "ocpc_bid":100, "ad_lib_src":4},
                  {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3,
                   "bid":3000, "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "ad_lib_src":4},
                  {"idea_id":4444, "unit_id":444, "plan_id":44, "user_id":4,
                   "bid":4000, "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "ad_lib_src":4}]
 
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'adv[1111] set ocpc minbid[3] by ad_lib_src'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = 'set ocpc minbid[3], idea_id[1111], ocpc_level[2], bid_type[3]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = 'adv[2222] set ocpc minbid[3]'
        AssertTrue(not self.t.checker.checkWfLogfromStr(exp_str))
    
    def testMinBidLargerThanOcpcMinBind(self):
        """ test minbid < OcpcMinBid """
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status].plugin_params.is_set_ocpc_minbid",
                1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status].plugin_params.ocpc_minbid",
                300)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status].plugin_params.minbid",
                100)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_minbid", "1")
        self.t.feedas.restart()
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1111, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100},
                  {"idea_id":2222, "unit_id":222, "plan_id":22,
                   "user_id":2, "bid":2000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100},
                  {"idea_id":3333, "unit_id":333, "plan_id":33,
                   "user_id":3, "bid":3000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100},
                  {"idea_id":4444, "unit_id":444, "plan_id":44,
                   "user_id":4, "bid":4000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100}]
 
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'adv[1111] set ocpc minbid[100]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
