#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: lvzhihao
@copyright: Baidu Inc
@date: 2023.08.19
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesAttetion(FeedAsCase):
    """
    TestBesAttetion
    """
    OWNER = "zhaorutao"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """
        initial
        """
        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":3,
            "passport":32432432,
            "baidu_id":"baiduid123",
            "req_print":"wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:cuid123"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def testBesClkConvFea(self):
        """
        test bes clk conv profile fea
        """
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_set_no_upin_srcids", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_attention_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_clk_conv_profile_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_entity_dev", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_dev_entity_clk_conv_1m_profile_address_log", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clk_conv_profile_xbox_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "novel_scene_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feednnnsq_srcids", "1251")

        mapperdata = FeedAsXboxStubData()
        xboxData = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "bes_clk_conv_profile_day30":
                        "1-0|710:1-0|32687435:1-0|263200149430:1-0|%20:1-0|16542:1-0|7189450:1-0|"+
                        "dd178b90_cpr:1-0|107120:1-0|13:1-0|dd178b90:1-0|4:1-0|60990876:1-0|200805:1-0",
                    "bes_clk_conv_profile_day7": "-", \
                    "bes_refresh_state": "1", "bes_refresh_count": "10", \
                    "bes_realtime_total_status": "123-2", \
                    "bes_realtime_ideaid_status": "72480628588:1-0%0270611234838:1-0", \
                    "bes_realtime_mtid_status": "3176:53-2%0216515:62-0", \
                    "dev_entity_clk_1m_cate_profile": "1", \
                    "dev_entity_cv_1m_cate_profile": "2", \
                    "bes_address_level": "3", \
                    "dev_entity_clk_1m_profile": "4", \
                    "dev_entity_cv_1m_profile": "5",
                }
        }
        xboxInfo = [xboxData]
        mapperdata.setBesClkConvProfile_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.setGflag("enable_feednnnsq")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=unified_predict_phase]." +
                                        "models[model_name=feednnnsq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", "1")
        confdict = {"DYNC_enable_feednnnsq": "1",
                    "DYNC_feedproxy_switch": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 111, "bid": 100, "ad_type": 4, "q_value": 20000},
                  {"idea_id": 222, "bid": 100, "ad_type": 4, "q_value": 20000},
                  {"idea_id": 333, "bid": 100, "ad_type": 4, "q_value": 20000}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feednnnsq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feednnnsq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feednnnsq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeednnnsqData(results)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # exp_str = "bes_clk_conv_total_profile_day30:[1-0]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "bes_clk_conv_cmatch_profile_day30:[710:1-0]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "get_bes_address_level [3]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_dev_entity_clk_1m_cate_profile: [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_dev_entity_cv_1m_cate_profile: [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_dev_entity_clk_1m_profile: [4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_dev_entity_cv_1m_profile: [5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))