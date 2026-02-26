#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yingubei
@copyright: Baidu Inc
@date: 2024-04-15
"""
from lib.feedasmodule.feedas_import import *

class TestInteractEyeServer(FeedAsCase):
    """
    eyeserver
    """
    OWNER = "baisichen"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common config"""

        self.general_trans_data = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "tu", "value": "1251_tu"},
                    {"key": "device_id_encrypt_type", "value": "0"},
                    {"key": "device_id", "value": "device_id_0"},
                    {"key": "os_version", "value": "12.2.1"},
                    {"key": "app_sid", "value": "app_sid_0"},
                    {"key": "iadex", "value": "2"}, ]}

        confdict = {
                "src_num": 1,
                "src_id_0": 1251,
                "req_num_0": 2,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data": json.dumps(self.general_trans_data),
                "shown_info": "",
                "req_print": "wosid:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def testEyeserverDemo(self):
        """ eyeserver demo """

        eyeserver_dat = {
            "items": [
                {
                    "status": 0,
                    "pv_type": 0  
                },
                {
                    "status": 6,
                    "value": "hhhhhhhh",
                    "pv_type": 1  
                }
            ]
        }

        eyeserver_data = EyeServerStubData()
        eyeserver_data.setSetRes(eyeserver_dat)
        self.t.eyeserverstub.setEyeServerData(eyeserver_data, "set")
        # eyeserver_data.setGetRes(eyeserver_dat)
        # self.t.eyeserverstub.setEyeServerData(eyeserver_data, "get")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # exp_str = "hhhhhhhh"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))