#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhangying45
@copyright: Baidu Inc
@date: 2018.08.21
"""
from lib.feedasmodule.feedas_import import *
import time
import datetime

class TestIadidFix(FeedAsCase):
    """
     post process case
    """
    OWNER = "zhangying45"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置

    def testTransSdk_1(self):
        """test trans skd"""
        general_trans_data = '{"data_type":"feedas",' \
                              '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"iad", "value":"18446744073709551615"},' \
                                                 '{"key":"fenrun_1288","value_list":[' \
                                                     '{"key":"wi","value":"1288_wi"},' \
                                                     '{"key":"fn","value":"1288_fn"},' \
                                                     '{"key":"ctk","value":"1288_ctk"},' \
                                                     '{"key":"tu","value":"1288_tu"},' \
                                                     '{"key":"adclass","value":"1288_adclass"},' \
                                                     '{"key":"tm","value":"1288_tm"},' \
                                                     '{"key":"acid","value":"1288_acid"},' \
                                                     '{"key":"sdk_v","value":"1"},' \
                                                     '{"key":"ssp","value":"1288_ssp"},' \
                                                     '{"key":"td","value":"1288_td"},' \
                                                     '{"key":"ch","value":"1288_ch"},' \
                                                     '{"key":"nttp","value":"1288_nttp"},' \
                                                     '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {"src_num":1,
                    "src_id_0":1288,
                    "req_num_0":3,
                    "passport":987654321,
                    "refer":"https://xianzhao.refer",
                    "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                    "general_trans_data":general_trans_data,
                    "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                "wnettype:2;ua:hewu_ua_11;" \
                                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_iad_id_fix", "1")

        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "iad_id is negative number"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq get app iad_id:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testTransSdk_2(self):
        """test trans skd valid"""
        general_trans_data = '{"data_type":"feedas",' \
                              '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"iad", "value":"11"},' \
                                                 '{"key":"fenrun_1288","value_list":[' \
                                                     '{"key":"wi","value":"1288_wi"},' \
                                                     '{"key":"fn","value":"1288_fn"},' \
                                                     '{"key":"ctk","value":"1288_ctk"},' \
                                                     '{"key":"tu","value":"1288_tu"},' \
                                                     '{"key":"adclass","value":"1288_adclass"},' \
                                                     '{"key":"tm","value":"1288_tm"},' \
                                                     '{"key":"acid","value":"1288_acid"},' \
                                                     '{"key":"sdk_v","value":"1"},' \
                                                     '{"key":"ssp","value":"1288_ssp"},' \
                                                     '{"key":"td","value":"1288_td"},' \
                                                     '{"key":"ch","value":"1288_ch"},' \
                                                     '{"key":"nttp","value":"1288_nttp"},' \
                                                     '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {"src_num":1,
                    "src_id_0":1288,
                    "req_num_0":3,
                    "passport":987654321,
                    "refer":"https://xianzhao.refer",
                    "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                    "general_trans_data":general_trans_data,
                    "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                "wnettype:2;ua:hewu_ua_11;" \
                                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_iad_id_fix", "1")

        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "aspreq get app iad_id:[11]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
