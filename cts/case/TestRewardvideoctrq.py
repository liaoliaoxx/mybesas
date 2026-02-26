#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: shixinlei01
@copyright: Baidu Inc
@date: 2018.12.12
"""
from lib.feedasmodule.feedas_import import *
import time

class TestRewardvideoctrqCase(FeedAsCase):
    """
    rewardvideoctrq
    """

    OWNER = "wangyuhang05"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1408", "value_list":[' \
                    '{"key":"wi","value":"1408_wi"},' \
                    '{"key":"fn","value":"1408_fn"},' \
                    '{"key":"ctk","value":"1408_ctk"},' \
                    '{"key":"tu","value":"1408_tu"},' \
                    '{"key":"adclass", "value":"1408_adclass"},' \
                    '{"key":"tm","value":"1408_tm"},' \
                    '{"key":"acid","value":"1408_acid"},' \
                    '{"key":"sdk_v","value":"1408_sdkv"},' \
                    '{"key":"ssp","value":"1408_ssp"},' \
                    '{"key":"td","value":"1408_td"},' \
                    '{"key":"ch","value":"1408_ch"},' \
                    '{"key":"nttp","value":"1408_nttp"},' \
                    '{"key":"app_sid","value":"1408_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1408,
            "req_num_0":1,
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

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 72)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1408].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1408].gid",
                "72")


    def testRewardvideoctrqEnabled(self):
        """test src_id=1408 cmatch rewardvideoctrq enabled """
        confdict = {"DYNC_enable_rewardvideoctrq": "1",
                    "DYNC_feedproxy_switch": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=rewardvideoctrq].enabled",
            1)
        self.t.feedas.ModifyConfByCfmod("global_params", "rewardvideoctrq_srcids", "1408")
        self.t.feedas.setGflag("enable_feedproxy", "yes")

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "rewardvideoctrq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "rewardvideoctrq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "rewardvideoctrq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setRewardvideoctrqData(results)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 111, "bid": 100, "ad_type": 4, "q_value": 20000},
                  {"idea_id": 222, "bid": 100, "ad_type": 4, "q_value": 20000},
                  {"idea_id": 333, "bid": 100, "ad_type": 4, "q_value": 20000}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "rewardvideoctrq_condition: rewardvideoctrq is need."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str2 = "rewardvideoctrq value [233000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str2))

