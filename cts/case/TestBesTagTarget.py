#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: miaohaiwei
@copyright: Baidu Inc
@date: 2020.01.08
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesTagTarget(FeedAsCase):
    """
     rta case
    """
    OWNER = "miaohaiwei"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""

    def testSortAdcmpSupport(self):
        """test rta adcpm sort support"""
        confdict = {
            "DYNC_auto_media_support_feedas": 1,
            "DYNC_set_as_product_type":"1",

        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                                        "gid_conf[gid=43].stra_desc[name=prepare]."
                                        "plugin_desc[plugin_name=bes_adjust_for_sort].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                                        "gid_conf[gid=43].stra_desc[name=data_prepare]."
                                        "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                                        "gid_conf[gid=43].stra_desc[name=prepare]."
                                        "plugin_desc[plugin_name=bes_adjust_for_sort]."
                                        "plugin_params.bes_tag_target_ad_sort_ratio", 1.5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                                        "gid_conf[gid=43].stra_desc[name=prepare]."
                                        "plugin_desc[plugin_name=bes_adjust_for_sort]."
                                        "plugin_params.bes_tag_target_ad_adcpm_ratio", 1.7)

        self.t.feedas.ModifyConfByCfmod("global_params", "usercenter_srcids", "1288")

        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"idfa_test_123" },' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]}]}'
        confdict = {
            "search_id":1,
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":111, "bid":4200, "ad_type":188, "plan_id": 1, "unit_id": 1, "mining_type": 74},
                  {"idea_id":222, "bid":4200, "ad_type":188, "plan_id": 2, "unit_id": 2, "mining_type": 75},
                  {"idea_id":333, "bid":4200, "ad_type":188, "plan_id": 3, "unit_id": 3, "mining_type": 41},
                  {"idea_id":666, "bid":4200, "ad_type":188, "plan_id": 6, "unit_id": 6, "match_type": 20}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "adv[111] for bes_tag_target_ad support_ratio[1.5] " \
                  "pricesort_q_before[12195] and pricesort_q_now[18292]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[222] for bes_tag_target_ad support_ratio[1.5] " \
                  "pricesort_q_before[12195] and pricesort_q_now[18292]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333] for bes_tag_target_ad support_ratio[1.5] " \
                  "pricesort_q_before[12195] and pricesort_q_now[18292]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[666] for bes_tag_target_ad support_ratio[1.5] " \
                  "pricesort_q_before[12195] and pricesort_q_now[18292]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[111] for bes_tag support_adcpm_ratio[1.7] " \
                  "ad_cpm_ratio_bef[1.0] and ad_cpm_ratio_now[1.7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[222] for bes_tag support_adcpm_ratio[1.7] " \
                  "ad_cpm_ratio_bef[1.0] and ad_cpm_ratio_now[1.7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333] for bes_tag support_adcpm_ratio[1.7] " \
                  "ad_cpm_ratio_bef[1.0] and ad_cpm_ratio_now[1.7]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[666] for bes_tag support_adcpm_ratio[1.7] " \
                  "ad_cpm_ratio_bef[1.0] and ad_cpm_ratio_now[1.7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

