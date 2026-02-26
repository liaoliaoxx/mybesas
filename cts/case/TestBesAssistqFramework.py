#!/usr/bin/env python
# -*- coding: gbk -*-

################################################################################
#
# Copyright (c) 2021 Baidu.com, Inc. All Rights Reserved
#
################################################################################

"""
@author:keshuai
@copyright: Baidu Inc
@date: 2021.05.26
"""
from lib.feedasmodule.feedas_import import *
import time
class TestBesAssistqFramework(FeedAsCase):
    """
    bes_assistq case
    """
    OWNER = "keshuai"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ["testBesAssistqFramework"] # TODO: need fix
    def setUp(self):
        """公用配置等可在这里写"""

        # bes_assistq
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_assistq].predict_condition",
                "default_no_condition")
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].assistq_type", 0)
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_assistq].predict_condition_ad",
                "default_no_ad_condition")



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

    def testBesAssistqFramework(self):
        """ test bes assistq frameork with partition"""
        self.t.feedas.ModifyConfByCfmod("global_params", "assistq_num", "1")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].package_size", 2)

        confdict = {
                "DYNC_assistq_add_simulation_and_asp_log": "1",
                "DYNC_assistq_add_cpm_asp_log": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs:
        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            {"idea_id":13785060401, "unit_id":3785060401, "winfo_id":300001, "user_id":4001, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            {"idea_id":23785060401, "unit_id":3785060402, "winfo_id":300002, "user_id":4002, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            {"idea_id":33785060401, "unit_id":3785060403, "winfo_id":300003, "user_id":4003, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            {"idea_id":33785060401, "unit_id":3785060404, "winfo_id":300004, "user_id":4004, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}}
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set bes_assistq
        results = [
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.020000, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.040000, "pv": 1, "is_pv_conf": False}]}
        ]
        self.t.new_predictor_stub.setBesAssistqData(results)

        assistq_partition_dict = AssistQPartitionDict()
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "-1", "partition": "0", "is_used": "1"})
        self.t.feedas.setReloadFile(AssistQPartitionDict, assistq_partition_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # make request
        exp_log = "model[bes_assistq] adv[300001] with partition[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "model[bes_assistq] adv[300002] with partition[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "model[bes_assistq] adv[300003] with partition[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "model[bes_assistq] adv[300004] with partition[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "model[bes_assistq] package_num[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "model_name[bes_assistq] partition_count[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "model[bes_assistq] partition[0] size[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        # send request
        exp_log = "model[bes_assistq] handlers[0] set partition[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "model[bes_assistq] handlers[1] set partition[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        # parse response
        exp_log = "response_data[0] error_no: 0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "response_data[1] error_no: 0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "adv[300001] set assistq[0] with value[20000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "adv[300002] set assistq[0] with value[40000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "adv[300003] set assistq[0] with value[20000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "adv[300004] set assistq[0] with value[40000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        # asp log
        exp_log = "adv[300001] set assistq asp_log[0.0000_0.0000_1_20000_1.00_1.0000_]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "adv[300002] set assistq asp_log[0.0000_0.0000_1_40000_1.00_1.0000_]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "adv[300003] set assistq asp_log[0.0000_0.0000_1_20000_1.00_1.0000_]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "adv[300004] set assistq asp_log[0.0000_0.0000_1_40000_1.00_1.0000_]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))


    def testBesAssistqFrameworkpv(self):
        """ test bes assistq frameork with partition pv"""
        self.t.feedas.ModifyConfByCfmod("global_params", "assistq_num", "1")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=user_embedding_phase].models[model_name=new_besassistq].enabled", 1)
        self.t.feedas.InsertConfByCfmod("global_params", "besassistq_modelids", "19,29,48")
        self.t.feedas.InsertConfByCfmod("global_params", "besassistq_srcids", "1092")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=process_assistq_dict_qvalue].alive",
             1)
#        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
#                "new_predict_phases[phase_name=user_embedding_phase]."
#                "models[model_name=new_besassistq].predict_condition",
#                "default_no_condition")
        self.t.feedas.setGflag("use_user_embedding")

        confdict = {
                "DYNC_assistq_add_simulation_and_asp_log": "1",
                "DYNC_assistq_add_cpm_asp_log": "1",
                "DYNC_bes_new_pv_assistq":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        assistq_partition_dict = AssistQPartitionDict()
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "19", "partition": "0", "is_used": "1"})
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "29", "partition": "0", "is_used": "1"})
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "48", "partition": "0", "is_used": "1"})
        self.t.feedas.setReloadFile(AssistQPartitionDict, assistq_partition_dict)

        assistq_params_dict = AssistQParamsDict()
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 1, "key_id": "4001", "assistq_type": 0,
            "model_id": 19, "industry_id": 1,
            "strategy_type": 1, "his_val": 1111,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        self.t.feedas.setReloadFile(AssistQParamsDict, assistq_params_dict)
        # set bes_assistq
        results = [
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "new_besassistq", "q": 0.020000, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "new_besassistq", "q": 0.040000, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "new_besassistq", "q": 0.060000, "pv": 1, "is_pv_conf": False}]}
        ]
        self.t.new_predictor_stub.setNewBesAssistqData(results)
        
        # set feedbs:
        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            {"idea_id":13785060401, "unit_id":3785060401, "winfo_id":300001, "user_id":4001, "bid":100, "bid_type":3,
             "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            {"idea_id":23785060401, "unit_id":3785060402, "winfo_id":300002, "user_id":4002, "bid":100, "bid_type":3,
             "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            {"idea_id":33785060401, "unit_id":3785060403, "winfo_id":300003, "user_id":4003, "bid":100, "bid_type":3,
             "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            {"idea_id":33785060401, "unit_id":3785060404, "winfo_id":300004, "user_id":4004, "bid":100, "bid_type":3,
             "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}}
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_log = "adv qvalue to bes_full_assistq qvalue"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "adv model_id is 19"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "model_id[19], qvalue[20000], assistq_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "add bes_full_assistq to besbs, model_id[19], qvalue[20000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "process_assistq_dict_qvalue start"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "ready_bes_full_assistq map done"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "model_id[19], qvalue[20000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

    def testBesAssistqFramework_modelid_request(self):
        """ test bes assistq frameork with modelid request"""
        self.t.feedas.ModifyConfByCfmod("global_params", "assistq_num", "1")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].package_size", 2)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."\
                "models[model_name=bes_assistq].predict_condition_ad", "assistq_condition_adv")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"\
                     ".plugin_desc[plugin_name=process_assistq_before_predictor].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                                                           ".plugin_desc[plugin_name=process_assistq_before_predictor]"
                                                           ".plugin_params."
                                                           "assistq_industry_interest_thresholds[1].interest_id", 0)


        confdict = {
                "DYNC_assistq_add_simulation_and_asp_log": "1",
                "DYNC_assistq_add_cpm_asp_log": "1",
                "DYNC_enable_modelid_request": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs:
        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            {"idea_id":13785060401, "unit_id":3785060401, "winfo_id":300001, "user_id":4001, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            {"idea_id":23785060401, "unit_id":3785060402, "winfo_id":300002, "user_id":4002, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            {"idea_id":33785060401, "unit_id":3785060403, "winfo_id":300003, "user_id":4003, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            {"idea_id":33785060401, "unit_id":3785060404, "winfo_id":300004, "user_id":4004, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}}
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set bes_assistq
        results = [
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.020000, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.040000, "pv": 1, "is_pv_conf": False}]}
#            {"instance_error_no": 0, "instance_results":
#                 [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.060000, "pv": 1, "is_pv_conf": False}]},
#            {"instance_error_no": 0, "instance_results":
#                 [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.080000, "pv": 1, "is_pv_conf": False}]}
        ]
        self.t.new_predictor_stub.setBesAssistqData(results)

