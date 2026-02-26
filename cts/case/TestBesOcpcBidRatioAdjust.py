#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@copyright: Baidu Inc
@date: 2023.10.30
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesOcpcBidRatioAdjust(FeedAsCase):
    """
    TestBesOcpcBidRatioAdjust
    """

    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":100})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set ocpc_api_dict stub
        ocpc_trans_data = OcpcTransTypeDict()
        ocpc_trans_data.append(**{"unit_id":2001, "trans_type":1, "ocpc_bid":1200, "obid_ratio":0.9, "max_roiq":800000})
        ocpc_trans_data.append(**{"unit_id":2002, "trans_type":2, "ocpc_bid":1300, "obid_ratio":0.8, "max_roiq":900000})
        self.t.feedas.setReloadFile(OcpcTransTypeDict, ocpc_trans_data)

        ocpc_feedback_small_dict = OcpcFeedbackSmallFlowDict()
        ocpc_feedback_small_dict.append(**{"unit_id": 2001, "trans_type":4, "ocpc_bid":10000,
                "reach_adjust_coe": 0.9, "price_adjust_coe": 1.15})
        self.t.feedas.setReloadFile(OcpcFeedbackSmallFlowDict, ocpc_feedback_small_dict)

        ocpc_feedback_full_dict = OcpcFeedbackFullFlowDict()
        ocpc_feedback_full_dict.append(**{"unit_id": 2002, "trans_type":4, "ocpc_bid":10000,
                "reach_adjust_coe": 0.8, "price_adjust_coe": 1.1})
        self.t.feedas.setReloadFile(OcpcFeedbackFullFlowDict, ocpc_feedback_full_dict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 6723)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1251].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1251].gid", "6723")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=6723].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_smart_bid].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=6723].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_ocpc_bid_ratio_support].alive", 1) 

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=6723].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_ocpc_bid_ratio_support].ocpc_bid_ratio", 1) 

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=6723].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_bid_trunc].alive", 1) 

        confdict = {
            "DYNC_ocpc_feedback":"1",
            "DYNC_bes_ocpc_bid_ratio_adjust":"1",
            "DYNC_ocpc_into_k_log":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"inner_appsid"},' \
                '{"key":"tu", "value":"inner_tu"}, {"key": "fenrun_1251", "value_list":[' \
                    '{"key":"wi","value":"1251_wi"},' \
                    '{"key":"fn","value":"1251_fn"},' \
                    '{"key":"ctk","value":"1251_ctk"},' \
                    '{"key":"tu","value":"6488653"},' \
                    '{"key":"adclass", "value":"1251_adclass"},' \
                    '{"key":"tm","value":"1251_tm"},' \
                    '{"key":"acid","value":"1251_acid"},' \
                    '{"key":"sdk_v","value":"1251_sdkv"},' \
                    '{"key":"ssp","value":"1251_ssp"},' \
                    '{"key":"td","value":"1251_td"},' \
                    '{"key":"ch","value":"1251_ch"},' \
                    '{"key":"nttp","value":"1251_nttp"},' \
                    '{"key":"app_sid","value":"b9de3992"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
            "DYNC_notice_add_tu_appsid_fix": "1",
            "DYNC_enable_appsid_user_transtype_bidratio": "1",
            }
        self.t.feedas.setConfsValue("switches", **confdict)

    def testAppsidUserTranstypeBidratio(self):
        """testAppsidUserTranstypeBidratio"""
        
        self.t.feedas.ModifyConfByCfmod("global_params", "appsid_user_transtype_dict_srcids", "1251")

        # set ocpc_api_dict stub
        appsid_user_transtype_bidratio_dict = AppsidUserTranstypeBidratioDict()
        appsid_user_transtype_bidratio_dict.append(**{"cmatch":672, "appsid":"b9de3992", "tu":"6488653", \
                                                        "userid":1111, "trans_type":3, "ocpc_bid_ratio":1.2})
        appsid_user_transtype_bidratio_dict.append(**{"cmatch":672, "appsid":"b9de3992", "tu":"*", \
                                                        "userid":1111, "trans_type":3, "ocpc_bid_ratio":1.5})
        appsid_user_transtype_bidratio_dict.append(**{"cmatch":672, "appsid":"b9de3992", "tu":"*", \
                                                        "userid":0, "trans_type":4, "ocpc_bid_ratio":2.2})
        self.t.feedas.setReloadFile(AppsidUserTranstypeBidratioDict, appsid_user_transtype_bidratio_dict)


        # set feedbs
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [
                {"idea_id":1111, "unit_id":1111, "plan_id":1111, "user_id":1111, "bid":4200, 
                    "ad_type":188, "bid_type":3, "match_type":14, "q_value":100000, "trans_type":3, 
                    "matchtype_priority":9, "ocpc_level":2, "ocpc_bid":60000},
                {"idea_id":2222, "unit_id":2222, "plan_id":2222, "user_id":2222, "bid":4200, 
                    "ad_type":188, "bid_type":3, "match_type":14, "q_value":100000, "trans_type":71, 
                    "matchtype_priority":9, "ocpc_level":2, "ocpc_bid":60000},
                {"idea_id":3333, "unit_id":3333, "plan_id":3333, "user_id":3333, "bid":4200, 
                    "ad_type":188, "bid_type":3, "match_type":14, "q_value":100000, "trans_type":4, 
                    "matchtype_priority":9, "ocpc_level":2, "ocpc_bid":60000},
        ]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[bes_ocpc_bid_ratio_support] cmatch[672] appsid[b9de3992] "\
                "tu[6488653] userid[1111] transtype[3] hit bidratio[1.2000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_ocpc_bid_ratio_support] cmatch[672] appsid[b9de3992] "\
                "tu[6488653] userid[2222] transtype[71] not hit dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_ocpc_bid_ratio_support] cmatch[672] appsid[b9de3992] "\
                "tu[6488653] userid[3333] transtype[4] hit bidratio[2.2000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testBesBidTrunc(self):
        """测试bid截断 bes_bid_trunc"""

        # set feedbs
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [
                {"idea_id":1111, "unit_id":1111, "plan_id":1111, "user_id":1111, "bid":4200, 
                    "ad_type":188, "bid_type":3, "match_type":14, "q_value":100000, "trans_type":3, 
                    "matchtype_priority":9, "ocpc_level":2, "ocpc_bid":4000},
                {"idea_id":2222, "unit_id":2222, "plan_id":2222, "user_id":2222, "bid":4200, 
                    "ad_type":188, "bid_type":1, "match_type":14, "q_value":100000, "trans_type":71, 
                    "matchtype_priority":9, "ocpc_bid":3000, "ori_bid":2500},
                {"idea_id":3333, "unit_id":3333, "plan_id":3333, "user_id":3333, "bid":4200, 
                    "ad_type":188, "bid_type":3, "match_type":14, "q_value":100000, "trans_type":4, 
                    "matchtype_priority":9, "ocpc_level":2, "ocpc_bid":60000},
        ]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[bes_bid_trunc] cur adv[1111], bid_type[3], before_bid[4200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_bid_trunc] cur adv[1111], bid_type[3] ocpc_level[2] "\
                        "ocpm_level[0] charge_mode[0], ocpc_bid[4000], bid[4000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
