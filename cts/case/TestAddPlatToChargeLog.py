#!/usr/bin/env python
# -*- coding: utf8 -*-
"""
测试：计费日志k域增加平台信息（plat字段）
"""
from lib.feedasmodule.feedas_import import *
import time
import json
import sys

class TestAddPlatToChargeLog(FeedAsCase):
    """
    TestAddPlatToChargeLog
    """
    OWNER = "wuqiubin"
    RESTART = False
    quick = []
    slow = []
    daily = []
    ignorelist = ["ALL"] # TODO: need fix

    def setUp(self):
        """ 全局配置
        """
        switches = {
            "DYNC_add_platform_info_to_kfield":"1"
        }

        self.t.feedas.setConfsValue("switches", **switches)

        confdict = {
            "src_num": 1,
            "src_id_0": 1092,
            "req_num_0": 3,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                '{"key":"refresh_state","value":"3"},'
                '{"key":"refresh_count","value":"5"}'
            "]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;" + \
                    "wnettype:4;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" + \
                    "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def test_FeatureLogPrint(self):
        """
        test_FeatureLogPrint
        """
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "adv kfield add plt=ps"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "\"ex_url\":.+plt=ps"
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
