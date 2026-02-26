#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhangweidong04 
@copyright: Baidu Inc
@date: 2021.07.13
"""
from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsLSRedisStubData, AssertTrue
import time
class TestBesctcvruserqTransAdjustQValueToBs(FeedAsCase):
    """
    test besctcvruserq trans adjust q value to bs
    """
    OWNER = "zhangweidong04"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """ set up """
        confdict = {
            "src_num":1, 
            "src_id_0":1092,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"i_am_baiduid",
            "req_print":"wadptid:1;wuid:11;wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
                                                                                    
    def testTransAdjustQValueToBs(self):
        """  
        test trans adjust q value to bs
        """
        confdict = {
            "DYNC_add_pa_interest":"1",
            "DYNC_enable_besctcvruserq_trans_info_adjust_q_value":"1",
            "DYNC_enable_besctcvruserq":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "trans is_bes_ctcvrq_adjust_q_value [0] to feedproxy"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testTransCvrqCaliToBs(self):
        """  
        test trans cvrq cali to bs
        """
        confdict = {
            "DYNC_add_pa_interest":"1",
            "DYNC_enable_besctcvruserq_trans_info_cvrq_cali":"1",
            "DYNC_enable_besctcvruserq":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "trans enable_besctcvrq_cvrq_cali [0] to feedproxy"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testTransBsCtrqToBs(self):
        """  
        test trans bs ctrq to bs
        """
        confdict = {
            "DYNC_add_pa_interest":"1",
            "DYNC_enable_bes_bs_ctrq":"1",
            "DYNC_enable_besctcvruserq":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "trans enable_bes_bs_ctrq [0] to feedproxy"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testTransUsingMiningtypeToBs(self):
        """  
        test trans bs ctrq to bs
        """
        confdict = {
            "DYNC_add_pa_interest":"1",
            "DYNC_enable_bes_bs_ctrq":"1",
            "DYNC_enable_besctcvruserq":"1",
            "DYNC_enable_bes_cvrq_use_mining_type": "1",
            "DYNC_enable_bes_ctrq_use_mining_type": "1",
            "DYNC_enable_bes_bs_deep_cvrq": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "trans enable_bes_cvrq_use_mining_type [0] to feedproxy"
        exp_str = "trans enable_bes_cvrq_use_mining_type [0] to feedproxy"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
