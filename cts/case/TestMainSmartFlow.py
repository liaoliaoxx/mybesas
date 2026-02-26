#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: zhiyicheng
@copyright: Baidu Inc
@date: 2024.3.25
"""
from lib.feedasmodule.feedas_import import *
import time
class TestMainSmartFlow(FeedAsCase):
    """
     besas use smartflow test case
    """
    OWNER = "zhiyicheng"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common settings"""
        
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"device_id", "value":"idfa_test_123" },'\
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fc_mt_whitelist_new","value_list":['\
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177"}]},' \
                                                 '{"key":"fenrun_1251","value_list":[' \
                                                     '{"key":"wi","value":"1251_wi"},' \
                                                     '{"key":"fn","value":"1251_fn"},' \
                                                     '{"key":"ctk","value":"1251_ctk"},' \
                                                     '{"key":"tu","value":"6141075"},' \
                                                     '{"key":"tm","value":"1251_tm"},' \
                                                     '{"key":"acid","value":"1251_acid"},' \
                                                     '{"key":"sdk_v","value":"1251_sdkv"},' \
                                                     '{"key":"ssp","value":"1251_ssp"},' \
                                                     '{"key":"td","value":"1251_td"},' \
                                                     '{"key":"ch","value":"1251_ch"},' \
                                                     '{"key":"nttp","value":"1251_nttp"},' \
                                                     '{"key":"app_sid","value":"1251_appsid"}]}'\
                                                 ']}'
        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_fix_assistq_model_controller": "1",
                    "DYNC_trochi_framework_strategy": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setConfsValue("imas_tester", **confdict)
                
        confdict = {"DYNC_besas_enable_main_sf":"1",}
        self.t.feedas.setConfsValue("switches", **confdict)
        
    def test_main_smartflow_effect(self):
        """ test smartflow effect"""
        self.t.feedas.setGflag("req_read_request_idl_before")
        self.t.feedas.setGflag("besas_enable_main_sf")
        self.t.feedas.setGflag("enable_control_flow")
        self.t.feedas.setGflag("sf_enable_fusion")
        self.t.feedas.setGflag("besas_trochi_framework")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "build besas main smart_flow sucess"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "merge exp_info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "use SmartFlow run besas"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "exec UserSyncProcessNode"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "exec ProxyStartSyncNode"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "besas main sf run finished"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

