#!/usr/bin/env python
# -*- coding:utf-8 -*-
"""
@author: zhijun
@copyright:Baidu Inc
@date: 2019.11.06
"""

from lib.feedasmodule.feedas_import import *


class TestChapterPriceLevel(FeedAsCase):
    """
    test chapter price 
    """
    OWNER = "zhijun"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ conf """

        confdict = {"DYNC_calc_ad_cpm":"1",
                    "DYNC_bs_req_add_tu_appsid":"1",
                    "DYNC_async_pv_flow_level": "1",
                    "DYNC_flow_level_frame_v1": "1",
                    "DYNC_tu_ignore_feedas_module": "1",
                    "DYNC_novel_chapter_price_filter": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5") 
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                                        "show_src_exp_conf[src_id=1288].exper[exper_id=0]" \
                                        ".truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                 "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                 ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                ".plugin_desc[plugin_name=set_status]" \
                ".plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                ".plugin_desc[plugin_name=set_status]" \
                ".plugin_params.src_id_priority_list", '1288')
        self.t.feedas.ModifyConfByCfmod("flow_level_strategy", \
                "flow_level_stra[name=novel_price_level].srcids", '1549,1288')
        self.t.feedas.ModifyConfByCfmod("flow_level_strategy", \
                "flow_level_frame_srcids", '1549,1288')
        self.t.feedas.ModifyConfByCfmod("global_params", "ios_chapter_price_thr", 20)
        self.t.feedas.ModifyConfByCfmod("global_params", "android_chapter_price_thr", 20)

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":50}) 
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":100}) 
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

    def testNormonChapter(self):
        """
        test chapter price level.
        """
        general_trans_data = '{"data_type":"feedas","trans_info_list":[{"key":"chapter_price","value":"10"}]}'

        confdict = {"src_num":1,
                    "src_id_0":1288,
                    "req_num_0":3,
                    "passport":987654321,
                    "refer":"https://xianzhao.refer",
                    "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                    "general_trans_data":general_trans_data,
                    "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                "wnettype:2;ua:hewu_ua_11;" \
                                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 1, "winfo_id": 31, "user_id": 31},
                  {"idea_id": 2, "winfo_id": 35, "user_id": 35},
                  {"idea_id": 3, "winfo_id": 36, "user_id": 37}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[print_advlist] advlist.size:3"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testExpensiveChapter(self):
        """
        test chapter price level.
        """
        general_trans_data = '{"data_type":"feedas","trans_info_list":[{"key":"chapter_price","value":"30"}]}'

        confdict = {"src_num":1,
                    "src_id_0":1288,
                    "req_num_0":3,
                    "passport":987654321,
                    "refer":"https://xianzhao.refer",
                    "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                    "general_trans_data":general_trans_data,
                    "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                "wnettype:2;ua:hewu_ua_11;" \
                                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 1, "winfo_id": 31, "user_id": 31},
                  {"idea_id": 2, "winfo_id": 35, "user_id": 35},
                  {"idea_id": 3, "winfo_id": 36, "user_id": 37}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "chapter_price is greater than the threshold"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #ignore_feedas_module is [131071], ignore strategy module 
        exp_str = "ignore post module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[print_advlist] advlist.size:3"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
