#! /usr/bin/env python:
# -*- coding: gbk -*-

"""
@author: zhijun
@copyright: Baidu Inc
@date: 2021.07.07
"""
from lib.feedasmodule.feedas_import import *
import time

class TestApplistActiveClusters(FeedAsCase):
    """ TestApplistActiveClusters """

    OWNER = "zhijun"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"",
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_component_mt", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")

        self.t.feedas.ModifyConfByCfmod("bes_level_strategy", "quality_level_budget_control.bcn_cmatch_list1", 671)
        
        confdict = {
                    "DYNC_ignore_feedadplus_and_feedas_module": "1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_fix_looklike":"1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=truncate].plugin_desc[plugin_name=show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status].alive", 1)

        # tuappsid whitelist
        tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        tuappsid_whitelist_dict.append(**{"cmatch":671, 
        "tu":"[\t5555555\ttu2\t]", "appsid": "[\t1250_appsid\tappsid2\t]"})
        self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)

    def testAddSdkData(self):
        """
        test sdk data
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1250","value_list":[' \
                                                     '{"key":"wi","value":"1250_wi"},' \
                                                     '{"key":"fn","value":"1250_fn"},' \
                                                     '{"key":"ctk","value":"1250_ctk"},' \
                                                     '{"key":"tu","value":"5555555"},' \
                                                     '{"key":"tm","value":"1250_tm"},' \
                                                     '{"key":"acid","value":"1250_acid"},' \
                                                     '{"key":"sdk_v","value":"1250_sdkv"},' \
                                                     '{"key":"ssp","value":"1250_ssp"},' \
                                                     '{"key":"td","value":"1250_td"},' \
                                                     '{"key":"ch","value":"1250_ch"},' \
                                                     '{"key":"nttp","value":"1250_nttp"},' \
                                                     '{"key":"app_sid","value":"1250_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":1,
            "passport":987654321,
            "screen_width":920,
            "screen_height":660,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "adx_req_trans":"{\"id\":\"123\",\"mobile\": {"
                    "\"pure_mode\": 1, \"carrier_id\":\"46001\","
                    "\"total_device_memory_mb\": 30000, \"device_memory_size\": 15000,"
                    "\"screen_element_density\": 2.8}}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase].models[model_name=feedwconvq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase].models[model_name=feedbeslq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_annq_active_app_cluster_num", "5")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_annq_app_max_num", "2")
        self.t.feedas.ModifyConfByCfmod("global_params", 
                "bes_annq_active_app_score_weigths", "2.9167,2.5,0.7833,0.4167,0.05")

        confdict = {
                    "DYNC_tu_ignore_feedas_module": "1",
                    "DYNC_enable_pa_mixer": "1",
                    "DYNC_enable_feedannq": "1",
                    "DYNC_enable_feedbesq": "1",
                    "DYNC_enable_feedbeslq": "1",
                    "DYNC_feedproxy_switch": "1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_fix_looklike":"1",
                    "DYNC_enable_getui_add_active_from_intent":"1",
                    "DYNC_add_adx_trans": "1",
                    "DYNC_parse_sdk_fields_to_asplog": "1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
    
        # test besannq valid for bes level 6
        self.t.feedas.setGflag("enable_feeduserq")
        self.t.feedas.setGflag("use_user_embedding")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besannq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besscvrannq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ann_search", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_adplus_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besannq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besscvrannq].enabled", 1) 
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str_list = [
            "get screenwidth ori:0, dst:0",
            "get screenheight ori:0, dst:0",
            "get screen_density ori:2.800000, dst:4",
            "get device_memory_size ori:30000, dst:2",
            "get left_memory_size ori:15000, dst:2",
            "get carrier_id ori:46001, dst:2",
        ]
        for exp_str in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
