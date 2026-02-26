#! /usr/bin/env python:
# -*- coding: gbk -*-

"""
test AssistqforAllFlow
"""

from lib.feedasmodule.feedas_import import *
from lib.feedasmodule.reloadfile.strategy_plugin_dict import AssistQUnionModelDict
import time

class TestAssistqForAllFlow(FeedAsCase):
    """
        test 
    """
    OWNER = ""
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """ common conf """
        confdict = {
            "DYNC_get_enetity_id_from_proxy": "1",
            "DYNC_feedproxy_switch": "1",
            "DYNC_ocpc_deep_trans_info":"1",
            "DYNC_enable_bes_assistq_with_cmatch_appsid": "1",
            "DYNC_enable_bes_assistq_bid_ratio_update": "1",
            "DYNC_kaiwu_30day_wise_query":"1",
            "DYNC_ums_srcids":"1",
            "DYNC_enable_xboxcenter":"1",
            "DYNC_set_bda_nodiff_dtime":"1",
            "DYNC_enable_xbox_union_model": "1",
            "DYNC_enable_feedcpc_assistq_addim_selection": "1",
            "DYNC_union_model_skip_online_assistq_predictor": "1",
            "DYNC_fix_assitq_union_model_conf": "1",
            "DYNC_enable_req_load_assitq_model_conf": "1",
            }
        self.t.feedas.setConfsValue("switches", **confdict)
                             
        confdict = {
            "src_num": 1,
            "src_id_0": 1092,
            "req_num_0": 20,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                                  "{\"key\":\"device_id\",\"value\":\"idfa_test_123\"}"
                                  "]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wnettype:3;wosid:2;"
                         "wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }                     
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "assistq_num", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                                                           ".plugin_desc[plugin_name="
                                                           "process_assistq_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                                                           ".plugin_desc[plugin_name=process_assistq_before_predictor]"
                                                           ".plugin_params."
                                                           "assistq_industry_interest_thresholds[1].interest_id", 0)
                                                    
        # bid_ratio_by_assistq
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=smart_bid]"
                                                           ".plugin_desc[plugin_name=bid_ratio_by_assistq].alive", 1)

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=user_embedding_phase]."
                                        "models[model_name=new_besassistq].enabled", 0)

    def open_data_prepare_assistq_model(self):
        """ set assistq model in unified_predict_phase """
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=unified_predict_phase]."
                                        "models[model_name=bes_assistq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=unified_predict_phase]."
                                        "models[model_name=bes_assistq].predict_condition",
                                        "default_no_condition")
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=unified_predict_phase]."
                                        "models[model_name=bes_assistq].assistq_type", 0)
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=unified_predict_phase]."
                                        "models[model_name=bes_assistq].predict_condition_ad",
                                        "assistq_condition_adv")

    def close_data_prepare_assistq_model(self):
        """ close assistq model in unified_predict_phase """
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=unified_predict_phase]."
                                        "models[model_name=bes_assistq].enabled", 0)

    def open_user_embedding_assistq_model(self):
        """ open user embedding assistq model """
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=user_embedding_phase]."
                                        "models[model_name=feedcpc_pv_assistq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=user_embedding_phase]."
                                        "models[model_name=feedcpc_pv_assistq].model_stage", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=user_embedding_phase]."
                                        "models[model_name=feedcpc_pv_assistq].assistq_type", 0)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=user_embedding_phase]."
                                        "models[model_name=feedcpc_pv_assistq].predict_condition",
                                        "feedcpc_pv_assistq_condition")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=user_embedding_phase]."
                                        "models[model_name=feedcpc_pv_assistq].predict_condition_ad",
                                        "feedcpc_pv_assistq_condition_adv")
                                    
    def close_user_embedding_assistq_model(self):
        """ close_user_embedding_assistq_model """
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=user_embedding_phase]."
                                        "models[model_name=feedcpc_pv_assistq].enabled", 0)

    def setAssistQParamsDictForBothPhase(self):
        """ setAssistQParamsDictForBothPhase """
        assistq_params_dict = AssistQParamsDict()
        assistq_params_dict.append(
            # user_cmatch
            **{"dim": 3, "key_id": "4111", "assistq_type": 0,
               "model_id": 1, "industry_id": 1,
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
            # user_cmatch
            **{"dim": 15, "key_id": "4112_545", "assistq_type": 0,
               "model_id": 2, "industry_id": 1,
               "strategy_type": 1, "his_val": 2222,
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

        new_assistq_union_model_dict = NewAssistQUnionModelDict()
        new_assistq_union_model_dict.append(**{"assistq_type": '0', 
            "models": "[\t1003\t1\t1004\t0\t1005\t1\t]"})
        self.t.feedas.setReloadFile(NewAssistQUnionModelDict, new_assistq_union_model_dict)

        # set pv_assistq_modelid_dict for only user_embedding phase
        pv_assistq_modelid_dict = PvAssistqModelidDict()
        pv_assistq_modelid_dict.append(**{"assistq_type": 0, "model_ids": "1,3,1003"})
        self.t.feedas.setReloadFile(PvAssistqModelidDict, pv_assistq_modelid_dict)

        assistq_partition_dict = AssistQPartitionDict()
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "1", "partition": "0", "is_used": "1"})
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "2", "partition": "0", "is_used": "1"})
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "3", "partition": "0", "is_used": "1"})
        self.t.feedas.setReloadFile(AssistQPartitionDict, assistq_partition_dict)
        
        assistq_request_info_dict = AssistqRequestInfoDict()
        assistq_request_info_dict.append(**{"dim": "3", "key_id": "4111", "assistq_type": 0, "model_id": 1})
        assistq_request_info_dict.append(**{"dim": "3", "key_id": "4112", "assistq_type": 0, "model_id": 2})
        assistq_request_info_dict.append(**{"dim": "9", "key_id": "33", "assistq_type": 0, "model_id": 1003})
        assistq_request_info_dict.append(**{"dim": "9", "key_id": "34", "assistq_type": 0, "model_id": 1004})
        assistq_request_info_dict.append(**{"dim": "3", "key_id": "4115", "assistq_type": 0, "model_id": 1})
        assistq_request_info_dict.append(**{"dim": "3", "key_id": "4117", "assistq_type": 0, "model_id": 2})
        self.t.feedas.setReloadFile(AssistqRequestInfoDict, assistq_request_info_dict)

    def setAssistQParamsDict(self):
        """ setAssistQParamsDict """
        assistq_params_dict = AssistQParamsDict()
        assistq_params_dict.append(
            # user_cmatch
            **{"dim": 3, "key_id": "4111", "assistq_type": 0,
               "model_id": 1, "industry_id": 1,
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

        new_assistq_union_model_dict = NewAssistQUnionModelDict()
        new_assistq_union_model_dict.append(**{"assistq_type": '0', 
            "models": "[\t1003\t1\t1004\t1\t]"})
        self.t.feedas.setReloadFile(NewAssistQUnionModelDict, new_assistq_union_model_dict)
    
        assistq_partition_dict = AssistQPartitionDict()
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "1", "partition": "0", "is_used": "1"})
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "2", "partition": "0", "is_used": "1"})
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "3", "partition": "0", "is_used": "1"})
        self.t.feedas.setReloadFile(AssistQPartitionDict, assistq_partition_dict)
        
        assistq_request_info_dict = AssistqRequestInfoDict()
        assistq_request_info_dict.append(**{"dim": "3", "key_id": "4111", "assistq_type": 0, "model_id": 1})
        assistq_request_info_dict.append(**{"dim": "3", "key_id": "4112", "assistq_type": 0, "model_id": 2})
        assistq_request_info_dict.append(**{"dim": "9", "key_id": "33", "assistq_type": 0, "model_id": 1003})
        assistq_request_info_dict.append(**{"dim": "9", "key_id": "34", "assistq_type": 0, "model_id": 1004})
        assistq_request_info_dict.append(**{"dim": "3", "key_id": "4115", "assistq_type": 0, "model_id": 1})
        self.t.feedas.setReloadFile(AssistqRequestInfoDict, assistq_request_info_dict)

    def setAssistQParamsDictSubjectDim(self):
        """ setAssistQParamsDictSubjectDim """
        assistq_params_dict = AssistQParamsDict()
        assistq_params_dict.append(
            # userid_dim
            **{"dim": 3, "key_id": "10000000", "assistq_type": 0,
               "model_id": 1, "industry_id": 1,
               "strategy_type": 1, "his_val": 3333,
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
            # subject_dim
            **{"dim": 25, "key_id": "10000000", "assistq_type": 0,
               "model_id": 1, "industry_id": 1,
               "strategy_type": 1, "his_val": 4444,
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
            # subject_stype_dtype dim
            **{"dim": 24, "key_id": "10000001_4_28", "assistq_type": 0,
               "model_id": 2, "industry_id": 1,
               "strategy_type": 1, "his_val": 5555,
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
            # subject dim
            **{"dim": 25, "key_id": "10000001", "assistq_type": 0,
               "model_id": 2, "industry_id": 1,
               "strategy_type": 1, "his_val": 6666,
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
            # subject dim
            **{"dim": 25, "key_id": "10000002", "assistq_type": 0,
               "model_id": 2, "industry_id": 1,
               "strategy_type": 1, "his_val": 7777,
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

        new_assistq_union_model_dict = NewAssistQUnionModelDict()
        new_assistq_union_model_dict.append(**{"assistq_type": '0', 
            "models": "[\t1\t2\t3\t4\t]"})
        self.t.feedas.setReloadFile(NewAssistQUnionModelDict, new_assistq_union_model_dict)
    
        assistq_partition_dict = AssistQPartitionDict()
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "1", "partition": "0", "is_used": "1"})
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "2", "partition": "0", "is_used": "1"})
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "3", "partition": "0", "is_used": "1"})
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "4", "partition": "0", "is_used": "1"})
        self.t.feedas.setReloadFile(AssistQPartitionDict, assistq_partition_dict)
        
        assistq_request_info_dict = AssistqRequestInfoDict()
        assistq_request_info_dict.append(**{"dim": "3", "key_id": "20000000", "assistq_type": 0, "model_id": 1})
        assistq_request_info_dict.append(**{"dim": "25", "key_id": "20000000", "assistq_type": 0, "model_id": 1})
        assistq_request_info_dict.append(**{"dim": "24", "key_id": "20000001_4_28", "assistq_type": 0, "model_id": 2})
        assistq_request_info_dict.append(**{"dim": "25", "key_id": "20000001", "assistq_type": 0, "model_id": 2})
        assistq_request_info_dict.append(**{"dim": "25", "key_id": "20000002", "assistq_type": 0, "model_id": 2})
        self.t.feedas.setReloadFile(AssistqRequestInfoDict, assistq_request_info_dict)

    def setAdvAndRelatedResponse(self):
        """ setAdvAndRelatedResponse """
        add_time = "2020-11-25 10:00:00"
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":11111, "unit_id":12344, "plan_id":44, "user_id":4111, "bid":4000,
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":3,
                    "pay_type":1, "general_trans_info":{"add_time":add_time, "is_ocpc_deep": True}, "entity_id": 11},
                  {"idea_id":22222, "unit_id":123442, "plan_id":442, "user_id":4112, "bid":4000,
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":4,
                    "pay_type":2, "general_trans_info":{"add_time":add_time, "is_ocpc_deep": True}, "entity_id": 22},
                  {"idea_id":33333, "unit_id":123449, "plan_id":449, "user_id":4113, "bid":4000,
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10,
                    "pay_type":1, "general_trans_info":{"add_time":add_time, "is_ocpc_deep": True}, "entity_id": 33},
                  {"idea_id":33335, "unit_id":123445, "plan_id":443, "user_id":4114, "bid":4000,
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10,
                    "pay_type":1, "general_trans_info":{"add_time":add_time, "is_ocpc_deep": True}, "entity_id": 34},
                  {"idea_id":33334, "unit_id":123446, "plan_id":444, "user_id":4115, "bid":4000,
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10,
                    "pay_type":1, "general_trans_info":{"add_time":add_time, "is_ocpc_deep": True}, "entity_id": 35}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        results = [
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.060000, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.080000, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.090000, "pv": 1, "is_pv_conf": False}]},
        ]
        self.t.new_predictor_stub.setBesAssistqData(results)
        
        mapperdata = FeedAsXboxStubData()
        xboxData1 = {"status":"0", "result_status":"0", "result": {"q_value": 0.01}}
        xboxData2 = {"status":"0", "result_status":"0", "result": {"q_value": 0.02}}
        xboxData3 = {"status":"0", "result_status":"0", "result": {"q_value": 0.03}}
        xboxData4 = {"status":"0", "result_status":"0", "result": {"q_value": 0.04}}
        xboxInfo = [xboxData1, xboxData2, xboxData3, xboxData4]
        mapperdata.setAssistUnionModelQ_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

    def setAdvAndRelatedResponseSubjectDim(self):
        """ setAdvAndRelatedResponse """
        add_time = "2020-11-25 10:00:00"
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [# when userid and subject are in dict, not seek subject
                  {"idea_id":11111, "unit_id":1111, "plan_id":11, "user_id":10000000, "bid":1000,
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":3, "subject":"10000000",
                    "pay_type":1, "general_trans_info":{"add_time":add_time, "is_ocpc_deep": True}, "entity_id": 11},
                  # when subject_stype_dtype and subject are in dict, not seek subject
                  {"idea_id":22221, "unit_id":2221, "plan_id":21, "user_id":2000, "bid":2000, "subject":"10000001",
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":4, "entity_id":21,
                    "pay_type":2, "general_trans_info":
                        {"add_time":add_time, "is_ocpc_deep":True, "deep_trans_type":28}},
                  # only subject in dict, then seek subject
                  {"idea_id":33331, "unit_id":3331, "plan_id":31, "user_id":3000, "bid":3000, "subject":"10000002",
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":4, "entity_id":31,
                    "pay_type":2, "general_trans_info":{"add_time":add_time, "is_ocpc_deep":True}},
                    
                  {"idea_id":44441, "unit_id":4441, "plan_id":41, "user_id":20000000, "bid":4000,
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":3, "subject":"20000000",
                    "pay_type":1, "general_trans_info":{"add_time":add_time, "is_ocpc_deep": True}, "entity_id": 11},
                  {"idea_id":55551, "unit_id":5551, "plan_id":51, "user_id":5000, "bid":5000, "subject":"20000001",
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":4, "entity_id":51,
                    "pay_type":2, "general_trans_info":
                        {"add_time":add_time, "is_ocpc_deep":True, "deep_trans_type":28}},
                  {"idea_id":66661, "unit_id":6661, "plan_id":61, "user_id":6000, "bid":6000, "subject":"20000002",
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":4, "entity_id":61,
                    "pay_type":2, "general_trans_info":{"add_time":add_time, "is_ocpc_deep":True}},

                  {"idea_id":77771, "unit_id":7771, "plan_id":71, "user_id":7000, "bid":7000, "subject":"70000007",
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":20, "entity_id":71,
                    "pay_type":2, "general_trans_info":{"add_time":add_time, "is_ocpc_deep":True}},]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        results = [
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.060000, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.080000, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.090000, "pv": 1, "is_pv_conf": False}]},
        ]
        self.t.new_predictor_stub.setBesAssistqData(results)
        
        mapperdata = FeedAsXboxStubData()
        xboxData1 = {"status":"0", "result_status":"0", "result": {"q_value": 0.01}}
        xboxData2 = {"status":"0", "result_status":"0", "result": {"q_value": 0.02}}
        xboxData3 = {"status":"0", "result_status":"0", "result": {"q_value": 0.03}}
        xboxData4 = {"status":"0", "result_status":"0", "result": {"q_value": 0.04}}
        xboxInfo = [xboxData1, xboxData2, xboxData3, xboxData4]
        mapperdata.setAssistUnionModelQ_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

    def testAssistqXboxRecuce(self):
        """ testAssistqXboxRecuce """

        confdict = {
            "DYNC_enable_split_assistq_request_and_apply": "1",
            "DYNC_add_new_assi?stq_info_to_asplog": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "allflow_request_assistq_srcids", "1092,1306,1244")

        self.open_data_prepare_assistq_model()
        #self.close_user_embedding_assistq_model()
        self.setAssistQParamsDict()
        self.setAdvAndRelatedResponse()

        modelIdModelVersionDict = ModelIdModelVersionDict()
        modelIdModelVersionDict.append(**{"model_id":1, "model_version":"abcd1"})
        modelIdModelVersionDict.append(**{"model_id":2, "model_version":"abcd2"})
        modelIdModelVersionDict.append(**{"model_id":1003, "model_version":"abcd3"})
        modelIdModelVersionDict.append(**{"model_id":1004, "model_version":"abcd4"})
        self.t.feedas.setReloadFile(ModelIdModelVersionDict, modelIdModelVersionDict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = [
            "modelid[1] find modelversion:[abcd1]",
            "modelid[2] find modelversion:[abcd2]",
        ]
        for expstr in exp_str:
            AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
    
    def testAssistqXboxRecuceSubjectDim(self):
        """ testAssistqXboxRecuceSubjectDim """

        confdict = {
            "DYNC_enable_split_assistq_request_and_apply": "1",
            "DYNC_add_new_assistq_info_to_asplog": "1",
            "DYNC_enable_bes_assistq_subject_dim": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "allflow_request_assistq_srcids", "1093,1092,1091")

        self.open_data_prepare_assistq_model()
        #self.close_user_embedding_assistq_model()
        self.setAssistQParamsDictSubjectDim()
        self.setAdvAndRelatedResponseSubjectDim()

        modelIdModelVersionDict = ModelIdModelVersionDict()
        modelIdModelVersionDict.append(**{"model_id":1, "model_version":"abcd1"})
        modelIdModelVersionDict.append(**{"model_id":2, "model_version":"abcd2"})
        modelIdModelVersionDict.append(**{"model_id":3, "model_version":"abcd3"})
        modelIdModelVersionDict.append(**{"model_id":4, "model_version":"abcd4"})
        self.t.feedas.setReloadFile(ModelIdModelVersionDict, modelIdModelVersionDict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        true_exp_str = [
            "AssistQParams seek subject_stype_dtype dim, key:[10000001_4_28]",
            "AssistQParams seek subject dim, key:[10000002]",
            "AssistqRequestInfo seek subject_stype_dtype dim, key:[20000001_4_28]",
            "AssistqRequestInfo seek subject dim, key:[20000002]",
            "AssistQParams seek subject dim not hint! subject:[20000000], stype:[3], dtype:[0]",
            "AssistQParams seek subject dim not hint! subject:[20000001], stype:[4], dtype:[28]",
            "AssistQParams seek subject dim not hint! subject:[20000002], stype:[4], dtype:[0]",
            "AssistQParams seek subject dim not hint! subject:[70000007], stype:[20], dtype:[0]",
            "AssistqRequestInfo seek subject dim not hint! subject:[70000007], stype:[20], dtype:[0]"
        ]
        for expstr in true_exp_str:
            AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        
        false_exp_str = [
            "AssistQParams seek subject dim, key:[10000000]",
            "AssistQParams seek subject dim, key:[10000001]",
            "AssistqRequestInfo seek subject dim, key:[20000000]",
            "AssistqRequestInfo seek subject dim, key:[20000001]",
        ]
        for expstr in false_exp_str:
            AssertFalse(self.t.checker.checkWfLogfromStr(expstr))



    def setAdv(self):
        """ setAdv """

        add_time = "2020-11-25 10:00:00"
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":11111, "unit_id":12344, "plan_id":44, "user_id":4111, "bid":4000,
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":3,
                    "pay_type":1, "general_trans_info":{"add_time":add_time, "is_ocpc_deep": True}, "entity_id": 11},
                  {"idea_id":22222, "unit_id":123442, "plan_id":442, "user_id":4112, "bid":4000,
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":4,
                    "pay_type":2, "general_trans_info":{"add_time":add_time, "is_ocpc_deep": True}, "entity_id": 22},
                  {"idea_id":33333, "unit_id":123449, "plan_id":449, "user_id":4113, "bid":4000,
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10,
                    "pay_type":1, "general_trans_info":{"add_time":add_time, "is_ocpc_deep": True}, "entity_id": 33},
                  {"idea_id":33335, "unit_id":123445, "plan_id":443, "user_id":4114, "bid":4000,
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10,
                    "pay_type":1, "general_trans_info":{"add_time":add_time, "is_ocpc_deep": True}, "entity_id": 34},
                  {"idea_id":33334, "unit_id":123446, "plan_id":444, "user_id":4115, "bid":4000,
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10,
                    "pay_type":1, "general_trans_info":{"add_time":add_time, "is_ocpc_deep": True}, "entity_id": 35},
                  {"idea_id":33335, "unit_id":123447, "plan_id":447, "user_id":4117, "bid":4000,
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "trans_type":10,
                    "pay_type":1, "general_trans_info":{"add_time":add_time, "is_ocpc_deep": True}, "entity_id": 36}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        # set bes_assistq0 // ���ظ�����Ҫ��������ƥ�� ��Ȼcts������ȷ����
        results = [
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.060000, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.160000, "pv": 1, "is_pv_conf": False}]},
        ]
        self.t.new_predictor_stub.setBesAssistqData(results) 

        results = [
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "feedcpc_pv_assistq", "q": 0.100000, "pv": 1, "is_pv_conf": False}]},
            {"instance_error_no": 0, "instance_results":
                [{"q_error_no": 0, "q_name": "feedcpc_pv_assistq", "q": 0.120000, "pv": 1, "is_pv_conf": False}]},
        ]
        self.t.new_predictor_stub.setFeedcpcPvAssistqData(results)

    def setAssistQParamsDict_1(self):
        """ setAssistQParamsDictForBothPhase """
        assistq_params_dict = AssistQParamsDict()
        assistq_params_dict.append(
            # user_cmatch
            **{"dim": 3, "key_id": "4111", "assistq_type": 0,
               "model_id": 1, "industry_id": 1,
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
            # user_cmatch
            **{"dim": 3, "key_id": "4115", "assistq_type": 0,
               "model_id": 1, "industry_id": 1,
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
            # user_cmatch
            **{"dim": 3, "key_id": "4113", "assistq_type": 0,
               "model_id": 2, "industry_id": 1,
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
            # user_cmatch
            **{"dim": 3, "key_id": "4114", "assistq_type": 0,
               "model_id": 3, "industry_id": 1,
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
            # user_cmatch
            **{"dim": 15, "key_id": "4112_545", "assistq_type": 0,
               "model_id": 4, "industry_id": 1,
               "strategy_type": 1, "his_val": 2222,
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


        assistq_partition_dict = AssistQPartitionDict()
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "1", "partition": "0", "is_used": "1"})
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "2", "partition": "0", "is_used": "1"})
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "3", "partition": "0", "is_used": "1"})
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "4", "partition": "0", "is_used": "1"})
        self.t.feedas.setReloadFile(AssistQPartitionDict, assistq_partition_dict)
        


    def testBothDataPrepareAssistqAndUserEmbeddingAssistq(self):
        """ testBothDataPrepareAssistqAndUserEmbeddingAssistq """

        confdict = {
            "DYNC_enable_assistq_on_user_embedding": "1",
            "DYNC_enable_modelid_request": "1",
            "DYNC_enable_xbox_union_model": "0",
            "DYNC_enable_feedcpc_assistq_addim_selection": "0",
            "DYNC_union_model_skip_online_assistq_predictor": "0",
            "DYNC_fix_assitq_union_model_conf": "0",
            "DYNC_enable_req_load_assitq_model_conf": "0",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

#        self.t.feedas.ModifyConfByCfmod("global_params", "allflow_request_assistq_srcids", "1092,1306,1244")
#        self.t.feedas.ModifyConfByCfmod("global_params", "pv_assistq_srcids", "1092,1244,1306")

        self.open_data_prepare_assistq_model()
#        self.close_data_prepare_assistq_model
        self.open_user_embedding_assistq_model()
        self.setAssistQParamsDict_1()
        self.setAdv()

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                                                           ".plugin_desc[plugin_name="
                                                           "new_process_assistq_dict_qvalue].alive", 1)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = [
            "modelid=[3] insert firstly, adv size=[1]",
            "modelid=[4] insert firstly, adv size=[1]",
            "modelid=[3] is found, assistq value of adv[123445] is [160000]",
            "modelid=[4] is found, assistq value of adv[123442] is [60000]",
            "user_embedding model_id[1] qvalue[100000] assistq_type[0]",
            "user_embedding model_id[2] qvalue[120000] assistq_type[0]",
            "add bes_full_assistq to besadv, model_id[1], qvalue[100000]",
            "add bes_full_assistq to besadv, model_id[2], qvalue[120000]",
            "adv[12344], modelid=[1] is received, qvalue=[100000]",
            "adv[123449], modelid=[2] is received, qvalue=[120000]",
        ]
        for expstr in exp_str:
            AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
