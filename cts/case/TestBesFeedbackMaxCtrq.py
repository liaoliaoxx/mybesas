#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: mengxianggen
@copyright: Baidu Inc
@date: 2020.8.31
"""
from lib.feedasmodule.feedas_import import *
import time
class TestBesFeedbackMaxCtrq(FeedAsCase):
    """
    test bes feedback max ctrq
    """
    OWNER = "mengxianggen"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def set_ctrq(self):
        """
        set ctrq
        """
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1111, "ctrq":10})
        idea_ctrq_dict.append(**{"idea_id":2222, "ctrq":100})
        idea_ctrq_dict.append(**{"idea_id":3333, "ctrq":1000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)
    def setUp(self):
        """公用配置等可在这里写"""
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1251)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name"\
            "=set_status_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
            "set_status].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=smart_bid].plugin_desc[plugin_name="\
            "ocpc_bid].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
            "set_status].plugin_params.roiq_t_value", 0.8) 
        self.t.feedas.ModifyConfByCfmod("predictor_models",
            "predict_phases[phase_name=unified_predict_phase].models[model_name="\
            "feedroiq].enabled", 1)
        self.t.feedas.restart()
    
    def set_imas_tester(self):
        """
        set imas tester
        """
        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"idfa_test_123\"},"
                "{\"key\":\"fenrun_1251\",\"value_list\":["
                "{\"key\":\"tu\",\"value\":\"123456\"}"
                "]}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;"\
                        "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;"\
                        "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
    def set_bes_feedback_max_ctrq_dict(self):
        """
        set bes_feedback_max_ctrq_dict
        """
        bes_feedback_max_ctrq_dict = BesFeedbackMaxCtrqDict()
        bes_feedback_max_ctrq_dict.append(**{"tu":"123456", "user_id": 11, "ctrq":1111})
        bes_feedback_max_ctrq_dict.append(**{"tu":"123456", "user_id": 22, "ctrq":200000})
        bes_feedback_max_ctrq_dict.append(**{"tu":"123456", "user_id": 0, "ctrq":3333})
        self.t.feedas.setReloadFile(BesFeedbackMaxCtrqDict, bes_feedback_max_ctrq_dict)
    def set_feedbs(self):
        """
        set advs from feedbs
        """
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1111, "unit_id":111, "user_id":11, "bid":4000, 
                "ad_type":4, "bid_type":3, "ocpc_bid":500, "ocpc_level":2, 
                "trans_type":1, "trans_form":1},
                {"idea_id":2222, "unit_id":222, "user_id":22, "bid":3000,
                "ad_type":4, "bid_type":3, "ocpc_bid":500, "ocpc_level":2,
                "trans_type":1, "trans_form":1},
                {"idea_id":3333, "unit_id":333, "user_id":33, "bid":2000,
                "ad_type":4, "bid_type":3, "ocpc_bid":500, "ocpc_level":2,
                "trans_type":2, "trans_form":2}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
    def testBesFeedbackMaxCtrq(self):
        """test bes feedback max ctrq"""
        self.set_imas_tester()
        self.set_feedbs()
        self.set_bes_feedback_max_ctrq_dict()
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
            "set_status].plugin_params.roiq_t_value", 4)  
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "enable bes feedback max ctrq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes feedback max ctrq tu[123456] user_id[11] max_ctrq[1111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes feedback max ctrq tu[123456] user_id[22] max_ctrq[200000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes feedback max ctrq tu[123456] user_id[0] max_ctrq[3333]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "replace ctrq with max_ctrq tu[123456] user_id[11] orig_ctrq[100000] ctrq[1111] max_ctrq[1111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "replace ctrq with max_ctrq tu[123456] user_id[22] orig_ctrq[100000] ctrq[100000] max_ctrq[200000]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "replace ctrq with max_ctrq tu[123456] user_id[33] orig_ctrq[100000] ctrq[3333] max_ctrq[3333]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

