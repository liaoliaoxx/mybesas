#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author:lichaoxiang
@copyright: Baidu Inc
@date: 2021.11.03
"""
from lib.feedasmodule.feedas_import import *
import time
class TestBesAppsidTranstypeFilter(FeedAsCase):
    """
    bes app_sid trans_type filter strategy case
    """
    OWNER = "lichaoxiang"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """set up"""

        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"",
            "bes_level":6,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### cpc广告
            {"idea_id":111, "bid":3000, "ad_type":188, "bid_type": 1, "trans_type":4,
            "user_id":11111111, "plan_id": 111, "unit_id": 111, "match_type": 14, "mining_type": 0},
            ### ocpc广告
            {"idea_id":222, "bid":5000, "ad_type":188, "bid_type": 3, "trans_type":4,
                "user_id":21111111, "plan_id": 2111, "unit_id": 211, "match_type": 15, "mining_type": 0},
            ### ocpc广告
            {"idea_id":333, "bid":1000, "ad_type":188, "bid_type": 3, "trans_type":3,
                "user_id":31111111, "plan_id": 3111, "unit_id": 311, "match_type": 1, "mining_type": 0},
            ### cpm广告
            {"idea_id":444, "bid":2000, "ad_type":188, "bid_type": 2, "trans_type":4,
                "user_id":41111111, "plan_id": 4111, "unit_id": 411, "match_type": 15, "mining_type": 0},
            ### ocpc广告
            {"idea_id":555, "bid":6000, "ad_type":188, "bid_type": 3, "trans_type":4,
                "user_id":51111111, "plan_id": 5111, "unit_id": 511, "match_type": 14, "mining_type": 127},
            ### ocpc广告
            {"idea_id":666, "bid":2000, "ad_type":188, "bid_type": 2, "trans_type":71,
                "user_id":61111111, "plan_id": 6111, "unit_id": 611, "match_type": 15, "mining_type": 0}]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1251].gid", 1)
        self.t.feedas.ModifyConfByCfmod("feed_src_info",
                                        "feed_src_conf[src_id=1251].as_truncate_num", 1000)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1251].product_type", "5")

        # conf/strategy_plugin.conf中观察策略插件的参数
        # 插件用于设置 multi_truncate_num 使后期PostModule的multiadvlist_pv_truncate截断判断通过
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                                        "src_id_conf[src_id=1251]."
                                        "stra_desc[name=truncate]."
                                        "plugin_desc[plugin_name=default_show_control]"
                                        ".alive", 1)

        confdict = {
            # 使用tu与appsid
        }
        self.t.feedas.setConfsValue("switches", **confdict)

    def test_appsid_transtype(self):
        """ test bes_appsid_transtype_filter """
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=bes_appsid_transtype_filter].alive", 1)

        bes_appsid_transtype_filter_dict = BesAppsidTranstypeFilter()
        bes_appsid_transtype_filter_dict.append(**{ 
            "cmatch": "672", 
            "app_sid": "", 
            "trans_type": "4",
        })
        bes_appsid_transtype_filter_dict.append(**{ 
            "app_sid": "1251_appsid", 
            "trans_type": "71", 
        })
        self.t.feedas.setReloadFile(BesAppsidTranstypeFilter, bes_appsid_transtype_filter_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "bes_app_tu_filter cmatch[672] app_sid[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "appsid_transtype, adv[333] trans_type[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_appsid_transtype filter adv[555] for cmatch[672] app_sid[] trans_type[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
