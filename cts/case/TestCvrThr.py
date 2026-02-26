#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: liuliu08
@copyright: Baidu Inc
@date: 2017.07.23
"""
from lib.feedasmodule.feedas_import import *
import time

class TestCvrThr(FeedAsCase):
    """
    cvr thr
    """
    OWNER = "liuliu08"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """Common Configures"""
        # set request 1408-794-72    1527-908-113
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_app_sid_9999"},' \
                '{"key":"tu", "value":"test_tu_9999"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1527,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                "wnettype:2;ua:hewu_ua_11;" \
                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set plugin param value
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 113)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=113].stra_desc[name=filter].plugin_desc[plugin_name=cvr_filter].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroiq].enabled", 1)
        
        # open dict's switch
        confdict = {
                "DYNC_notice_add_tu_appsid_fix": "1",
                "DYNC_enable_feedbesroiq": "1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        # load changes
        self.t.feedas.restart()
    
    def testCvrDictReaderNotFound(self):
        """test cvr reader not found"""
        # reset dict
        bes_cvr_thr_dict = BesCvrThrDict()
        bes_cvr_thr_dict.append(**{"cmatch":908, "app_sid":"test_app_sid_9999",
            "tu":"test_tu_8888", "cvr_thr":8888})
        bes_cvr_thr_dict.append(**{"cmatch":794, "app_sid":"test_app_sid_9999",
            "tu":"test_tu_9999", "cvr_thr":7777})
        self.t.feedas.setReloadFile(BesCvrThrDict, bes_cvr_thr_dict)
        # test dict not found
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "seek cvr_thr[1000] by default"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testCvrDictReaderExists(self):
        """test cvr reader exists"""
        # Test 1
        # reset dict
        bes_cvr_thr_dict = BesCvrThrDict()
        bes_cvr_thr_dict.append(**{"cmatch":794, "app_sid":"test_app_sid_9999",
            "tu":"test_tu_9999", "cvr_thr":7777})
        bes_cvr_thr_dict.append(**{"cmatch":908, "app_sid":"0",
            "tu":"0", "cvr_thr":6666})
        self.t.feedas.setReloadFile(BesCvrThrDict, bes_cvr_thr_dict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        # test dict hit by cmatch 0 0
        exp_str = "cvr_thr seek cmatch, cvr_thr[6666]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # Test 2
        # append dict
        bes_cvr_thr_dict.append(**{"cmatch":908, "app_sid":"test_app_sid_9999",
            "tu":"0", "cvr_thr":5555})
        self.t.feedas.setReloadFile(BesCvrThrDict, bes_cvr_thr_dict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        # test dict hit by cmatch appsid 0
        exp_str = "cvr_thr seek cmatch, app_sid, cvr_thr[5555]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # Test 3
        # append dict
        bes_cvr_thr_dict.append(**{"cmatch":908, "app_sid":"0",
            "tu":"test_tu_9999", "cvr_thr":4444})
        self.t.feedas.setReloadFile(BesCvrThrDict, bes_cvr_thr_dict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        # test dict hit by cmatch 0 tu
        exp_str = "cvr_thr seek cmatch, tu, cvr_thr[4444]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # Test 4
        # append dict
        bes_cvr_thr_dict.append(**{"cmatch":908, "app_sid":"test_app_sid_9999",
            "tu":"test_tu_9999", "cvr_thr":9999})
        self.t.feedas.setReloadFile(BesCvrThrDict, bes_cvr_thr_dict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        # test dict hit by cmatch appsid tu
        exp_str = "cvr_thr seek cmatch, app_sid, tu, cvr_thr[9999]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


