#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: keshuai
@copyright: Baidu Inc
@date: 2020-12-01
"""
from lib.feedasmodule.feedas_import import *

class TestParseEpvq(FeedAsCase):
    """
    epvq流量分级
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
                "epvq_level":1,
                "shown_info":"",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2"
                        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def test_adjust_bes_level_by_srcid(self):
        """ test adjust bes_level by srcid"""

        switches = {"DYNC_adjust_bes_level":"1"}
        self.t.feedas.setConfsValue("switches", **switches)

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_level_frame_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "adjust_bes_level_by_epvq_level", "\`0,FLOW[1251]=3")

        self.t.feedas.restart();
        self.t.tester.sendReq()

        exp_str = "update bes_level from[6] to[3] since epvq_level[1] srcid[1251]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

