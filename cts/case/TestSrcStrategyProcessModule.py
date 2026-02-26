#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yangziqiang
@copyright: Baidu Inc
@date: 2017.09.02
"""
from lib.feedasmodule.feedas_import import *
import time

class TestSrcStrategyProcessModuleCase(FeedAsCase):
    """
     src stragegy process module case
    """
    OWNER = "yangziqiang"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['testFeedbesOcpcDlFilterOnOtherFlow', 'testFeedbesOcpcDlFilterSwitchCase']

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        confdict = {
            "src_num":2,
            "src_id_0":1079,
            "req_num_0":3,
            "src_id_1":1153,
            "req_num_1":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester",**confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 3)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1079)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[2].src_id", 1153)
        confdict = {
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set strategy_plugin.conf
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=3].stra_desc[name=filter].plugin_desc[plugin_name=thr_filter].alive",0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=3].stra_desc[name=filter].plugin_desc[plugin_name=blacklist_status_filter].alive",0)


    def testFeedbesOcpcDlFilter(self):
        """测试feedbes流量的ocpc下载类广告过滤"""
        confdict = {
            "src_num":1,
            "src_id_0":1249,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester",**confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1249)
        confdict = {
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status].alive",
            "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"
            ".plugin_params.is_set_src_id_priority",
            1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"
            ".plugin_params.src_id_priority_list",
            "1249,1250,1251,1252,1288,1301,1305")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1249].stra_desc[name=filter].plugin_desc[plugin_name=feedbes_ocpc_dl_filter].alive",
            "1")
        self.t.feedas.setGflag("feedbes_ocpc_dl_filter")

        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1001, "unit_id":2001, "plan_id":3001, "user_id":4001, "bid":4200, "ad_type":188, "bid_type":3, "roi_q_value":10000, "q_value":100000, "ocpc_level":2, "ocpc_bid":60000, "trans_type":4, "coec_trans_sum":400, "coec_click_sum":10},
                {"idea_id":1002, "unit_id":2002, "plan_id":3003, "user_id":4002, "bid":4200, "ad_type":188, "bid_type":3, "roi_q_value":10000, "q_value":100000, "ocpc_level":2, "ocpc_bid":60000, "trans_type":3, "coec_trans_sum":400, "coec_click_sum":10}
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "feedbes ocpc download filter idea_id[1001] src_id[1249]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAllowFeedBesSdkOcpcDL(self):
        """测试feedbes流量的ocpc下载类广告过滤"""
        confdict = {
            "src_num":1,
            "src_id_0":1249,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester",**confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1249)
        confdict = {
        }
 
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status].alive",
            "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"
            ".plugin_params.is_set_src_id_priority",
            1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"
            ".plugin_params.src_id_priority_list",
            "1249,1250,1251,1252,1288,1301,1305")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1249].stra_desc[name=filter].plugin_desc[plugin_name=feedbes_ocpc_dl_filter].alive",
            "1")
        self.t.feedas.setGflag("feedbes_ocpc_dl_filter")

        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1001, "unit_id":2001, "plan_id":3001, "user_id":4001, "bid":4200, "ad_type":188, "bid_type":3, "roi_q_value":10000, "q_value":100000, "ocpc_level":2, "ocpc_bid":60000, "trans_type":4, "coec_trans_sum":400, "coec_click_sum":10},
                {"idea_id":1002, "unit_id":2002, "plan_id":3003, "user_id":4002, "bid":4200, "ad_type":188, "bid_type":3, "roi_q_value":10000, "q_value":100000, "ocpc_level":2, "ocpc_bid":60000, "trans_type":3, "coec_trans_sum":400, "coec_click_sum":10}
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "feedbes_ocpc_dl_filter is_android_sdk[0] is_ios_sdk[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        confdict = {
            "DYNC_allow_feedbes_android_sdk_ocpc_dl":"1",
            "DYNC_allow_feedbes_ios_sdk_ocpc_dl":"0",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        confdict = {
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"sdk_v\",\"value\":\"xxx_AndRoid\"}"
            "]}",
        }
        self.t.feedas.setConfsValue("imas_tester",**confdict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "feedbes_ocpc_dl_filter acctype[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedbes_ocpc_dl_filter is_android_sdk[1] is_ios_sdk[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "idea_id[1001] do not filter by feedbes_ocpc_dl_filter"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        confdict = {
            "DYNC_allow_feedbes_ios_sdk_ocpc_dl":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        confdict = {
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"sdk_v\",\"value\":\"xxx_iOs\"}"
            "]}",
        }
        self.t.feedas.setConfsValue("imas_tester",**confdict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "feedbes_ocpc_dl_filter acctype[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedbes_ocpc_dl_filter is_android_sdk[0] is_ios_sdk[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "idea_id[1001] do not filter by feedbes_ocpc_dl_filter"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        confdict = {
            "DYNC_allow_feedbes_android_ocpc_dl":"1",
            "DYNC_allow_feedbes_ios_ocpc_dl":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        confdict = {
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"sdk_v\",\"value\":\"xxx_ssss\"}"
            "]}",
        }
        self.t.feedas.setConfsValue("imas_tester",**confdict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "feedbes_ocpc_dl_filter acctype[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedbes_ocpc_dl_filter is_android_sdk[0] is_ios_sdk[0] is_wap[0] is_api[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedbes ocpc download filter idea_id[1001] src_id[1249]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testFeedbesOcpcDlFilterOnOtherFlow(self):
        """ test trans_type:4 adv on not feedbes flow """
        confdict = {
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=3].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status].alive",
            "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=3].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"
            ".plugin_params.is_set_src_id_priority",
            1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=3].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"
            ".plugin_params.src_id_priority_list",
            "1153,1079")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1153].stra_desc[name=filter].plugin_desc[plugin_name=feedbes_ocpc_dl_filter].alive",
            "0")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1079].stra_desc[name=filter].plugin_desc[plugin_name=feedbes_ocpc_dl_filter].alive",
            "0")
        self.t.feedas.setGflag("feedbes_ocpc_dl_filter")

        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1001, "unit_id":2001, "plan_id":3001, "user_id":4001, "bid":4200, "ad_type":188, "bid_type":3, "roi_q_value":10000, "q_value":100000, "ocpc_level":2, "ocpc_bid":60000, "trans_type":3, "coec_trans_sum":400, "coec_click_sum":10},
                {"idea_id":1002, "unit_id":2002, "plan_id":3003, "user_id":4002, "bid":4200, "ad_type":188, "bid_type":3, "roi_q_value":10000, "q_value":100000, "ocpc_level":2, "ocpc_bid":60000, "trans_type":3, "coec_trans_sum":400, "coec_click_sum":10}
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "plugin[feedbes_ocpc_dl_filter] is not alive"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
   
    def testFeedbesOcpcDlFilterSwitchCase(self):
        """ disable/enable the switch of feedbes_ocpc_dl_filter with no trans_type:4 adv """
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=3].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status].alive",
            "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=3].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"
            ".plugin_params.is_set_src_id_priority",
            1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=3].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"
            ".plugin_params.src_id_priority_list",
            "1153,1079")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1153].stra_desc[name=filter].plugin_desc[plugin_name=feedbes_ocpc_dl_filter].alive",
            "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1079].stra_desc[name=filter].plugin_desc[plugin_name=feedbes_ocpc_dl_filter].alive",
            "1")
 
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1001, "unit_id":2001, "plan_id":3001, "user_id":4001, "bid":4200, "ad_type":188, "bid_type":3, "roi_q_value":10000, "q_value":100000, "ocpc_level":2, "ocpc_bid":60000, "trans_type":3, "coec_trans_sum":400, "coec_click_sum":10},
                {"idea_id":1002, "unit_id":2001, "plan_id":3001, "user_id":4001, "bid":4200, "ad_type":188, "bid_type":3, "roi_q_value":10000, "q_value":100000, "ocpc_level":2, "ocpc_bid":60000, "trans_type":3, "coec_trans_sum":400, "coec_click_sum":10}
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        #try open switch on not trans_type:4 adv
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "idea_id[1001] do not filter by feedbes_ocpc_dl_filter"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
