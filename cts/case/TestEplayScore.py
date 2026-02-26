#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: hongzhiyu
@copyright: Baidu Inc
@date: 2022.0.27
"""
from lib.feedasmodule.feedas_import import *
import time

class TestEplayScore(FeedAsCase):
    """
    TestEplayScore
    """
    OWNER = "hongzhiyu"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """general conf"""
        confdict = {
            "DYNC_eplay_charge_fix":"1",
            "DYNC_eplay_bid_fix":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # pv conf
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
                "src_infos[src_id=1408].gid",
                "72")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=calc_score]." \
                "plugin_desc[plugin_name=calc_eplay_score].alive", 1)
                
    def testEplayBidFix(self):
        """testEplayBidFix"""
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":25000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

         # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000, "trans_form":1,
                "general_trans_info":{}},
            ### ocpc
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000, "trans_form":1,
                "general_trans_info":{}},
            ### ocpc
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 15, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000, "trans_form":1,
                "general_trans_info":{}},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_srcids", "1408")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=72].stra_desc[name=calc_score]" \
                ".plugin_desc[plugin_name=calc_eplay_score].plugin_params.exchange_pricesortq_in_eplay", \
                3500)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[311] pricesort_q[3105] < exchange_pricesortq_in_eplay[3500]!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[311] eplay_bid[0] after eplay_bid_fix!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testEplayDeepBid(self):
        """ testEplayDeepBid """
        """testEplayBidFix"""
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":25000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111, "mt_id": 16518,
                "winfo_id": 111, "match_type": 14, "mining_type": 0, "trans_form":1,
                "ocpc_level":2, "ocpc_bid":15000, "roi_q_value":1000, "trans_form":1,
                "general_trans_info":
                    {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":4000000}},
            ### ocpc
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211, "mt_id": 16518,
                "winfo_id": 211, "match_type": 14, "mining_type": 0, "trans_form":1,
                "ocpc_level":2, "ocpc_bid":15000, "roi_q_value":1000, "trans_form":1,
                "general_trans_info":
                    {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":4000000}},
            ### ocpc
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311, "mt_id": 16518,
                "winfo_id": 311, "match_type": 15, "mining_type": 0, "trans_form":1,
                "ocpc_level":2, "ocpc_bid":15000, "roi_q_value":1000, "trans_form":1,
                "deep_ocpc_bid": 3000,
                "general_trans_info":
                    {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":4000000}},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_trans_id_from_feedbs", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info_to_tianlu", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_eplay_deep_bid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_eplay_pricesortscore_use_pricesortq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_into_print_simu", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_srcids", "1408")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=72].stra_desc[name=calc_score]" \
                ".plugin_desc[plugin_name=calc_eplay_score].plugin_params.exchange_pricesortq_in_eplay", \
                3500)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1408)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1408].stra_desc[name=smart_bid]" \
                ".plugin_desc[plugin_name=ocpc_deep_obid_pk].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1408].stra_desc[name=smart_bid]" \
                ".plugin_desc[plugin_name=ocpc_deep_obid_pk].plugin_params.exchange_ratio_in_eplay_deep_bid", 1.0)
        

        # conf for ceplayq, eplay_convq
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_srcids", '1249,1250,1251,1288,1408,1609,1527')
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", '1')
        self.t.feedas.ModifyConfByCfmod("global_params", "feedeplayq_mtids", "16518,16525,16532,16538,16510")
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_mtids", "16518,16525,16532,16538,16510")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", '1')

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[72].gid", 1)
        str = "gid_conf[gid=72].stra_desc[name=data_prepare]"
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=interact_with_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=eplay_convq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=ceplayq_eplay_convq].enabled", 1)

        # conf for roiq, deep_roiq  
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedbes_roiq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_feedbesroihq", "1")
        self.t.feedas.setGflag("feedbes_roiq")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1249,1250,1251,1288,1408,1609,1527")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1249,1250,1251,1288,1408,1609,1527")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1249,1250,1251,1288,1408,1609,1527")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_deeproiq].enabled", 1)

        # set ceplayq,eplay_convq stub
        results_ceplayq = [
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.2, "pv": 1, "is_pv_conf": False},
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.3, "pv": 1, "is_pv_conf": False}
                ]
            },
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.9, "pv": 1, "is_pv_conf": False}, 
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.222, "pv": 1, "is_pv_conf": False}
                ]
            },
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.1, "pv": 1, "is_pv_conf": False},
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.3, "pv": 1, "is_pv_conf": False}
                ]
            }
        ]
        self.t.new_predictor_stub.setceplayqEplayconvqData(results_ceplayq)

        # set deep_roiq stub
        results_deeproiq = [
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01202, "pv": 1, "is_pv_conf": False},
                    ]
                },
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01202, "pv": 1, "is_pv_conf": False},
                    ]
                },
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01202, "pv": 1, "is_pv_conf": False},
                    ]
                },
            ]
        results_roiq = [
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.095, "pv": 1, "is_pv_conf": False}
                    ]
                },
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.095, "pv": 1, "is_pv_conf": False}
                    ]
                },
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.095, "pv": 1, "is_pv_conf": False}
                    ]
                }
            ]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[311] pricesort_q[3105] < exchange_pricesortq_in_eplay[3500]!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[311],eplay_convq[10000],eplay_deep_convq[300000], eplay_bid[133], deep_eplay_bid[12000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[311] eplay_deep_bid[490], max_eplay_deep_bid[490],  exchange_ratio_in_eplay_deep_bid[1.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testEplayDeepBidRepair(self):
        """ testEplayDeepBidRepair """
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":25000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111, "mt_id": 16518,
                "winfo_id": 111, "match_type": 14, "mining_type": 0, "trans_form":1,
                "ocpc_level":2, "ocpc_bid":15000, "roi_q_value":1000, "trans_form":1,
                "general_trans_info":
                    {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":4000000}},
            ### ocpc
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211, "mt_id": 16518,
                "winfo_id": 211, "match_type": 14, "mining_type": 0, "trans_form":1,
                "ocpc_level":2, "ocpc_bid":15000, "roi_q_value":1000, "trans_form":1,
                "general_trans_info":
                    {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":4000000}},
            ### ocpc
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311, "mt_id": 16518,
                "winfo_id": 311, "match_type": 15, "mining_type": 0, "trans_form":1,
                "ocpc_level":2, "ocpc_bid":15000, "roi_q_value":1000, "trans_form":1,
                "deep_ocpc_bid": 3000,
                "general_trans_info":
                    {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":4000000}},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_eplay_deep_bid_repair", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_trans_id_from_feedbs", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info_to_tianlu", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_eplay_deep_bid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_eplay_pricesortscore_use_pricesortq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_into_print_simu", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_srcids", "1408")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=72].stra_desc[name=calc_score]" \
                ".plugin_desc[plugin_name=calc_eplay_score].plugin_params.exchange_pricesortq_in_eplay", \
                3500)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1408)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1408].stra_desc[name=smart_bid]" \
                ".plugin_desc[plugin_name=ocpc_deep_obid_pk].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1408].stra_desc[name=smart_bid]" \
                ".plugin_desc[plugin_name=ocpc_deep_obid_pk].plugin_params.exchange_ratio_in_eplay_deep_bid", 1.0)
        

        # conf for ceplayq, eplay_convq
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_srcids", '1249,1250,1251,1288,1408,1609,1527')
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", '1')
        self.t.feedas.ModifyConfByCfmod("global_params", "feedeplayq_mtids", "16518,16525,16532,16538,16510")
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_mtids", "16518,16525,16532,16538,16510")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", '1')

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[72].gid", 1)
        str = "gid_conf[gid=72].stra_desc[name=data_prepare]"
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=interact_with_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=eplay_convq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=ceplayq_eplay_convq].enabled", 1)

        # conf for roiq, deep_roiq  
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedbes_roiq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_feedbesroihq", "1")
        self.t.feedas.setGflag("feedbes_roiq")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1249,1250,1251,1288,1408,1609,1527")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1249,1250,1251,1288,1408,1609,1527")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1249,1250,1251,1288,1408,1609,1527")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_deeproiq].enabled", 1)

        # set ceplayq,eplay_convq stub
        results_ceplayq = [
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.2, "pv": 1, "is_pv_conf": False},
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.3, "pv": 1, "is_pv_conf": False}
                ]
            },
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.9, "pv": 1, "is_pv_conf": False}, 
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.222, "pv": 1, "is_pv_conf": False}
                ]
            },
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.1, "pv": 1, "is_pv_conf": False},
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.3, "pv": 1, "is_pv_conf": False}
                ]
            }
        ]
        self.t.new_predictor_stub.setceplayqEplayconvqData(results_ceplayq)

        # set deep_roiq stub
        results_deeproiq = [
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01202, "pv": 1, "is_pv_conf": False},
                    ]
                },
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01202, "pv": 1, "is_pv_conf": False},
                    ]
                },
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01202, "pv": 1, "is_pv_conf": False},
                    ]
                },
            ]
        results_roiq = [
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.095, "pv": 1, "is_pv_conf": False}
                    ]
                },
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.095, "pv": 1, "is_pv_conf": False}
                    ]
                },
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.095, "pv": 1, "is_pv_conf": False}
                    ]
                }
            ]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[311],eplay_convq[10000],eplay_deep_convq[300000], eplay_bid[133], deep_eplay_bid[3864734]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[211],eplay_convq[10000],eplay_deep_convq[222000], eplay_bid[150], deep_eplay_bid[2385814]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testEplayTranstypeCpmratio(self):
        """ testEplayDeepBidRepair """
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":25000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111, "mt_id": 16518,
                "winfo_id": 111, "match_type": 14, "mining_type": 0, "trans_form":1,
                "ocpc_level":2, "ocpc_bid":15000, "roi_q_value":1000, "trans_form":1,
                "general_trans_info":
                    {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":4000000}},
            ### ocpc
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 3,
                "user_id":21111111, "plan_id": 211, "unit_id": 211, "mt_id": 16518,
                "winfo_id": 211, "match_type": 14, "mining_type": 0, "trans_form":1,
                "ocpc_level":2, "ocpc_bid":15000, "roi_q_value":1000, "trans_form":1,
                "general_trans_info":
                    {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":4000000}},
            ### ocpc
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 4,
                "user_id":31111111, "plan_id": 311, "unit_id": 311, "mt_id": 16518,
                "winfo_id": 311, "match_type": 15, "mining_type": 0, "trans_form":1,
                "ocpc_level":2, "ocpc_bid":15000, "roi_q_value":1000, "trans_form":1,
                "deep_ocpc_bid": 3000,
                "general_trans_info":
                    {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":4000000}},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_eplay_deep_bid_repair", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_trans_id_from_feedbs", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info_to_tianlu", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_eplay_deep_bid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_eplay_pricesortscore_use_pricesortq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_into_print_simu", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_transtype_cpmratio", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_srcids", "1408")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=72].stra_desc[name=calc_score]" \
                ".plugin_desc[plugin_name=calc_eplay_score].plugin_params.exchange_pricesortq_in_eplay", \
                3500)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1408)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1408].stra_desc[name=smart_bid]" \
                ".plugin_desc[plugin_name=ocpc_deep_obid_pk].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1408].stra_desc[name=smart_bid]" \
                ".plugin_desc[plugin_name=ocpc_deep_obid_pk].plugin_params.exchange_ratio_in_eplay_deep_bid", 1.0)
        

        # conf for ceplayq, eplay_convq
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_srcids", '1249,1250,1251,1288,1408,1609,1527')
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", '1')
        self.t.feedas.ModifyConfByCfmod("global_params", "feedeplayq_mtids", "16518,16525,16532,16538,16510")
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_mtids", "16518,16525,16532,16538,16510")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", '1')

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[72].gid", 1)
        str = "gid_conf[gid=72].stra_desc[name=data_prepare]"
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=interact_with_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=eplay_convq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=ceplayq_eplay_convq].enabled", 1)

        # conf for roiq, deep_roiq  
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedbes_roiq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_feedbesroihq", "1")
        self.t.feedas.setGflag("feedbes_roiq")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1249,1250,1251,1288,1408,1609,1527")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1249,1250,1251,1288,1408,1609,1527")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1249,1250,1251,1288,1408,1609,1527")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_deeproiq].enabled", 1)

        # set ceplayq,eplay_convq stub
        results_ceplayq = [
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.2, "pv": 1, "is_pv_conf": False},
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.3, "pv": 1, "is_pv_conf": False}
                ]
            },
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.9, "pv": 1, "is_pv_conf": False}, 
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.222, "pv": 1, "is_pv_conf": False}
                ]
            },
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.1, "pv": 1, "is_pv_conf": False},
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.3, "pv": 1, "is_pv_conf": False}
                ]
            }
        ]
        self.t.new_predictor_stub.setceplayqEplayconvqData(results_ceplayq)

        # set deep_roiq stub
        results_deeproiq = [
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01202, "pv": 1, "is_pv_conf": False},
                    ]
                },
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01202, "pv": 1, "is_pv_conf": False},
                    ]
                },
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01202, "pv": 1, "is_pv_conf": False},
                    ]
                },
            ]
        results_roiq = [
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.095, "pv": 1, "is_pv_conf": False}
                    ]
                },
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.095, "pv": 1, "is_pv_conf": False}
                    ]
                },
                {"instance_error_no": 0, "instance_results": \
                    [
                        {"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.095, "pv": 1, "is_pv_conf": False}
                    ]
                }
            ]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "trans_type[4] eplay_cpm_ratio[0.50]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans_type[3] eplay_cpm_ratio[0.01]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "before, idea:[111] trans_type:[1] cpmratio:[1.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "before, idea:[211] trans_type:[3] cpmratio:[1.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "before, idea:[311] trans_type:[4] cpmratio:[1.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "after, idea:[211] trans_type:[3] cpmratio:[0.01]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "after, idea:[311] trans_type:[4] cpmratio:[0.50]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


