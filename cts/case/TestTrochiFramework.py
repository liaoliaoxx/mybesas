#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: keshuai
@copyright: Baidu Inc
@date: 2023-03-21
"""
from lib.feedasmodule.feedas_import import *
from lib.requestlib.request_import import *
import datetime

class TestTrochiFramework(FeedAsCase):
    """
    弹性通路
    """
    OWNER = "keshuai"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common config"""
        pass

    def test_trochi_index_ignore_downstream(self):
        """test ignore downstream"""
        request = Request1251()
        self.t.feedas.setConfsValue("imas_tester", **request.get())

        self.t.feedas.setGflag("besas_trochi_framework")

        switches = {
                "DYNC_parse_trochi_index":"1",
                "DYNC_trochi_framework":"1",
                "DYNC_enable_intentservice":"1",
                }
        self.t.feedas.setConfsValue("switches", **switches)
        self.t.feedas.ModifyConfByCfmod("trochi_index_conf",
                "trochi_index[index=1251].downstream_param.ignore_intentservice", 1)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'add trochi_index[1251] from afd-bes'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'trochi_index[1251] found config'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'trochi[1251] skip intentservice'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_trochi_index_strategy_framework(self):
        """test strategy framework"""
        request = Request1251()
        self.t.feedas.setConfsValue("imas_tester", **request.get())

        self.t.feedas.setGflag("besas_trochi_framework")

        switches = {
                "DYNC_parse_trochi_index":"1",
                "DYNC_trochi_framework":"1",
                "DYNC_trochi_framework_strategy":"1",
                }
        self.t.feedas.setConfsValue("switches", **switches)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'add trochi_index[1251] from afd-bes'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'trochi_index[1251] found config'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'StrategyProcessModule TD.trochi_index=1251'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = 'begin stra desc[admit]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'begin stra desc[data_prepare]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = '[MRI] trace new named strategy plugin[STR_admit__vc_adv_user_click_control_admit]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '[MRI] trace new named strategy plugin[STR_admit__blacklist_status_admit]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '[MRI] trace new named strategy plugin[STR_data_prepare__set_user_trade_new]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '[MRI] trace new named strategy plugin[STR_data_prepare__set_status_before_predictor]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_quote_conf(self):
        """test_quote_conf"""
        request = Request1251()
        request.setParam("trochi_index", 1255)
        self.t.feedas.setConfsValue("imas_tester", **request.get())

        self.t.feedas.setGflag("besas_trochi_framework")
        self.t.feedas.setGflag("enable_use_quote_conf")

        switches = {
                "DYNC_parse_trochi_index":"1",
                "DYNC_trochi_framework":"1",
                "DYNC_enable_intentservice":"1",
                "DYNC_enable_use_quote_conf":"1",
                }
        self.t.feedas.setConfsValue("switches", **switches)
        self.t.feedas.ModifyConfByCfmod("trochi_index_conf",
                "trochi_index[index=1251].downstream_param.ignore_intentservice", 1)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'add trochi_index[1255] from afd-bes'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'trochi_index[1251] found config'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'trochi[1255] skip intentservice'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))    
        exp_str = 'set quote_index[1251] from default[1255]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 

    def test_sort_advlist_pblog(self):
        """test_as_sort_advlist_pblog"""
        request = Request1251()
        self.t.feedas.setConfsValue("imas_tester", **request.get())
        self.t.feedas.setGflag("besas_trochi_framework")
        switches = {
                    "DYNC_parse_trochi_index":"1",
                    "DYNC_trochi_framework":"1",
                    "DYNC_trochi_framework_strategy":"1",
                    "DYNC_enable_as_sort_advlist_pblog":"1"}
        self.t.feedas.setConfsValue("switches", **switches)
        self.t.feedas.ModifyConfByCfmod("trochi_index_conf",
                "trochi_index[index=1251].strategy_descriptions[name=filter]"
                ".plugin_desc[plugin_name=as_sort_advlist_cal].alive", 1)
        self.t.feedas.ModifyConfByCfmod("trochi_index_conf",
                "trochi_index[index=1251].strategy_descriptions[name=filter]"
                ".plugin_desc[plugin_name=as_sort_advlist_cal].plugin_params.sort_advlist_truncate_num", 18)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "as_sort_advlist_pblog src_id[1251], cmatch[672]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
