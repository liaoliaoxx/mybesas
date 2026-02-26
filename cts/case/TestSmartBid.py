#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wuliang
@copyright: Baidu Inc
@date: 2018.08.07
"""
from lib.feedasmodule.feedas_import import *
import time


class TestSmartBidRatioCase(FeedAsCase):
    """
    set bid ratio
    """
    OWNER = "wuliang09"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """"""
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1288].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1288].gid",
                "43")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                        ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"\
                        ".plugin_params.is_set_bid_ratio", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"\
                        ".plugin_params.bid_ratio", 0.90)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid].plugin_desc[plugin_name=user_smart_bid]"\
                        ".alive", 1)
        self.t.feedas.restart()

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"device_id\",\"value\":\"idfa_test_123\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_add_appsid_into_bes_fenrun": "1",
            "DYNC_notice_add_tu_appsid_fix": "1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)

    def test_mingshi_danxuan_skip_bid_discount_1(self):
        """mingshi danxuan, when DYNC_mingshi_danxuan_skip_bid_discount and DYNC_danxuan_init_bid_ratio is on, user smartbid skip adv and bid_ratio=1.0"""
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid].plugin_desc[plugin_name=user_smart_bid]"\
                        ".plugin_params.bid_ratio", 0.80)
        confdict = {
            "DYNC_mingshi_danxuan_skip_bid_discount":1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1,
                    "bid":300, "bid_type": 1, "ad_lib_src":4},
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2,
                    "bid":300, "bid_type": 3, "ocpc_level":1, "ad_lib_src":4},
                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3,
                    "bid":300, "bid_type": 3, "ocpc_level":2, "ad_lib_src":4},
                {"idea_id":4444, "unit_id":444, "plan_id":44, "user_id":4,
                    "bid":300, "bid_type": 1, "ad_lib_src":0},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "mingshi_danxuan_adv[1111] no need user_smart_bid"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before adjust mingshi_danxuan_adv[1111] bid_ratio[0.900000] bid[300]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mingshi_danxuan_adv[1111] is cpc adv, initialize bid_ratio"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after adjust mingshi_danxuan_adv[1111] bid_ratio[1.000000] bid[300]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        exp_str = "mingshi_danxuan_adv[2222] no need user_smart_bid"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before adjust mingshi_danxuan_adv[2222] bid_ratio[0.900000] bid[300]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mingshi_danxuan_adv[2222] is ocpc_level_first adv, initialize bid_ratio"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after adjust mingshi_danxuan_adv[2222] bid_ratio[1.000000] bid[300]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "mingshi_danxuan_adv[3333] no need user_smart_bid"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before adjust mingshi_danxuan_adv[3333] bid_ratio[0.900000] bid[300]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after adjust mingshi_danxuan_adv[3333] bid_ratio[0.900000] bid[300]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "mingshi_danxuan_adv[4444] no need user_smart_bid"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

    def test_mingshi_danxuan_skip_bid_discount_3(self):
        """mingshi danxuan, when DYNC_mingshi_danxuan_skip_bid_discount and DYNC_danxuan_init_bid_ratio is off, user smartbid not skip adv"""
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid].plugin_desc[plugin_name=user_smart_bid]"\
                        ".plugin_params.bid_ratio", 0.80)
        confdict = {
            "DYNC_mingshi_danxuan_skip_bid_discount":0,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1,
                    "bid":300, "bid_type": 1, "ad_lib_src":4},
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2,
                    "bid":300, "bid_type": 3, "ocpc_level":1, "ad_lib_src":4},
                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3,
                    "bid":300, "bid_type": 3, "ocpc_level":2, "ad_lib_src":4},
                {"idea_id":4444, "unit_id":444, "plan_id":44, "user_id":4,
                    "bid":300, "bid_type": 1, "ad_lib_src":0},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "mingshi_danxuan_adv[1111] no need user_smart_bid"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "mingshi_danxuan_adv[2222] no need user_smart_bid"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "mingshi_danxuan_adv[3333] no need user_smart_bid"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "mingshi_danxuan_adv[4444] no need user_smart_bid"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
