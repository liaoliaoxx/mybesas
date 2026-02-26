#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yuheng02
@copyright: Baidu Inc
@date: 2022.07.05
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesDeepAppendCoef(FeedAsCase):
    """
    bes_deep_append_coef
    """
    OWNER = "yuheng02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """�������õȿ�������д"""
        # ���ļ���������
        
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=smart_bid]."
                "plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=besroiq_smart_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=ocpc_deep_obid_pk].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
               "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)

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
        confdict = { "DYNC_enable_bes_roiq_cache_calibrate": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_deeproiq].enabled", 1)
        #self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        #    "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1) 
        #redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        #update = {"cache_adv_list": [{"ideaid": 1,
        #    "matchtype": 0, "winfoid": 2, "bucket": 1,
        #    "orig_ctrq": 100, "orig_roiq": 200, "eplayq":10, "mining_type": 22}]}
        #redisStubData.setData("bc_idfa_test_123_qimaolist1", update)
 
        confdict = {"DYNC_bes_media_info":"1",
                    "DYNC_add_bes_field":"1",
                    "DYNC_notice_add_tu_appsid_fix": "1",
                    "DYNC_bes_smart_bid_fix": "1",
                    "DYNC_add_bes_related_field":"1",
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_add_bes_cache_log": 1,
                "DYNC_enable_bes_deep_roiq_calibrate": 1,
                "DYNC_enable_feedbesroihq": "1",
                "DYNC_feedbes_roiq": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")
        bes_deeproiq_calibration_dict = BesDeepRoiqCalibrationDict() 
        bes_deeproiq_calibration_dict.append(**{"cmatch": 672, "key": 111, 'level': 4, 
                'tu': '6141075', 'is_bes_cache_adv': '0', 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        self.t.feedas.setReloadFile(BesDeepRoiqCalibrationDict, bes_deeproiq_calibration_dict)
 
    def testBesDeepAppendCoef(self):
        """ test BesDeepAppendCoef """
        # set bes deeproiq
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        results_roiq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.025, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")
         
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100,
                   "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        bes_deep_append_coef = BesOcpcDeepBidTuCoefDict()
        bes_deep_append_coef.append(**{"dim":2, "unit_id":111, "tu":"6141075", "reach_adjust_coe":1.2})
        self.t.feedas.setReloadFile(BesOcpcDeepBidTuCoefDict, bes_deep_append_coef)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[ocpc_deep_obid_pk] adv[1],shalow_roiq[0.025000],deep_roiq[0.200120],"\
                "shallow_bid[2],bid[2],bid_ratio[1.000000],deep_bid[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_deep_obid_pk] in bes_ocpc_deep_bid_coef_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_deep_obid_pk] unitid[111] plan_id[11] user_id[1] hit_flag[0] "\
                "bes_ocpc_deep_bid_coef_dictocpc_deep_cmatch_coef[1.000000] "\
                "ocpc_deep_ad_coef[1.000000] is_set_ocpc_deep_ad_bid_coef[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_deep_obid_pk] unitid[111] appsid[1251_appsid] tu[6141075] seek "\
                "bes_ocpc_deep_bid_tu_coef_dict got hit_flag[2] "\
                "ocpc_deep_ad_coef[1.200000] is_set_ocpc_deep_ad_bid_coef[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
 
    def testBesFixDeepDoubleCoef(self):
        """ test BesFixDeepDoubleCoef """
        # set bes deeproiq
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        results_roiq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 2.00, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_fix_deep_double_coef", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_limit_bid_obid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_fix_shallow_bid_bug", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "limit_bid_obid_ratio", 0.02)
         
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100,
                   "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        bes_deep_append_coef = BesOcpcDeepBidTuCoefDict()
        bes_deep_append_coef.append(**{"dim":2, "unit_id":111, "tu":"6141075", "reach_adjust_coe":1.2})
        self.t.feedas.setReloadFile(BesOcpcDeepBidTuCoefDict, bes_deep_append_coef)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[ocpc_bid] adv[111] cal bid[5] reach_adjust_coe[1.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_bid] adv[1] record bid_before_limit[5] from bid[5] before limit[2]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_bid] limit_bid_obid set adv[1] new_bid[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_deep_obid_pk] adv[1] use unlimit bid[5] "\
                "instead bid[2] got new ratio[1.000000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testBesIndependDeepWeight(self):
        """ test BesIndependDeepWeight """
        # set bes deeproiq
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        results_roiq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 2.00, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_fix_deep_double_coef", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_linear_weighted_bid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_get_ocpc_deep_bid_weight_from_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_limit_bid_obid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_share_deep_bid_weight", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_fix_shallow_bid_bug", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_independ_deep_weight", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "limit_bid_obid_ratio", 0.02)
         
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100,
                   "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        bes_deep_append_coef = BesOcpcDeepBidTuCoefDict()
        bes_deep_append_coef.append(**{"dim":2, "unit_id":111, "tu":"6141075", "reach_adjust_coe":1.2})
        self.t.feedas.setReloadFile(BesOcpcDeepBidTuCoefDict, bes_deep_append_coef)
        
        bes_deep_weight = BesOcpcDeepBidWeightDict()
        bes_deep_weight.append(**{"dim":1, "cmatch":0, "deep_trans_type":28, "ad_id":111, "weight_value":0.5})
        self.t.feedas.setReloadFile(BesOcpcDeepBidWeightDict, bes_deep_weight)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[ocpc_bid] adv[111] cal bid[5] reach_adjust_coe[1.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_bid] adv[1] record bid_before_limit[5] from bid[5] before limit[2]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_bid] limit_bid_obid set adv[1] new_bid[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_deep_obid_pk] adv[1] use unlimit bid[5] "\
                "instead bid[2] got new ratio[1.000000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_deep_obid_pk] in bes_ocpc_deep_bid_weight_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_deep_obid_pk] adv[111] bes_ocpc_deep_bid_weight_dict[0.500000] "\
                "found in UNITID_DIM"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_deep_obid_pk] adv[111] set bes_deep_weight[0.500000] "\
                "from[0.500000] with bes_weight_set[1]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testBesDeepqDoublePrem(self):
        """ test testBesDeepqDoublePrem """
        # set bes deeproiq
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        results_roiq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 2.00, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_fix_deep_double_coef", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_linear_weighted_bid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_get_ocpc_deep_bid_weight_from_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_limit_bid_obid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_share_deep_bid_weight", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_fix_shallow_bid_bug", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_independ_deep_weight", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_roiq_prem", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_roiq_prem_double", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "limit_bid_obid_ratio", 0.02)
         
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":10000,
                   "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        bes_deep_append_coef = BesOcpcDeepBidTuCoefDict()
        bes_deep_append_coef.append(**{"dim":2, "unit_id":111, "tu":"6141075", "reach_adjust_coe":1.2})
        self.t.feedas.setReloadFile(BesOcpcDeepBidTuCoefDict, bes_deep_append_coef)
        
        bes_deep_weight = BesOcpcDeepBidWeightDict()
        bes_deep_weight.append(**{"dim":1, "cmatch":0, "deep_trans_type":28, "ad_id":111, "weight_value":0.0})
        self.t.feedas.setReloadFile(BesOcpcDeepBidWeightDict, bes_deep_weight)
        
        bes_deeq_prem_dict = BesDeepRoiqPremDict()
        bes_deeq_prem_dict.append(**{"key":1, "cmatch":672, "deep_trans_type":28, "ad_id":111,\
                "tu": "6141075", "prem_ratio": 0.3, "prem_limit": 1.2})
        self.t.feedas.setReloadFile(BesDeepRoiqPremDict, bes_deeq_prem_dict)
        
        bes_deeq_prem_double_dict = BesDeepRoiqPremDoubleDict()
        bes_deeq_prem_double_dict.append(**{"key":1, "cmatch":672, "deep_trans_type":28, "ad_id":111,\
                "tu": "6141075", "prem_uper_ratio": 0.3, "prem_uper_limit": 1.2,\
                "prem_down_ratio": 0.2, "prem_down_limit": 0.8})
        self.t.feedas.setReloadFile(BesDeepRoiqPremDoubleDict, bes_deeq_prem_double_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[ocpc_deep_obid_pk] adv[1], tu_id[6141075], deeproiq[0.001202], raw deepq[0], deepq[1202]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_deep_obid_pk] adv[1],shalow_roiq[0.050000],deep_roiq[0.200120],"\
                "shallow_bid[500],bid[200],bid_ratio[1.000000],deep_bid[400]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_deep_obid_pk] unitid[111] ocpc_deep_bagging bid[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_deep_obid_pk] unitid[111] ocpc_deep_adjust bid[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[ocpc_deep_obid_pk] adv[111] userid[1] tu[6141075] adjust bid from [200] to [192] "\
                "with final prem[0.960096] calc ratio[0.300000_0.200000] limit[1.200000_0.800000] "\
                "deepq[0.200120] deep_obid[40000] obid[10000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        

    def testBesDeepFeteTrace(self):
        """ test testBesDeepFeteTrace """

        self.t.feedas.setGflag("qa_fete_trace", "yes")
        self.t.feedas.setConfValue("feedas", "FETE_TRACE_REQUEST_OPEN", "1")
        self.t.feedas.setConfValue("feedas", "FETE_TRACE_RESPONSE_OPEN", "1")

        # set bes deeproiq
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        results_roiq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.025, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")
         
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100,
                   "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        bes_deep_append_coef = BesOcpcDeepBidTuCoefDict()
        bes_deep_append_coef.append(**{"dim":2, "unit_id":111, "tu":"6141075", "reach_adjust_coe":1.2})
        self.t.feedas.setReloadFile(BesOcpcDeepBidTuCoefDict, bes_deep_append_coef)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = r'{"sid":"[0-9a-f]+","module":"bes_deeproiq_0"}'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str, logpath="/log/fete_trace_request.log"))

        exp_str = r'{"sid":"[0-9a-f]+","module":"bes_deeproiq_0"}'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str, logpath="/log/fete_trace_response.log"))

    def testBesDeepqDoublePremAppend(self):
        """ test testBesDeepqDoublePrem Append """
        # set bes deeproiq
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        results_roiq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 2.00, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_fix_deep_double_coef", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_linear_weighted_bid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_get_ocpc_deep_bid_weight_from_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_limit_bid_obid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_share_deep_bid_weight", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_fix_shallow_bid_bug", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_independ_deep_weight", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_roiq_prem", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_roiq_prem_double", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deepq_prem_append", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ocpc_deep_obid", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "limit_bid_obid_ratio", 0.02)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=ocpc_deep_obid_pk].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_ocpc_deep_obid].alive", 1)
         
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":10000,
                   "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        bes_deep_append_coef = BesOcpcDeepBidTuCoefDict()
        bes_deep_append_coef.append(**{"dim":2, "unit_id":111, "tu":"6141075", "reach_adjust_coe":1.2})
        self.t.feedas.setReloadFile(BesOcpcDeepBidTuCoefDict, bes_deep_append_coef)
        
        bes_deep_weight = BesOcpcDeepBidWeightDict()
        bes_deep_weight.append(**{"dim":1, "cmatch":0, "deep_trans_type":28, "ad_id":111, "weight_value":0.0})
        self.t.feedas.setReloadFile(BesOcpcDeepBidWeightDict, bes_deep_weight)
        
        bes_deeq_prem_dict = BesDeepRoiqPremDict()
        bes_deeq_prem_dict.append(**{"key":1, "cmatch":672, "deep_trans_type":28, "ad_id":111,\
                "tu": "6141075", "prem_ratio": 0.3, "prem_limit": 1.2})
        self.t.feedas.setReloadFile(BesDeepRoiqPremDict, bes_deeq_prem_dict)
        
        bes_deeq_prem_double_dict = BesDeepRoiqPremDoubleDict()
        bes_deeq_prem_double_dict.append(**{"key":1, "cmatch":672, "deep_trans_type":26, "ad_id":111,\
                "tu": "6141075", "prem_uper_ratio": 0.3, "prem_uper_limit": 1.2,\
                "prem_down_ratio": 0.2, "prem_down_limit": 0.8})
        self.t.feedas.setReloadFile(BesDeepRoiqPremDoubleDict, bes_deeq_prem_double_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[bes_ocpc_deep_obid] adv[1],shalow_roiq[0.050000],deep_roiq[0.200120],"\
                "shallow_bid[500],bid[200],bid_ratio[1.000000],deep_bid[400]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_ocpc_deep_obid] adv[111] userid[1] get bid_mode[2] from deep_transtype[26]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_ocpc_deep_obid] adv[111] userid[1] tu[6141075] adjust deep bid from [400] to [384]"\
                " with final prem[0.960096] calc ratio[0.300000_0.200000] limit[1.200000_0.800000] "\
                "deepq[0.200120] deep_obid[40000] obid[10000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_ocpc_deep_obid] adv[111] userid[1] get deepbid[384] instead bid[200] "\
                "with limit[2000_10.000000] from deepobid[40000] shallowq[0.050000] deepq[0.200120] "\
                "deep_coef[1.000000] bid_ratio[1.000000] for bid_mode[2]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
