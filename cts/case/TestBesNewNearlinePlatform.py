#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yubeibei
@copyright: Baidu Inc
@date: 2023-10-27
"""
from lib.feedasmodule.feedas_import import *

class TestBesNewNearlinePlatform(FeedAsCase):
    """
    New Nearline Platform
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
                "DYNC_qa_customize_elastic_timeout": "1"
                }
        self.t.feedas.setConfsValue("switches", **switches)

    def test_response_directly(self):
        """ test response directly """
        confdict = {
                "src_num":1,
                "src_id_0":1301,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"",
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
        self.t.feedas.setGflag("new_nl_platform", "yes")
        self.t.feedas.setGflag("open_online_warning_log", "yes")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "FeedasNsheadService::WriteAsyncResponse, write response with len[12]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add task with seed .* terminal_us"
        AssertFalse(self.t.checker.checkWfLogfromRe(exp_str))
        exp_str = "seed .* is timeout, send response"
        AssertFalse(self.t.checker.checkWfLogfromRe(exp_str))