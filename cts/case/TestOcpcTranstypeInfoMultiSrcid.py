#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: fanxiaoyu01
@copyright: Baidu Inc
@date: 2023.10.30
"""
from lib.feedasmodule.feedas_import import *
import time

class TestOcpcBidRatioSrcTransType(FeedAsCase):
    """
    split feedroiq model
    """
    OWNER = "fanxiaoyu01"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                                        "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "ocpx_process_post_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_new].plugin_params.minbid", 10)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_ocpc_bid_ratio_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_ocpc_bid_ratio_support]."\
                "plugin_params.ocpc_bid_ratio", 1.4)

        confdict = {
                    "DYNC_ocpc_feedback": "1",
                    "DYNC_seperate_roiq_model": "1",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

    def testSrcParamsOcpcBidRatio(self):
        """ test roi response"""
        confdict = {
            "search_id":1,
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":6,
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
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_src_params_ocpc_bid_ratio": "1",
                    "DYNC_enable_ocpc_bid_ratio": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)


        feedbsdata = FeedAsFeedProxyStubData() 
        update = [
                {"idea_id":1000, "unit_id":100, "plan_id":10, "user_id":10000, "bid":555, 
                    "ad_type":4, "bid_type":1, "ocpc_level":0, "ocpc_bid":100, "trans_type":0},

                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":11111, "bid":555, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":1},

                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":22222, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":2},

                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":33333, "bid":3000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":3},

                {"idea_id":4444, "unit_id":444, "plan_id":44, "user_id":44444, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":4},

                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":55555, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":5},

                {"idea_id":1414, "unit_id":141, "plan_id":14, "user_id":14141, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":14},

                {"idea_id":1919, "unit_id":191, "plan_id":19, "user_id":19191, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":19},

                {"idea_id":2020, "unit_id":202, "plan_id":20, "user_id":20202, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":20}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # test params->ocpc_bid_ratio()
        exp_str = "[bes_ocpc_bid_ratio_support] set params_ocpc_bid_ratio[1.400]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # test src_params_ocpc_desc->ocpc_bid_ratio()
        exp_str = "[bes_ocpc_bid_ratio_support] set ocpc_bid_ratio_mul_src[1.300]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # test adv->bid *= ocpc_bid_ratio
        exp_str = "[bes_ocpc_bid_ratio_support] adv[1111] after multiple ocpc_bid_ratio bid[721]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_bid_ratio_support] adv[2222] after multiple ocpc_bid_ratio bid[5200]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_bid_ratio_support] adv[2020] after multiple ocpc_bid_ratio bid[5200]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testOcpcTranstypeInfoMultiSrcid(self):
        """ test roi response"""
        confdict = {
            "search_id":1,
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":6,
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
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_ocpc_bid_ratio_by_transtype": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)


        feedbsdata = FeedAsFeedProxyStubData() 
        update = [
                {"idea_id":1000, "unit_id":100, "plan_id":10, "user_id":10000, "bid":1000, 
                    "ad_type":4, "bid_type":1, "ocpc_level":0, "ocpc_bid":100, "trans_type":0},

                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":11111, "bid":1000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":1},

                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":22222, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":2},

                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":33333, "bid":3000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":3},

                {"idea_id":4444, "unit_id":444, "plan_id":44, "user_id":44444, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":4},

                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":55555, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":5},

                {"idea_id":1414, "unit_id":141, "plan_id":14, "user_id":14141, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":14},

                {"idea_id":1919, "unit_id":191, "plan_id":19, "user_id":19191, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":19},

                {"idea_id":2020, "unit_id":202, "plan_id":20, "user_id":20202, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":20}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
    
        exp_str = "[bes_ocpc_bid_ratio_support] adv ideaid[%d] ocpc_bid_ratio=%.4f "\
                    "is changed by ocpc_transtype.conf" % (1111, 2.100)
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_bid_ratio_support] adv ideaid[%d] ocpc_bid_ratio=%.4f "\
                    "is changed by ocpc_transtype.conf" % (2222, 2.200)
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_ocpc_bid_ratio_support] adv ideaid[%d] ocpc_bid_ratio=%.4f "\
                    "is changed by ocpc_transtype.conf" % (3333, 2.300)
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_ocpc_bid_ratio_support] adv ideaid[%d] ocpc_bid_ratio=%.4f "\
                    "is changed by ocpc_transtype.conf" % (4444, 2.400)
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_ocpc_bid_ratio_support] adv ideaid[%d] ocpc_bid_ratio=%.4f "\
                    "is changed by ocpc_transtype.conf" % (5555, 2.500)
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_ocpc_bid_ratio_support] adv ideaid[%d] ocpc_bid_ratio=%.4f "\
                    "is changed by ocpc_transtype.conf" % (1414, 2.100)
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_ocpc_bid_ratio_support] adv ideaid[%d] ocpc_bid_ratio=%.4f "\
                    "is changed by ocpc_transtype.conf" % (1919, 2.100)
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_ocpc_bid_ratio_support] adv ideaid[%d] ocpc_bid_ratio=%.4f "\
                    "is changed by ocpc_transtype.conf" % (2020, 1.000)
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[get_ocpc_transtype_info] get_ocpc_transtype_info search trans_type[20] failed"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

