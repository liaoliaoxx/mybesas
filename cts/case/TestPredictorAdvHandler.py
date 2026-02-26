#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: keshuai
@copyright: Baidu Inc
@date: 2021-10-21
"""
from lib.feedasmodule.feedas_import import *

class TestPredictorAdvHandler(FeedAsCase):
    """
    Test PredictorAdvHandler
    """
    OWNER = "keshuai"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common config"""
        pass

    def test_elastic_framework_control_predictor(self):
        """ test elastic framework control predictor """
        confdict = {
                "src_num":1,
                "src_id_0":1301,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":""
                }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        switches = {
                "DYNC_enable_feedbesroihq": 1,
        }
        self.t.feedas.setConfsValue("switches", **switches)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]."\
                        "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."\
                        "models[model_name=feedbesroihq].adv_response_handler", "besroihq_handler")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1301")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0")

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, "ad_type":4, \
                        "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 1, "media_category": 11},
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2, "bid":2000, "ad_type":4, \
                        "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3, "media_category": 22}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "model[feedbesroihq] use adv_response_handler to parser predictor results"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1] parse feedbesroihq value [11000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] parse feedbesroihq value [12000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