#        assistq_partition_dict = AssistQPartitionDict()
#        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "-1", "partition": "0", "is_used": "1"})
#        self.t.feedas.setReloadFile(AssistQPartitionDict, assistq_partition_dict)

        assistq_partition_dict = AssistQPartitionDict()
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "19", "partition": "0", "is_used": "1"})
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "29", "partition": "0", "is_used": "1"})
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "48", "partition": "0", "is_used": "1"})
        self.t.feedas.setReloadFile(AssistQPartitionDict, assistq_partition_dict)

        assistq_params_dict = AssistQParamsDict()
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4001", "assistq_type": 0,
            "model_id": 19, "industry_id": 1,
            "strategy_type": 1, "his_val": 1111,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4002", "assistq_type": 0,
            "model_id": 19, "industry_id": 1,
            "strategy_type": 1, "his_val": 1111,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4003", "assistq_type": 0,
            "model_id": 29, "industry_id": 1,
            "strategy_type": 1, "his_val": 1111,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        self.t.feedas.setReloadFile(AssistQParamsDict, assistq_params_dict)


        self.t.feedas.restart()
        self.t.tester.sendReq()

        # make request
        exp_log = "modelid=[19] insert firstly, adv size=[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid=[19] insert, adv size=[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid=[19] is found, assistq value of adv[3785060401] is [20000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid=[29] is found, adv size=[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid=[29] is found, assistq value of adv[3785060403] is [40000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

    def testBesAssistqFramework_antiq_seek(self):
        """ test bes assistq framework with antiq seek"""
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "assistq_num", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "antiq_num", "1")
        # self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                # "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].package_size", 2)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",                
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].package_size", 
                                                                    "`20,FLOW[1251]=60,FLOW[1408]=60,FLOW[1609]=60")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].assistq_type", 0)
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].antiq_type", 0)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."\
                "models[model_name=bes_assistq].predict_condition_ad", "assistq_condition_adv")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"\
                     ".plugin_desc[plugin_name=process_assistq_before_predictor].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                                                           ".plugin_desc[plugin_name=process_assistq_before_predictor]"
                                                           ".plugin_params."
                                                           "assistq_industry_interest_thresholds[1].interest_id", 0)


        confdict = {
                "DYNC_assistq_add_simulation_and_asp_log": "1",
                "DYNC_assistq_add_cpm_asp_log": "1",
                "DYNC_enable_modelid_request": "1",
                "DYNC_enable_bes_antiq_seek": "1",
                "DYNC_enable_bes_assistq_with_cmatch_appsid": "1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs:
        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            # 只助攻, 4001请求101模型(不存在)
            {"idea_id":13785060401, "unit_id":3785060401, "winfo_id":300001, "user_id":4001, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 只助攻, 4011请求101模型(已存在)
            {"idea_id":13785060401, "unit_id":3785060411, "winfo_id":300011, "user_id":4011, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 只作弊, 4002请求120模型(不存在)
            {"idea_id":23785060401, "unit_id":3785060402, "winfo_id":300002, "user_id":4002, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 只作弊, 4012请求120模型(已存在)
            {"idea_id":23785060401, "unit_id":3785060412, "winfo_id":300012, "user_id":4012, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊, 4003助攻请求101模型(已存在), 作弊请求120模型(已存在)
            {"idea_id":33785060401, "unit_id":3785060403, "winfo_id":300003, "user_id":4003, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊, 4004助攻请求101模型(已存在), 作弊请求130模型(不存在)
            {"idea_id":33785060401, "unit_id":3785060404, "winfo_id":300004, "user_id":4004, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊, 4005助攻请求105模型(不存在), 作弊请求120模型(已存在)
            {"idea_id":33785060401, "unit_id":3785060405, "winfo_id":300005, "user_id":4005, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊, 4006助攻请求106模型(不存在), 作弊请求160模型(不存在)
            {"idea_id":33785060401, "unit_id":3785060406, "winfo_id":300006, "user_id":4006, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set bes_assistq
        results = [
            # 助攻 4001 101
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.010000, "pv": 1, "is_pv_conf": False}]},
            # 作弊 4002 120
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.200000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊_作弊 4004 130
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.300000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊_助攻 4005 105
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.050000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊_助攻 4006 106
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.060000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊_助攻 4006 160
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.600000, "pv": 1, "is_pv_conf": False}]},
        ]
        self.t.new_predictor_stub.setBesAssistqData(results)

        assistq_partition_dict = AssistQPartitionDict()
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "101", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "120", "partition": "0", "is_used": "1"})  # 作弊
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "103", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "130", "partition": "0", "is_used": "1"})  # 作弊
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "104", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "105", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "106", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "160", "partition": "0", "is_used": "1"})  # 作弊
        self.t.feedas.setReloadFile(AssistQPartitionDict, assistq_partition_dict)

        assistq_modelversion_dict = ModelIdModelVersionDict()
        assistq_modelversion_dict.append(**{"model_id": "101", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "120", "model_version": "zuobi"})
        assistq_modelversion_dict.append(**{"model_id": "103", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "130", "model_version": "zuobi"})
        assistq_modelversion_dict.append(**{"model_id": "104", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "105", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "106", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "160", "model_version": "zuobi"})
        self.t.feedas.setReloadFile(ModelIdModelVersionDict, assistq_modelversion_dict)

        assistq_params_dict = AssistQParamsDict()
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4001", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 10001,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4011", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 10011,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4003", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 30003,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4004", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 40004,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4005", "assistq_type": 0,
            "model_id": 105, "industry_id": 1,
            "strategy_type": 1, "his_val": 50005,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4006", "assistq_type": 0,
            "model_id": 106, "industry_id": 1,
            "strategy_type": 1, "his_val": 60006,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        self.t.feedas.setReloadFile(AssistQParamsDict, assistq_params_dict)
        
        # antiq params dict
        antiq_params_dict = AntiQParamsDict()
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4002", "antiq_type": 0,
            "model_id": 120, "industry_id": 1,
            "strategy_type": 1, "src_ids": "1092,1091",
            }
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4012", "antiq_type": 0,
            "model_id": 120, "industry_id": 1,
            "strategy_type": 1, "src_ids": "1092,1091",
            }
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4003", "antiq_type": 0,
            "model_id": 120, "industry_id": 1,
            "strategy_type": 1, "src_ids": "1092,1091",
            }
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4004", "antiq_type": 0,
            "model_id": 130, "industry_id": 1,
            "strategy_type": 1, "src_ids": "1092,1091",
            }
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4005", "antiq_type": 0,
            "model_id": 120, "industry_id": 1,
            "strategy_type": 1, "src_ids": "1092,1091",
            }
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4006", "antiq_type": 0,
            "model_id": 160, "industry_id": 1,
            "strategy_type": 1, "src_ids": "1092,1091",
            }
        )
        self.t.feedas.setReloadFile(AntiQParamsDict, antiq_params_dict)


        self.t.feedas.restart()
        self.t.tester.sendReq()

        # make request
        exp_log = "modelid=[101] insert, adv size=[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid_antiq=[120] insert, adv size=[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid_antiq=[130] insert firstly, adv size=[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid=[105] insert firstly, adv size=[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid=[105] insert firstly, adv size=[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid_antiq=[160] insert firstly, adv size=[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        # get modelid
        exp_log = "model_type:[assistq]; model id:[101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "model_type:[assistq]; model id:[105]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "model_type:[assistq]; model id:[106]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "model_type:[antiq]; model id:[120]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "model_type:[antiq]; model id:[130]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "model_type:[antiq]; model id:[160]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        # get modelversion
        exp_log = "model_type:[assistq]; modelid[101] find modelversion:[zhugong]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "model_type:[assistq]; modelid[105] find modelversion:[zhugong]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "model_type:[assistq]; modelid[106] find modelversion:[zhugong]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "model_type:[antiq]; modelid[120] find modelversion:[zuobi]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "model_type:[antiq]; modelid[130] find modelversion:[zuobi]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "model_type:[antiq]; modelid[160] find modelversion:[zuobi]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        # parse response
        exp_log = "modelid[101], assistq value of userid[4001]_adv[3785060401]: [10000]; bes_assistq[10000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "antiq modelid[120], antiq value of userid[4002]_adv[3785060402]: [200000]; bes_antiq[200000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid[101], assistq value of userid[4003]_adv[3785060403]: [10000]; bes_assistq[10000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "antiq modelid[120], antiq value of userid[4003]_adv[3785060403]: [200000]; bes_antiq[200000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid[101], assistq value of userid[4004]_adv[3785060404]: [10000]; bes_assistq[10000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "antiq modelid[130], antiq value of userid[4004]_adv[3785060404]: [300000]; bes_antiq[300000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid[105], assistq value of userid[4005]_adv[3785060405]: [50000]; bes_assistq[50000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "antiq modelid[120], antiq value of userid[4005]_adv[3785060405]: [200000]; bes_antiq[200000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid[106], assistq value of userid[4006]_adv[3785060406]: [60000]; bes_assistq[60000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "antiq modelid[160], antiq value of userid[4006]_adv[3785060406]: [600000]; bes_antiq[600000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

    def testBesAssistqFramework_vvq_seek(self):
        """ test bes assistq framework with vvq seek"""
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq1].enabled", 0)
        self.t.feedas.ModifyConfByCfmod("global_params", "assistq_num", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "antiq_num", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "vvq_num", "1")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",                
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].package_size", 
                                                                    "`20,FLOW[1251]=60,FLOW[1408]=60,FLOW[1609]=60")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].assistq_type", 0)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].antiq_type", 0)
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].vvq_type", 0)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].package_size", 60)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."\
                "models[model_name=bes_assistq].predict_condition_ad", "assistq_condition_adv")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"\
                     ".plugin_desc[plugin_name=process_assistq_before_predictor].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                                                           ".plugin_desc[plugin_name=process_assistq_before_predictor]"
                                                           ".plugin_params."
                                                           "assistq_industry_interest_thresholds[1].interest_id", 0)


        confdict = {
                "DYNC_assistq_add_simulation_and_asp_log": "1",
                "DYNC_assistq_add_cpm_asp_log": "1",
                "DYNC_enable_modelid_request": "1",
                "DYNC_enable_bes_antiq_seek": "1",
                "DYNC_enable_bes_vvq_seek": "1",
                "DYNC_bes_assistq_with_cmatch_appsid": "1",
                "DYNC_assistq_add_model_id_to_simulation_and_asp_log": "1",
                "DYNC_enable_bes_entity_dev": "1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs:
        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            # 只助攻, 4001请求101模型(不存在)
            {"idea_id":13785060401, "unit_id":3785060401, "winfo_id":300001, "user_id":4001, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 只助攻, 4011请求101模型(已存在)
            {"idea_id":13785060401, "unit_id":3785060411, "winfo_id":300011, "user_id":4011, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 只作弊, 4002请求120模型(不存在)
            {"idea_id":23785060401, "unit_id":3785060402, "winfo_id":300002, "user_id":4002, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 只作弊, 4012请求120模型(已存在)
            {"idea_id":23785060401, "unit_id":3785060412, "winfo_id":300012, "user_id":4012, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 只质量, 5001请求201模型(不存在)
            {"idea_id":23785060501, "unit_id":3785060501, "winfo_id":500001, "user_id":5001, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 只质量, 5011请求201模型(已存在)
            {"idea_id":23785060501, "unit_id":3785060511, "winfo_id":500011, "user_id":5002, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊, 4003助攻请求101模型(已存在), 作弊请求120模型(已存在)
            {"idea_id":33785060401, "unit_id":3785060403, "winfo_id":300003, "user_id":4003, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊, 4004助攻请求101模型(已存在), 作弊请求130模型(不存在)
            {"idea_id":33785060401, "unit_id":3785060404, "winfo_id":300004, "user_id":4004, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊, 4005助攻请求105模型(不存在), 作弊请求120模型(已存在)
            {"idea_id":33785060401, "unit_id":3785060405, "winfo_id":300005, "user_id":4005, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊, 4006助攻请求106模型(不存在), 作弊请求160模型(不存在)
            {"idea_id":33785060401, "unit_id":3785060406, "winfo_id":300006, "user_id":4006, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+质量, 4007助攻请求101模型(已存在), 质量请求201模型(已存在)
            {"idea_id":33785060401, "unit_id":3785060407, "winfo_id":300007, "user_id":4007, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+质量, 4008助攻请求101模型(已存在), 质量请求202模型(不存在)
            {"idea_id":33785060401, "unit_id":3785060408, "winfo_id":300008, "user_id":4008, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+质量, 4009助攻请求107模型(不存在), 质量请求202模型(已存在)
            {"idea_id":33785060401, "unit_id":3785060409, "winfo_id":300009, "user_id":4009, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+质量, 4010助攻请求108模型(不存在), 质量请求203模型(不存在)
            {"idea_id":33785060401, "unit_id":3785060410, "winfo_id":300010, "user_id":4010, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 作弊+质量, 5002作弊请求120模型(已存在), 质量请求203模型(已存在)
            {"idea_id":33785060401, "unit_id":3785060502, "winfo_id":500002, "user_id":5002, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 作弊+质量, 5003作弊请求120模型(已存在), 质量请求204模型(不存在)
            {"idea_id":33785060401, "unit_id":3785060503, "winfo_id":500003, "user_id":5003, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 作弊+质量, 5004作弊请求121模型(不存在), 质量请求203模型(已存在)
            {"idea_id":33785060401, "unit_id":3785060504, "winfo_id":500004, "user_id":5004, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 作弊+质量, 5005作弊请求122模型(不存在), 质量请求205模型(不存在)
            {"idea_id":33785060401, "unit_id":3785060505, "winfo_id":500005, "user_id":5005, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊+质量, 6001助攻请求101模型(已存在), 作弊请求120模型(已存在), 质量请求201(已存在)
            {"idea_id":33785060601, "unit_id":3785060601, "winfo_id":600001, "user_id":6001, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊+质量, 6002助攻请求101模型(已存在), 作弊请求120模型(已存在), 质量请求206(不存在)
            {"idea_id":33785060602, "unit_id":3785060602, "winfo_id":600002, "user_id":6002, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊+质量, 6003助攻请求101模型(已存在), 作弊请求170模型(不存在), 质量请求201(已存在)
            {"idea_id":33785060603, "unit_id":3785060603, "winfo_id":600003, "user_id":6003, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊+质量, 6004助攻请求101模型(已存在), 作弊请求180模型(不存在), 质量请求207(不存在)
            {"idea_id":33785060603, "unit_id":3785060604, "winfo_id":600004, "user_id":6004, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊+质量, 6005助攻请求109模型(不存在), 作弊请求180模型(已存在), 质量请求207(已存在)
            {"idea_id":33785060603, "unit_id":3785060605, "winfo_id":600005, "user_id":6005, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊+质量, 6006助攻请求111模型(不存在), 作弊请求180模型(已存在), 质量请求208(不存在)
            {"idea_id":33785060603, "unit_id":3785060606, "winfo_id":600006, "user_id":6006, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊+质量, 6007助攻请求112模型(不存在), 作弊请求190模型(不存在), 质量请求208(已存在)
            {"idea_id":33785060603, "unit_id":3785060607, "winfo_id":600007, "user_id":6007, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊+质量, 6008助攻请求113模型(不存在), 作弊请求191模型(不存在), 质量请求209(不存在)
            {"idea_id":33785060603, "unit_id":3785060608, "winfo_id":600008, "user_id":6008, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set bes_assistq
        results = [
            # 助攻 4001 101
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.010000, "pv": 1, "is_pv_conf": False}]},
            # 作弊 4002 120
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.200000, "pv": 1, "is_pv_conf": False}]},
            # 质量 5001 201
            {"instance_error_no": 0, "instance_results":
                 [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.210000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊_作弊 4004 130
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.300000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊_助攻 4005 105
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.050000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊_助攻 4006 106
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.060000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊_助攻 4006 160
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.600000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+质量_质量 4008 202
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.220000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+质量_助攻 4009 107
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.070000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+质量_助攻 4010 108
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.080000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+质量_助攻 4010 203
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.230000, "pv": 1, "is_pv_conf": False}]},
            # 作弊+质量_质量 5003 204
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.240000, "pv": 1, "is_pv_conf": False}]},
            # 作弊+质量_作弊 5004 121
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.200001, "pv": 1, "is_pv_conf": False}]},
            # 作弊+质量_作弊 5005 122
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.200002, "pv": 1, "is_pv_conf": False}]},
            # 作弊+质量_质量 5005 205
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.250000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_质量 6002 206
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.260000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_作弊 6003 170
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.700000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_作弊 6004 180
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.800000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_质量 6004 207
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.270000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_助攻 6005 109
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.090000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_助攻 6006 111
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.110000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_质量 6006 208
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.280000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_助攻 6007 112
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.120000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_作弊 6007 190
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.900000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_助攻 6008 113
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.113000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_作弊 6008 191
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.900001, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_质量 6008 209
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.290000, "pv": 1, "is_pv_conf": False}]},
            
        ]
        self.t.new_predictor_stub.setBesAssistqData(results)

        assistq_partition_dict = AssistQPartitionDict()
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "101", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "103", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "104", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "105", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "106", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "107", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "108", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "109", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "111", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "112", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "113", "partition": "0", "is_used": "1"})  # 助攻

        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "120", "partition": "0", "is_used": "1"})  # 作弊
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "121", "partition": "0", "is_used": "1"})  # 作弊
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "122", "partition": "0", "is_used": "1"})  # 作弊
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "130", "partition": "0", "is_used": "1"})  # 作弊
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "160", "partition": "0", "is_used": "1"})  # 作弊
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "170", "partition": "0", "is_used": "1"})  # 作弊
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "180", "partition": "0", "is_used": "1"})  # 作弊
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "190", "partition": "0", "is_used": "1"})  # 作弊
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "191", "partition": "0", "is_used": "1"})  # 作弊

        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "201", "partition": "0", "is_used": "1"})  # 质量
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "202", "partition": "0", "is_used": "1"})  # 质量
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "203", "partition": "0", "is_used": "1"})  # 质量
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "204", "partition": "0", "is_used": "1"})  # 质量
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "205", "partition": "0", "is_used": "1"})  # 质量
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "206", "partition": "0", "is_used": "1"})  # 质量
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "207", "partition": "0", "is_used": "1"})  # 质量
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "208", "partition": "0", "is_used": "1"})  # 质量
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "209", "partition": "0", "is_used": "1"})  # 质量

        
        self.t.feedas.setReloadFile(AssistQPartitionDict, assistq_partition_dict)

        assistq_modelversion_dict = ModelIdModelVersionDict()
        assistq_modelversion_dict.append(**{"model_id": "101", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "103", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "104", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "105", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "106", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "107", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "108", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "109", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "111", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "112", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "113", "model_version": "zhugong"})
        
        assistq_modelversion_dict.append(**{"model_id": "120", "model_version": "zuobi"})
        assistq_modelversion_dict.append(**{"model_id": "121", "model_version": "zuobi"})
        assistq_modelversion_dict.append(**{"model_id": "122", "model_version": "zuobi"})
        assistq_modelversion_dict.append(**{"model_id": "130", "model_version": "zuobi"})
        assistq_modelversion_dict.append(**{"model_id": "160", "model_version": "zuobi"})
        assistq_modelversion_dict.append(**{"model_id": "170", "model_version": "zuobi"})
        assistq_modelversion_dict.append(**{"model_id": "180", "model_version": "zuobi"})
        assistq_modelversion_dict.append(**{"model_id": "190", "model_version": "zuobi"})
        assistq_modelversion_dict.append(**{"model_id": "191", "model_version": "zuobi"})

        assistq_modelversion_dict.append(**{"model_id": "201", "model_version": "zhiliang"})
        assistq_modelversion_dict.append(**{"model_id": "202", "model_version": "zhiliang"})
        assistq_modelversion_dict.append(**{"model_id": "203", "model_version": "zhiliang"})
        assistq_modelversion_dict.append(**{"model_id": "204", "model_version": "zhiliang"})
        assistq_modelversion_dict.append(**{"model_id": "205", "model_version": "zhiliang"})
        assistq_modelversion_dict.append(**{"model_id": "206", "model_version": "zhiliang"})
        assistq_modelversion_dict.append(**{"model_id": "207", "model_version": "zhiliang"})
        assistq_modelversion_dict.append(**{"model_id": "208", "model_version": "zhiliang"})
        assistq_modelversion_dict.append(**{"model_id": "209", "model_version": "zhiliang"})

        self.t.feedas.setReloadFile(ModelIdModelVersionDict, assistq_modelversion_dict)

        assistq_params_dict = AssistQParamsDict()
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4001", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 10001,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4011", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 10011,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4003", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 30003,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4004", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 40004,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4005", "assistq_type": 0,
            "model_id": 105, "industry_id": 1,
            "strategy_type": 1, "his_val": 50005,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4006", "assistq_type": 0,
            "model_id": 106, "industry_id": 1,
            "strategy_type": 1, "his_val": 60006,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4007", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 10001,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4008", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 10001,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4009", "assistq_type": 0,
            "model_id": 107, "industry_id": 1,
            "strategy_type": 1, "his_val": 70007,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4010", "assistq_type": 0,
            "model_id": 108, "industry_id": 1,
            "strategy_type": 1, "his_val": 80008,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6001", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 10001,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6002", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 10001,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6003", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 10001,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6004", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 10001,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6005", "assistq_type": 0,
            "model_id": 109, "industry_id": 1,
            "strategy_type": 1, "his_val": 90009,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6006", "assistq_type": 0,
            "model_id": 111, "industry_id": 1,
            "strategy_type": 1, "his_val": 11001,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6007", "assistq_type": 0,
            "model_id": 112, "industry_id": 1,
            "strategy_type": 1, "his_val": 12001,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6008", "assistq_type": 0,
            "model_id": 113, "industry_id": 1,
            "strategy_type": 1, "his_val": 13001,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 40001, "src_ids": "1092,1091",
            }
        )
        self.t.feedas.setReloadFile(AssistQParamsDict, assistq_params_dict)
        
        # antiq params dict
        antiq_params_dict = AntiQParamsDict()
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4002", "antiq_type": 0, "model_id": 120, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4012", "antiq_type": 0, "model_id": 120, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4003", "antiq_type": 0, "model_id": 120, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4004", "antiq_type": 0, "model_id": 130, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4005", "antiq_type": 0, "model_id": 120, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4006", "antiq_type": 0, "model_id": 160, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "5002", "antiq_type": 0, "model_id": 120, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "5003", "antiq_type": 0, "model_id": 120, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "5004", "antiq_type": 0, "model_id": 121, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "5005", "antiq_type": 0, "model_id": 122, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6001", "antiq_type": 0, "model_id": 120, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6002", "antiq_type": 0, "model_id": 120, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6003", "antiq_type": 0, "model_id": 170, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6004", "antiq_type": 0, "model_id": 180, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6005", "antiq_type": 0, "model_id": 180, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6006", "antiq_type": 0, "model_id": 180, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6007", "antiq_type": 0, "model_id": 190, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6008", "antiq_type": 0, "model_id": 191, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        self.t.feedas.setReloadFile(AntiQParamsDict, antiq_params_dict)

        # vvq params dict
        vvq_params_dict = VvQParamsDict()
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "5001", "vvq_type": 0, "model_id": 201, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "5011", "vvq_type": 0, "model_id": 201, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4007", "vvq_type": 0, "model_id": 201, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4008", "vvq_type": 0, "model_id": 202, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4009", "vvq_type": 0, "model_id": 202, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "4010", "vvq_type": 0, "model_id": 203, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "5002", "vvq_type": 0, "model_id": 203, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "5003", "vvq_type": 0, "model_id": 204, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "5004", "vvq_type": 0, "model_id": 203, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "5005", "vvq_type": 0, "model_id": 205, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6001", "vvq_type": 0, "model_id": 201, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6002", "vvq_type": 0, "model_id": 206, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6003", "vvq_type": 0, "model_id": 201, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6004", "vvq_type": 0, "model_id": 207, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6005", "vvq_type": 0, "model_id": 207, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6006", "vvq_type": 0, "model_id": 208, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6007", "vvq_type": 0, "model_id": 208, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            # userid_cmatch_ocpxdeep
            **{"dim": 3, "key_id": "6008", "vvq_type": 0, "model_id": 209, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        self.t.feedas.setReloadFile(VvQParamsDict, vvq_params_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # make request
        exp_log = "modelid=[101] insert firstly, adv size="
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid_antiq=[120] insert firstly, adv size="
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid_vvq=[201] insert firstly, adv size="
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid=[101] insert, adv size="
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid_antiq=[120] insert, adv size="
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid_vvq=[201] insert, adv size="
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        # get modelid
        exp_log = "model_type:[assistq]; model id:[101]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "model_type:[antiq]; model id:[120]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "model_type:[vvq]; model id:[201]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        # get modelversion
        exp_log = "model_type:[assistq]; modelid[113] find modelversion:[zhugong]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "model_type:[antiq]; modelid[191] find modelversion:[zuobi]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "model_type:[vvq]; modelid[209] find modelversion:[zhiliang]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        # parse response
        exp_log = "modelid[101], assistq value of userid[4001]_adv[3785060401]: [10000]; bes_assistq[10000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "antiq modelid[120], antiq value of userid[4002]_adv[3785060402]: [200000]; bes_antiq[200000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "vvq modelid[201], vvq value of userid[5001]_adv[3785060501]: [210000]; bes_vvq[210000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "modelid[113], assistq value of userid[6008]_adv[3785060608]: [113000]; bes_assistq[113000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "antiq modelid[191], antiq value of userid[6008]_adv[3785060608]: [900001]; bes_antiq[900001]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "vvq modelid[209], vvq value of userid[6008]_adv[3785060608]: [290000]; bes_vvq[290000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

    def testBesAssistqFramework_dedup_subkey(self):
        """ test bes assistq framework with subkey dedup"""
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq1].enabled", 0)
        self.t.feedas.ModifyConfByCfmod("global_params", "assistq_num", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "antiq_num", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "vvq_num", "1")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].assistq_type", 0)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].antiq_type", 0)
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].vvq_type", 0)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].package_size", 60)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."\
                "models[model_name=bes_assistq].predict_condition_ad", "assistq_condition_adv")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"\
                     ".plugin_desc[plugin_name=process_assistq_before_predictor].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                                                           ".plugin_desc[plugin_name=process_assistq_before_predictor]"
                                                           ".plugin_params."
                                                           "assistq_industry_interest_thresholds[1].interest_id", 0)


        confdict = {
                "DYNC_enable_bes_assistq_dedup_subkey": "1", 
                "DYNC_assistq_add_simulation_and_asp_log": "1",
                "DYNC_assistq_add_cpm_asp_log": "1",
                "DYNC_enable_modelid_request": "1",
                "DYNC_enable_bes_antiq_seek": "1",
                "DYNC_enable_bes_vvq_seek": "1",
                "DYNC_bes_assistq_with_cmatch_appsid": "1",
                "DYNC_assistq_add_model_id_to_simulation_and_asp_log": "1",
                "DYNC_enable_bes_entity_dev": "1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs:
        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            # 助攻+作弊+质量, 6001助攻请求101模型(不存在), 作弊请求201模型(不存在), 质量请求301(不存在)
            {"idea_id":33785060001, "unit_id":3785060001, "winfo_id":600001, "user_id":6001, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", 
             "subject":"400001", 
            #  "apk_name_from_json":"com.ss.android.001", 
            #  "_appsid_property":{"trade1":"网赚", "trade2":"游戏_001", "if_wangzhuan":1}, 
             "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊+质量, 6002助攻请求101模型(已存在), 作弊请求202模型(不存在), 质量请求302(不存在)
            {"idea_id":33785060002, "unit_id":3785060002, "winfo_id":600002, "user_id":6002, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", 
             "subject":"400002", 
            #  "apk_name_from_json":"com.ss.android.002", 
            #  "_appsid_property":{"trade1":"网赚", "trade2":"游戏_002", "if_wangzhuan":1}, 
             "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
            # 助攻+作弊+质量, 6003助攻请求101模型(已存在), 作弊请求202模型(已存在), 质量请求302(已存在)
            {"idea_id":33785060003, "unit_id":3785060003, "winfo_id":600003, "user_id":6003, "bid":100, "bid_type":3,
             "q_value":100, "ocpc_level":2, "ocpc_bid":1000, "trans_type":4, "brand": "brand112", 
             "subject":"400002", 
            #  "apk_name_from_json":"com.ss.android.003", 
            #  "_appsid_property":{"trade1":"网赚", "trade2":"游戏_003", "if_wangzhuan":1}, 
             "general_trans_info":
                 {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":26, "deep_ocpc_bid":40000}},
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set bes_assistq
        results = [
            # 助攻+作弊+质量_助攻 6001 101_400001
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.101001, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_作弊 6001 201_-
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.201000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_质量 6001 301_-
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.301000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_助攻 6002 101_400002
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.101002, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_作弊 6002 202_-
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.202000, "pv": 1, "is_pv_conf": False}]},
            # 助攻+作弊+质量_质量 6002 302_-
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.302000, "pv": 1, "is_pv_conf": False}]},            
        ]
        self.t.new_predictor_stub.setBesAssistqData(results)

        assistq_partition_dict = AssistQPartitionDict()
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "101", "partition": "0", "is_used": "1"})  # 助攻
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "201", "partition": "0", "is_used": "1"})  # 作弊
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "202", "partition": "0", "is_used": "1"})  # 作弊
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "301", "partition": "0", "is_used": "1"})  # 质量
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "302", "partition": "0", "is_used": "1"})  # 质量
        self.t.feedas.setReloadFile(AssistQPartitionDict, assistq_partition_dict)

        assistq_modelversion_dict = ModelIdModelVersionDict()
        assistq_modelversion_dict.append(**{"model_id": "101", "model_version": "zhugong"})
        assistq_modelversion_dict.append(**{"model_id": "201", "model_version": "zuobi"})
        assistq_modelversion_dict.append(**{"model_id": "202", "model_version": "zuobi"})
        assistq_modelversion_dict.append(**{"model_id": "301", "model_version": "zhiliang"})
        assistq_modelversion_dict.append(**{"model_id": "302", "model_version": "zhiliang"})
        self.t.feedas.setReloadFile(ModelIdModelVersionDict, assistq_modelversion_dict)

        assistq_dedup_subkey_dict = AssistQDedupSubkeyDict()
        assistq_dedup_subkey_dict.append(**{"model_id":101, "dedup_subkey":"subject"})
        self.t.feedas.setReloadFile(AssistQDedupSubkeyDict, assistq_dedup_subkey_dict)

        assistq_params_dict = AssistQParamsDict()
        assistq_params_dict.append(
            **{"dim": 3, "key_id": "6001", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 10001,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 60001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            **{"dim": 3, "key_id": "6002", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 60001,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 60001, "src_ids": "1092,1091",
            }
        )
        assistq_params_dict.append(
            **{"dim": 3, "key_id": "6003", "assistq_type": 0,
            "model_id": 101, "industry_id": 1,
            "strategy_type": 1, "his_val": 60001,
            "bucket_item": "[\t10000\t1.0\t20000\t2.0\t30000\t3.0\t40000\t4.0\t50000\t5.0\t]",
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 5, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 0,
            "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
            "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0, "payq_w": 0,
            "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
            "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
            "assistq_filter_threshold": 60001, "src_ids": "1092,1091",
            }
        )
        self.t.feedas.setReloadFile(AssistQParamsDict, assistq_params_dict)
        
        # antiq params dict
        antiq_params_dict = AntiQParamsDict()
        antiq_params_dict.append(
            **{"dim": 3, "key_id": "6001", "antiq_type": 0, "model_id": 201, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            **{"dim": 3, "key_id": "6002", "antiq_type": 0, "model_id": 202, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        antiq_params_dict.append(
            **{"dim": 3, "key_id": "6003", "antiq_type": 0, "model_id": 202, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        self.t.feedas.setReloadFile(AntiQParamsDict, antiq_params_dict)

        # vvq params dict
        vvq_params_dict = VvQParamsDict()
        vvq_params_dict.append(
            **{"dim": 3, "key_id": "6001", "vvq_type": 0, "model_id": 301, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            **{"dim": 3, "key_id": "6002", "vvq_type": 0, "model_id": 302, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        vvq_params_dict.append(
            **{"dim": 3, "key_id": "6003", "vvq_type": 0, "model_id": 302, 
            "industry_id": 1, "strategy_type": 1, "src_ids": "1092,1091",}
        )
        self.t.feedas.setReloadFile(VvQParamsDict, vvq_params_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # make request
        exp_log = "model_tag:[1], subkey_name:[subject], subkey_value:[400001]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "model_tag:[2], subkey_name:[-], subkey_value:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "assistq modelid:[101], subkey_value:[400001]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "dedup_key=[101_400001] insert firstly, adv size="
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "dedup_key=[101_400002] insert firstly, adv size="
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "dedup_key=[101_400002] insert, adv size="
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "antiq modelid:[201], subkey_value:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "vvq modelid:[301], subkey_value:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        # get subkey
        exp_log = "model_id:[101], assistq subkey:[subject]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
        exp_log = "model_id:[201], antiq subkey:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        # parse response
        exp_log = "dedup_key[101_400001], assistq value of userid[6001]_adv[3785060001]: [101001]; bes_assistq[101001]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "dedup_key[101_400002], assistq value of userid[6002]_adv[3785060002]: [101002]; bes_assistq[101002]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

        exp_log = "antiq dedup_key[201_-], antiq value of userid[6001]_adv[3785060001]: [201000]; bes_antiq[201000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))

