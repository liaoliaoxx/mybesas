#! /usr/bin/env python:
# -*- coding: gbk -*-

"""
@author: liupeisen
@copyright: Baidu Inc
@date: 2020.10.20
"""
from lib.feedasmodule.feedas_import import *
import time

class TestGetuiForBesAnn(FeedAsCase):
    """ TestGetuiForBesAnn """

    OWNER = "liupeisen"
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
                    "DYNC_fix_looklike":"1",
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

    def testGetuiForBesAnn(self):
        """
        testGetuiForBesAnn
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
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase].models[model_name=feedwconvq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase].models[model_name=feedbeslq].enabled", 1)

        confdict = {
                    "DYNC_tu_ignore_feedas_module": "1",
                    "DYNC_enable_pa_mixer": "1",
                    "DYNC_enable_feedannq": "1",
                    "DYNC_enable_feedbesq": "1",
                    "DYNC_enable_feedbeslq": "1",
                    "DYNC_feedproxy_switch": "1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_fix_looklike":"1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
       
        tu_bes_level_dict = TuBesLevelDict()
        tu_bes_level_dict.append(**{"tu":"5555555", "bes_level":"6"})
        self.t.feedas.setReloadFile(TuBesLevelDict, tu_bes_level_dict)


        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": { 
                    "feed_ad_clk_entity_list": [ 
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1}, 
                            {"name": "consume_level", "id": 0}, 
                            {"name": "consume_behavior", "id": 0},]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]    
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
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

        exp_str = "ignore besannq"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besannq_condition: besannq is need"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get consume_level feature[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get consume_behavior feature[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get mobile_brand feature[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get mobile_language feature[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get life feature[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get get_getui_interest feature[1|0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get get_getui_interest_weight feature weight[2|1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get get_getui_applist feature[2|3|0]"


    def testGetuiUserVecForBesAnn(self):
        """
        testGetuiUserVecForBesAnn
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
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase].models[model_name=feedwconvq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase].models[model_name=feedbeslq].enabled", 1)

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
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
       
        tu_bes_level_dict = TuBesLevelDict()
        tu_bes_level_dict.append(**{"tu":"5555555", "bes_level":"6"})
        self.t.feedas.setReloadFile(TuBesLevelDict, tu_bes_level_dict)


        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": { 
                    "feed_ad_clk_entity_list": [ 
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1}, 
                            {"name": "consume_level", "id": 0}, 
                            {"name": "consume_behavior", "id": 0},]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186],
                            "user_vec": {"val": [0.115790, 0.745778, 0.501154]},
                            "items": [
                                {"appid": 11579007277652786164, "idf": 0.5, 
                                    "act_days": [3, 7, 15, 30, 90], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 7457780299815119501, "idf": 0.3, 
                                    "act_days": [1, 3, 8, 15, 60], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 5011545345930147186, "idf": 0.8, 
                                    "act_days": [2, 2, 2, 2, 2], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 60]}
                            ]
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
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

        exp_str = "ignore besannq"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besannq_condition: besannq is need"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_getui_uservec begin"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "getui_user_vector ori_size[3] new_size[8] uservec[0.115790|0.745778|0.501154|0.0|0.0|0.0|0.0|0.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 获取不到的情况用默认值替代
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_new_intent", "0")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_getui_add_active_from_intent", "0")
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "getui_user_vector feature is null:[0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


