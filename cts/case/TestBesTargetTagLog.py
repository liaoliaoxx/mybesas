#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wanghongyang02
@copyright: Baidu Inc
@date: 2020.03.04
"""
from lib.feedasmodule.feedas_import import *

class TestBesTargetTagLog(FeedAsCase):
    """
    Test Bes Tag Log
    """
    OWNER = "wanghongyang02"
    RESTART = False
    quick = []
    slow = []
    daily = []
    ignorelist = ["ALL"] # TODO: need fix

    def setUp(self):
        """公用配置等可在这里写"""
        # set feedbs stub
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        
        general_trans_data = '{"data_type":"feedas","trans_info_list":\
            [{"key":"supid","value":"5_5c7ff5f7-749-00fc-6dfc-5f123456"},\
             {"key":"ssp_protection_setting", "value_list":[\
             {"key":"s1", "value":"11"}]}, \
             {"key":"fc_mt_whitelist_new","value_list":[\
                 {"key":"mt_id_1", "value":"3176"},\
                 {"key":"mt_id_1", "value":"3177"}]}, \
             {"key":"refresh_state","value":"2"}, {"key":"refresh_count","value":"5"},\
             {"key":"app_sid", "value":"test_appsid"},{"key":"tu", "value":"test_tu"}, \
             {"key":"bes_target_tag", "value":"10001"}, \
             {"key": "fenrun_1288", "value_list":[ \
                {"key":"wi","value":"1288_wi"}, \
                {"key":"fn","value":"1288_fn"}, \
                {"key":"ctk","value":"1288_ctk"}, \
                {"key":"ssp","value":"1288_ssp"}, \
                {"key":"tu","value":"1288_tu"}, \
                {"key":"app_sid","value":"1288_appsid"}]}, \
             {"key":"allowed_product_category","value_list":[\
                 {"key":"trade_id_1", "value":"1"},\
                 {"key":"trade_id_2", "value":"2"}]}]}'
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": general_trans_data,
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
                    "DYNC_component_mt":"1",
                    "DYNC_enable_risk_trade":"1",
                    "DYNC_bes_target_tag_log":"1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict)

    def test_bes_log(self):
        """test bes log"""

        general_trans_data = '{"data_type":"feedas","trans_info_list":\
            [{"key":"supid","value":"5_5c7ff5f7-749-00fc-6dfc-5f123456"},\
             {"key":"bes_target_tag", "value":"10001"}, \
             {"key":"fc_mt_whitelist_new","value_list":[\
                 {"key":"mt_id_1", "value":"3176"},\
                 {"key":"mt_id_1", "value":"3177"}]}]}'
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": general_trans_data,
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 31, "winfo_id": 31, "user_id": 31,
                      "general_trans_info":{"bes_target_tag":10001}},
                  {"idea_id": 32, "winfo_id": 32, "user_id": 32,
                      "general_trans_info":{"bes_target_tag":10002}},
                  {"idea_id": 33, "winfo_id": 33, "user_id": 33,
                      "general_trans_info":{"bes_target_tag":70001}},
                  {"idea_id": 34, "winfo_id": 34, "user_id": 34},
                  {"idea_id": 35, "winfo_id": 35, "user_id": 35}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[31] parse general trans info bes_target_tag[10001]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[32] parse general trans info bes_target_tag[10002]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[33] parse general trans info bes_target_tag[70001]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_ad_print.set_adv_target_tag:[10001]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_ad_print.set_adv_target_tag:[10002]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_ad_print.set_adv_target_tag:[70001]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

