#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: xuxueyi
@copyright: Baidu Inc
@date: 2019.8.5
"""
from lib.feedasmodule.feedas_import import *
import time

class TestTuPamixerFilter(FeedAsCase):
    """
     pamixer filter case
    """
    OWNER = "xuxueyi"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """tu pamixer filter"""

    def testPamixerFilter(self):
        """tu pamixer filter"""
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1250","value_list":[' \
                                                     '{"key":"wi","value":"1250_wi"},' \
                                                     '{"key":"fn","value":"1250_fn"},' \
                                                     '{"key":"ctk","value":"1250_ctk"},' \
                                                     '{"key":"tu","value":"1234567"},' \
                                                     '{"key":"tm","value":"1250_tm"},' \
                                                     '{"key":"acid","value":"1250_acid"},' \
                                                     '{"key":"sdk_v","value":"1250_sdkv"},' \
                                                     '{"key":"ssp","value":"1250_ssp"},' \
                                                     '{"key":"td","value":"1250_td"},' \
                                                     '{"key":"ch","value":"1250_ch"},' \
                                                     '{"key":"nttp","value":"1250_nttp"},' \
                                                     '{"key":"app_sid","value":"1250_appsid"}]}'\
                                                 ']}'
        confdict = {
                "DYNC_tu_pamixer_filter_on": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        tuPamixerFilterDict = TuPamixerFilterDict()
        tuPamixerFilterDict.append(**{"tu": "1234567"})
        self.t.feedas.setReloadFile(TuPamixerFilterDict, tuPamixerFilterDict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "tu[1234567] found in tu_pamixer_filter_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

