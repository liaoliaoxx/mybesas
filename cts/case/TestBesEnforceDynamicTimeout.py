#!/usr/bin/env python
# -*- coding: GB2312 -*-
"""
@author: yubeibei
@copyright: Baidu Inc
@date: 2024-03-18
"""
from lib.feedasmodule.feedas_import import *

class TestBesEnforceDynamicTimeout(FeedAsCase):
    """
    Bes Enforce Dynamic Timeout
    """
    OWNER = "yubeibei"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common config"""
        switches = {
                "DYNC_add_terminal_task": "1",
                "DYNC_elastic_framework": "1",
                "DYNC_notice_add_tu_appsid_fix": "1",
                "DYNC_enforce_elastic_timeout": "1",
                "DYNC_qa_customize_elastic_timeout": "1"
                }
        self.t.feedas.setConfsValue("switches", **switches)

    def test_enforce_dynamic_timeout(self):
        """ test enforce dynamic timeout """

        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                             '{"key":"refresh_count","value":"5"},' \
                             '{"key":"min_cpm", "value":"0.003"},' \
                             '{"key":"app_req_type","value":"3"},' \
                             '{"key":"app_req_key","value":"com.xunmeng.pinduoduo"},' \
                             '{"key":"app_rcm_type","value":"pkg"},' \
                             '{"key":"fnizebra_b", "value":"fI0arIFS61GQZo02a%2FFWuHYfNIWK2Jy684MSVHwr33GPyUtRIpR1Tx70U2CyjmE4Y4uCY2Tj21HDaaYRLB0EHuMKH%2FPj2GxbUKbon3I8InoIpAXcfXutWYCvfvQs7ecRxZ7gn6K5BMLMD%2BmP6fwQt3I6aLblBUU%2Bk5fa7mGcBeZ%2BZQ6Lh1e%2FMZ7vZvqTUZsIAMFW3Uz8hkvgOFfgI781qDzjiMPywXXzDLrYf0pcQKiITKIbQV%2BllWku4xirr0tZtx3Um781XVbrMz2QN9kPldoy5hHg3OIob5hA5v1VNw7CGy94TW73BB14VsrzGM6caoXiX36fC4Hq3Rpmx1tAMQ%3D%3D"},' \
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"adclass","value":"1288_adclass"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177,3177"}]}]}'

        confdict = {
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "elastic_timeout":10,
                "shown_info":"",
                "request_time":12345678,
                "qid_64":123456,
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2"
                        }

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.setGflag("terminal_listener", "yes")
        self.t.feedas.setGflag("terminal_listener_sleep", "1")
        self.t.feedas.setGflag("use_baidu_rpc", "yes")
        self.t.feedas.setGflag("usercode_in_pthread", "yes")
        self.t.feedas.setGflag("open_online_warning_log", "yes")

        self.t.feedas.setGflag("enforce_elastic_timeout", "yes")
        self.t.feedas.setGflag("req_read_request_idl_before", "yes")

        ##1
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "dynamic_timeout_ms\[10\] is lower than elastic_tmo_threshold_lower\[120\]"
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        ##2
        confdict = {
            "elastic_timeout":300,
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "appsid\[1288_appsid\] tu\[1288_tu\] not hit BesEnforceElasticTuBlackDict dict"
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        exp_str = "dynamic_timeout_ms\[300\] is going to enforce dynamic timeout"
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        ##3
        confdict = {
            "elastic_timeout":600,
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "dynamic_timeout_ms\[600\] is not going to enforce dynamic timeout"
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        ##4
        bes_enforce_elastic_tu_black = BesEnforceElasticTuBlackDict()
        bes_enforce_elastic_tu_black.append(**{"appsid_tu": "tu001"})
        bes_enforce_elastic_tu_black.append(**{"appsid_tu": "appsid01"})
        self.t.feedas.setReloadFile(BesEnforceElasticTuBlackDict, bes_enforce_elastic_tu_black)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "appsid\[1288_appsid\] tu\[1288_tu\] not hit BesEnforceElasticTuBlackDict dict"
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        ##5
        confdict = {
            "elastic_timeout":10,
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "dynamic_timeout_ms\[10\] is lower than elastic_tmo_threshold_lower\[120\]"
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        ##6
        confdict = {
            "elastic_timeout":300,
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        bes_enforce_elastic_tu_black.append(**{"appsid_tu": "1288_appsid"})
        self.t.feedas.setReloadFile(BesEnforceElasticTuBlackDict, bes_enforce_elastic_tu_black)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "appsid\[1288_appsid\] tu\[1288_tu\] hit BesEnforceElasticTuBlackDict dict"
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
