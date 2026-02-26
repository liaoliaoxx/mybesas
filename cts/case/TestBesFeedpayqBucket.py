#!/usr/bin/env python
# -*- coding: gbk -*-

################################################################################
#
# Copyright (c) 2021 Baidu.com, Inc. All Rights Reserved
#
################################################################################

"""
This module provide service.

Author:xuanshiyang
Date:   2021/04/13 16:33:45
"""
from lib.feedasmodule.feedas_import import *
import time
class TestBesFeedpayq(FeedAsCase):
    """
    bes_feedpayq_bucket case
    """
    OWNER = "xuanshiyang"
    RESTART = False
    quick = []
    slow = []
    daily = []
    ignorelist = ["ALL"] # TODO: need fix
    def setUp(self):
        """public conf"""
        confdict = {
            "DYNC_seperate_feedroiq_dnn": "1",
            "DYNC_enable_seperate_deeproiq_model":"1",
            "DYNC_ocpc_deep_trans_info":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_ocpc_deep_log_print":"1",
            "DYNC_enable_ocpc_deep_obid_pk":"1",
            "DYNC_ocpc_deep_linear_weighted_bid":"1",
            "DYNC_get_ocpc_deep_bid_weight_from_dict":"1",
            "DYNC_deep_bid_info_to_tainlu":"1",
            "DYNC_enable_ocpc_bid_and_coe_monitor":"1",
            "DYNC_enable_feedpayq":"1",
            "DYNC_enable_bes_feedpayq_bucket":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_predict_phase]"
                                                                ".models[model_name=feedroiq_dnn_activate].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_predict_phase]"
                                                                ".models[model_name=feedroiq_dnn_activate]"
                                                                ".package_size", 3)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_predict_phase]"
                                                                ".models[model_name=feedroiq_deep_general].enabled", 1)

        self.t.feedas.ModifyConfByCfmod("global_params", "deep_general_transtypes", "26")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                                                           ".plugin_desc[plugin_name=set_status_before_predictor]"
                                                           ".alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                                                           ".plugin_desc[plugin_name=ocpx_process_post_predictor]"
                                                           ".alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                                                           ".plugin_desc[plugin_name=ocpx_process_post_predictor]"
                                                           ".plugin_params.is_set_roi_sortq_as_roiq", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=smart_bid]"
                                                           ".plugin_desc[plugin_name=ocpc_deep_obid_pk].alive", 1)

        # feedpayq
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_predict_phase]"
                                                                ".models[model_name=feedpayq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=smart_bid]"
                                                           ".plugin_desc[plugin_name=feedpayq_bid_ratio].alive", 0)
        # set bes_feedpayq_bucket
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=smart_bid]"
                                       ".plugin_desc[plugin_name=bes_feedpayq_bucket_bid_ratio].alive", 1)

        # set feedbs:
        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            {"idea_id":13785060401, "unit_id":3785060401, "plan_id":300001, "user_id":4001, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            {"idea_id":23785060401, "unit_id":3785060402, "plan_id":300002, "user_id":4002, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            {"idea_id":33785060401, "unit_id":3785060403, "plan_id":300003, "user_id":4003, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}}
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set roiq
        results = [
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "feedroiq_dnn_activate", "q": 0.1, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "feedroiq_dnn_activate", "q": 0.1, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "feedroiq_dnn_activate", "q": 0.1, "pv": 1, "is_pv_conf": False}]}
        ]
        self.t.new_predictor_stub.setFeedroiqDnnActivateData(results)

        # set deeproiq
        results = [
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.025, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.025, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.025, "pv": 1, "is_pv_conf": False}]}
        ]
        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results)

        # set feedpayq
        results = [
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "feedpayq", "q": 0.020000, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "feedpayq", "q": 0.040000, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "feedpayq", "q": 0.060000, "pv": 1, "is_pv_conf": False}]}
        ]
        self.t.new_predictor_stub.setFeedpayqData(results)

        # deep bid weight dict
        ocpc_deep_bid_weight = OcpcDeepBidWeight()
        ocpc_deep_bid_weight.append(
            **{"dim":1, "cmatch":545, "deep_trans_type":26, "ad_id":"3785060401", "weight_value":1.0})
        ocpc_deep_bid_weight.append(
            **{"dim":2, "cmatch":545, "deep_trans_type":26, "ad_id":"300002", "weight_value":1.0})
        ocpc_deep_bid_weight.append(
            **{"dim":3, "cmatch":545, "deep_trans_type":26, "ad_id":"4003", "weight_value":1.0})
        self.t.feedas.setReloadFile(OcpcDeepBidWeight, ocpc_deep_bid_weight)

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":20,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                                 "{\"key\":\"device_id\",\"value\":\"idfa_test_123\"}"
                                 "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wnettype:3;wosid:2;"
                        "wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def testFeedpayqAsHis(self):
        """test bes feedpayq his multiply k"""
        self.t.feedas.ModifyConfByCfmod("global_params", "feedpayq_usage_type", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=smart_bid]"
                                                           ".plugin_desc[plugin_name=bes_feedpayq_bucket_bid_ratio]"
                                                           ".plugin_params.feedpayq_bid_ratio_max", 5.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=smart_bid]"
                                                           ".plugin_desc[plugin_name=bes_feedpayq_bucket_bid_ratio]"
                                                           ".plugin_params.feedpayq_bid_ratio_min", 0.5)

        # feedpayq dict
        feedpayq_dict = FeedpayqDict()
        feedpayq_dict.append(
            **{"dim":1, "feedpayq_usage_type":1, "id":3785060401, "value":50000})
        feedpayq_dict.append(
            **{"dim":2, "feedpayq_usage_type":1, "id":300002, "value":50000})
        feedpayq_dict.append(
            **{"dim":3, "feedpayq_usage_type":1, "id":4003, "value":50000})
        self.t.feedas.setReloadFile(FeedpayqDict, feedpayq_dict)

        # bes feedpayq bucket dict
        bes_feedpayq_bucket_dict = BesFeedpayqBucketDict()
        bes_feedpayq_bucket_dict.append(
            **{"fixed_num": 1, "his_val": 50000, "bucket": 
                "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]"})
        self.t.feedas.setReloadFile(BesFeedpayqBucketDict, bes_feedpayq_bucket_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = [
            "bes_feedpayq_bucket seek: bes_feedpayq_all_avg[50000]",
            "bes_feedpayq_bucket seek: q_thresh[10000], k_val[1.00]",
            "bes_feedpayq_bucket seek: q_thresh[20000], k_val[2.00]",
            "bes_feedpayq_bucket seek: q_thresh[30000], k_val[3.00]",
            "bes_feedpayq_bucket seek: q_thresh[40000], k_val[4.00]",
            "bes_feedpayq_bucket seek: q_thresh[50000], k_val[5.00]",
            "bes_feedpayq_bucket_bid_ratio: adv[13785060401] bid[79] feedpayq_bid_ratio[0.800000] " + 
            "bes_feedpayq_k_val[2.00]", # 100 * (20000/50000) * 2.0
            "bes_feedpayq_bucket_bid_ratio: adv[23785060401] bid[320] feedpayq_bid_ratio[3.200000] " + 
            "bes_feedpayq_k_val[4.00]", # 100 * (40000/50000) * 4.0
            "bes_feedpayq_bucket_bid_ratio: adv[33785060401] bid[500] feedpayq_bid_ratio[5.000000] " + 
            "bes_feedpayq_k_val[5.00]", # 100 * (60000/50000) * 5.0  but max = 5.0
            "adv[13785060401] preconvq[0] preconvq_bid_ratio[1.000] feedpayq[20000] feedpayq_bid_ratio[0.800] " + 
            "cpc_hour_bid_ratio[1.000] is_deep_bid[1] feedpayroiq[0] feedpayroiq_antou_flag[0] " + 
            "bes_feedpayq_k_val[2.00] deep_bid[0]",
            "adv[23785060401] preconvq[0] preconvq_bid_ratio[1.000] feedpayq[40000] feedpayq_bid_ratio[3.200] " + 
            "cpc_hour_bid_ratio[1.000] is_deep_bid[1] feedpayroiq[0] feedpayroiq_antou_flag[0] " + 
            "bes_feedpayq_k_val[4.00] deep_bid[0]",
            "adv[33785060401] preconvq[0] preconvq_bid_ratio[1.000] feedpayq[60000] feedpayq_bid_ratio[5.000] " + 
            "cpc_hour_bid_ratio[1.000] is_deep_bid[1] feedpayroiq[0] feedpayroiq_antou_flag[0] " + 
            "bes_feedpayq_k_val[5.00] deep_bid[0]"
        ]

        for expstr in exp_str:
            AssertTrue(self.t.checker.checkWfLogfromStr(expstr))


