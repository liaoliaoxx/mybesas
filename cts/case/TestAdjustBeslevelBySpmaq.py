#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: keshuai
@copyright: Baidu Inc
@date: 2021-09-02
"""
from lib.feedasmodule.feedas_import import *

class TestAdjustBeslevelBySpmaq(FeedAsCase):
    """
    adjust beslevel by spmaq
    """
    OWNER = "keshuai"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common config"""
        confdict = {
                "src_num":1,
                "src_id_0":1251,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"",
                "bes_level":6,
                "shown_info":"",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2"
                        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def test_ignore_feedas_beslevel(self):
        """ test ignore feedas beslevel"""
        switches = {
                "DYNC_tu_ignore_feedas_module": "1",
                "DYNC_add_adx_trans": "1"}
        self.t.feedas.setConfsValue("switches", **switches)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_level_frame_srcids", "1251")

        confdict = {  
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":1,
            "bes_level":2,
            "passport":987654321
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_log = "bes_level[2] ignore feedas"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
