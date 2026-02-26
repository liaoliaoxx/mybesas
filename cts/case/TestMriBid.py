#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: lichaoshuai
@copyright: Baidu Inc
@date: 2024.01.04
"""
from lib.feedasmodule.feedas_import import *
import time
class TestMriBid(FeedAsCase):
    """
     test mri bid
    """
    OWNER = "lichaoshuai"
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
                                                 '{"key":"device_id", "value":"idfa_test_123" },'\
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fc_mt_whitelist_new","value_list":['\
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177"}]},' \
                                                 '{"key":"fenrun_1251","value_list":[' \
                                                     '{"key":"wi","value":"1251_wi"},' \
                                                     '{"key":"fn","value":"1251_fn"},' \
                                                     '{"key":"ctk","value":"1251_ctk"},' \
                                                     '{"key":"tu","value":"6141075"},' \
                                                     '{"key":"tm","value":"1251_tm"},' \
                                                     '{"key":"acid","value":"1251_acid"},' \
                                                     '{"key":"sdk_v","value":"1251_sdkv"},' \
                                                     '{"key":"ssp","value":"1251_ssp"},' \
                                                     '{"key":"td","value":"1251_td"},' \
                                                     '{"key":"ch","value":"1251_ch"},' \
                                                     '{"key":"nttp","value":"1251_nttp"},' \
                                                     '{"key":"app_sid","value":"1251_appsid"}]}'\
                                                 ']}'
        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_before_predictor].alive", 1)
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
                "DYNC_trace_mri_with_tag_id": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_deeproiq].enabled", 1)

        bes_prefetch_user_tokes = BesPrefetchUserTokensDict()
        bes_prefetch_user_tokes.append(**{"key": "bes_rta_prefetch", "tokens":"baidu_token,baidu_token1"})
        self.t.feedas.setReloadFile(BesPrefetchUserTokensDict, bes_prefetch_user_tokes)
                
        confdict = {"DYNC_bes_media_info":"1",
                    "DYNC_add_bes_field":"1",
                    "DYNC_notice_add_tu_appsid_fix": "1",
                    "DYNC_bes_smart_bid_fix": "1",
                    "DYNC_add_bes_related_field":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1, "DYNC_enable_rtaserver": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_trace_mri_with_tag_id": 1,
                "DYNC_add_bes_cache_log": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        
    def test_mri_bid(self):
        """ test mri bid"""
        confdict = {
            "DYNC_trace_mri_with_tag_id": "1",
            "DYNC_enable_bes_deeproiq_model": "1",
            "DYNC_ocpc_deep_trans_info":"1",
            "DYNC_enable_use_gpu_predictor":"1",
            "DYNC_enable_predictor_flow_control": "1",
            "DYNC_enable_besas_flow_control":"1",
            "DYNC_enable_predictor_flow_control_valid":"1",
            "DYNC_feedroiuserq_use_gst":"1",
            "DYNC_rta_new_gst":"1",
            "DYNC_enable_bid_mri":"1",
            "DYNC_feedas_mri_log":"1",
            "DYNC_add_trace_tag":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "enable_use_gpu_predictor_ratio", "1000")

        # set bes deeproiq
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.0, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.0, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)

        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100,
                   "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, "bsdeeproiq_value":30005}},
                   {"idea_id":2, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100,
                   "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, "bsdeeproiq_value":9999}},
                   {"idea_id":3, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100,
                   "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, "bsdeeproiq_value":100000}}
                   ]
        feedbsdata.setAd(len(update), update)
        self.t.feedas.setGflag("enable_use_gpu_predictor")
        self.t.feedas.setGflag("enable_besas_flow_control")
        self.t.feedas.setGflag("besas_platform", "beshq")
        self.t.feedas.setGflag("besas_isp", "gzbhq")
        self.t.feedas.setGflag("feedas_mri_log")
        self.t.feedas.setGflag("rta_new_gst")
        self.t.feedas.setGflag("bda_test")
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "mri capture bid success"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

