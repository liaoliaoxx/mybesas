#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wangwenjing05
@copyright: Baidu Inc
@date: 2021.11.25
"""
from lib.feedasmodule.feedas_import import *
import time
class TestBsroiqCompleteAsroiq(FeedAsCase):
    """
    bes roiq complete as roiq
    """
    OWNER = "wangwenjing05"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """common settings"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":4,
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1288].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1288].gid",
                "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "ocpx_process_post_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "recv_predictor_async_new].alive", 1)
        confdict = {
            "DYNC_adv_add_ori_bid": "1",
            "DYNC_notice_add_tu_appsid_fix": "1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        confdict = { "DYNC_ocpc_feedback": "1" }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")
    
    def test_bsroiq_complete_asroiq(self):
        """test_bsroiq_complete_asroiq"""
        confdict = {
            "DYNC_enable_feedbesroihq": "1",
            "DYNC_ctcvrq_value_from_bs":"1",
            "DYNC_besasq_use_bsq_as_default":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc"
                "[plugin_name=set_status].plugin_params.bsroiq_complete_asroiq", 1)
        
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            # level 4 unitid
            {"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 4,
             "idea_id": 1, "bid": 300, "bid_type": 3, "ocpc_level":2,
             "ocpc_bid":15000, "roi_q_value":80000, "ctcvrq_value": 30001, "trans_type": 1},
            {"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 4,
             "idea_id": 30033, "bid": 300, "bid_type": 3, "ocpc_level":2,
             "ocpc_bid": 15000, "roi_q_value": 80000, "ctcvrq_value": 30003, "trans_type": 1}
                  ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        results = [{"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.0, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results": 
                    [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        # test unitid
        exp_str = "bsroiq_complete_asroiq adv[1] will be completed by bsroiq[0->30001]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #exp_str = "adv[30033] will be completed by bsroiq[2000->30003]"
        #AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
