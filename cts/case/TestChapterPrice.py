#!/usr/bin/env python
# -*- coding:gbk -*-
"""
@author: zhaorutao
@copyright:Baidu Inc
@date: 2018.09.21
"""

from lib.feedasmodule.feedas_import import *


class TestChapterPrice(FeedAsCase):
    """
    test chapter price 
    """
    OWNER = "zhaorutao"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ conf """

        confdict = {
                    "DYNC_calc_ad_cpm":"1",
                    "DYNC_bs_req_add_tu_appsid":"1",
                    }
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

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":50}) 
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":100}) 
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

    def testChapPriceFilter(self):
        """
        test chapter price.
        """
        general_trans_data = '{"data_type":"feedas","trans_info_list":[{"key":"chapter_price","value":"1"}]}'
        self.t.feedas.ModifyConfByCfmod("switches",
                "DYNC_novel_chapter_price_filter", "1")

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
                  {"idea_id": 2, "winfo_id": 35, "user_id": 35}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "novel_cpm_no_filter chapter_price[1000],ad_cpm[37200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "novel_cpm_filter chapter_price[1000],ad_cpm[310]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testChapPriceRatio(self):
        """
        test chapter price ratio
        """
        general_trans_data = '{"data_type":"feedas","trans_info_list":[{"key":"chapter_price","value":"1"}]}'
        self.t.feedas.ModifyConfByCfmod("switches",
                "DYNC_novel_chapter_price_filter", "1")
        self.t.feedas.ModifyConfByCfmod("switches",
                "DYNC_novel_chapter_price_ratio", "1")

        self.t.feedas.ModifyConfByCfmod("global_params", "chapter_price_ratio", "0.5")

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":50000}) 
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":100000}) 
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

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
                  {"idea_id": 2, "winfo_id": 35, "user_id": 35}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "chapter_price_ratio[0.500000],chapter_price[500000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "novel_cpm_no_filter chapter_price[500000],ad_cpm[4756089]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "novel_cpm_filter chapter_price[500000],ad_cpm[308640]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testChapPriceRatioFromDict(self):
        """
        test chapter price ratio from dict,  OWNER = "zhijun"
        """
        general_trans_data = '{"data_type":"feedas","trans_info_list":[{"key":"chapter_price","value":"1"}]}'
        self.t.feedas.ModifyConfByCfmod("switches",
                "DYNC_novel_chapter_price_filter", "1")
        self.t.feedas.ModifyConfByCfmod("switches",
                "DYNC_novel_chapter_price_ratio", "1")
        self.t.feedas.ModifyConfByCfmod("switches",
                "DYNC_chapter_price_dynamic_ratio", "1")

        chapter_price_ratio_dict = ChapterPriceCpmRatioDict()
        chapter_price_ratio_dict.append(**{"cmatch":700, "os_id":1, "chapter_price":1, "ratio":0.5})
        self.t.feedas.setReloadFile(ChapterPriceCpmRatioDict, chapter_price_ratio_dict)

        self.t.feedas.ModifyConfByCfmod("global_params", "chapter_price_ratio", "0.1")

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":50000}) 
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":100000}) 
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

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
                  {"idea_id": 2, "winfo_id": 35, "user_id": 35}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "chapter_price_ratio[0.100000],chapter_price[100000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "hit chapter_price_ratio_dict, cmatch[700] os_id[1] chapter_price[1] ratio[0.500000], "\
                "get new_chapter_price[500000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "novel_cpm_no_filter chapter_price[500000],ad_cpm[4756089]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "novel_cpm_filter chapter_price[500000],ad_cpm[308640]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
