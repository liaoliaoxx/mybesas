#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yuheng02
@copyright: Baidu Inc
@date: 2023.02.06
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesOcpcDeepObid(FeedAsCase):
    """
    bes_deep_obid
    """
    OWNER = "yuheng02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['testBesDeepObid']

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        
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
                "plugin_desc[plugin_name=ocpc_deep_obid_pk].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_ocpc_deep_obid].alive", 1)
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
        
    def testBesDeepObid(self):
        """ test testBesDeepObid """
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ocpc_deep_obid", "1")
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

        exp_str = "[bes_ocpc_deep_obid] adv[1], tu_id[6141075], deeproiq[0.001202], raw deepq[0], deepq[1202]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] adv[1], tu_id[6141075], new_deeproiq[0.200120], "\
                "new_raw deepq[200120], new_deepq[200120]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] adv[1] use unlimit bid[500] instead bid[200] got new ratio[1.000000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] adv[1],shalow_roiq[0.050000],deep_roiq[0.200120],"\
                "shallow_bid[500],bid[200],bid_ratio[1.000000],deep_bid[400]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] unitid[111] plan_id[11] user_id[1] hit_flag[0] "\
                "bes_ocpc_deep_bid_coef_dict ocpc_deep_ad_coef[1.000000] is_set_ocpc_deep_ad_bid_coef[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] unitid[111] appsid[1251_appsid] tu[6141075] "\
                "seek bes_ocpc_deep_bid_tu_coef_dict got hit_flag[2] ocpc_deep_ad_coef[1.200000] "\
                "is_set_ocpc_deep_ad_bid_coef[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] adv[111] userid[1] get bid_mode[2] from deep_transtype[28]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] adv[111] userid[1] get deepbid[480] instead bid[200] "\
                "with limit[2000_10.000000] from deepobid[40000] shallowq[0.050000] deepq[0.200120] "\
                "deep_coef[1.200000] bid_ratio[1.000000] for bid_mode[2]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_multarget_pricesort_score] adv[1] bid[480] pricesort_q[12195] "\
                "pricesort_score[5853600] multarget_score[0.00] ue_loss[0.00] "\
                "multarget_pricesort_score[5853600.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_ocpc_deep_obid] adv[1] bes_ocpc_deep_obid bid[480] pricesort_score[5853600]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[MRI] trace new named strategy plugin[STR_smart_bid__bes_ocpc_deep_obid]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testBesDeepBidUserMode(self):
        """ test testBesDeepBidUserMode """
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ocpc_deep_obid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_bidmode_support_user", "1")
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
        
        bes_user_deep_bid_mode_dict = BesUseridDeepTypeBidModeDict()
        bes_user_deep_bid_mode_dict.append(**{"deep_trans_type":28, "user_id":1, "bid_mode":1})
        self.t.feedas.setReloadFile(BesUseridDeepTypeBidModeDict, bes_user_deep_bid_mode_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[bes_ocpc_deep_obid] adv[1], tu_id[6141075], deeproiq[0.001202], raw deepq[0], deepq[1202]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] adv[1], tu_id[6141075], new_deeproiq[0.200120], "\
                "new_raw deepq[200120], new_deepq[200120]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] adv[1] use unlimit bid[500] instead bid[200] got new ratio[1.000000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] adv[1],shalow_roiq[0.050000],deep_roiq[0.200120],"\
                "shallow_bid[500],bid[200],bid_ratio[1.000000],deep_bid[400]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] unitid[111] plan_id[11] user_id[1] hit_flag[0] "\
                "bes_ocpc_deep_bid_coef_dict ocpc_deep_ad_coef[1.000000] is_set_ocpc_deep_ad_bid_coef[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] unitid[111] appsid[1251_appsid] tu[6141075] "\
                "seek bes_ocpc_deep_bid_tu_coef_dict got hit_flag[2] ocpc_deep_ad_coef[1.200000] "\
                "is_set_ocpc_deep_ad_bid_coef[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] userid[1] deep_trans_type[28] set deep_bid_mode[1] from dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_ocpc_deep_obid] adv[111] userid[1] get bid_mode[1] from deep_transtype[28]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_ocpc_deep_obid] adv[111] userid[1] deep_transtype[28] bid_mode[1] not change bid."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testBesObidFloat(self):
        """ test testBesObidFloat """
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":25000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set bes deeproiq
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        results_roiq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 2.00, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)

        # set ceplayq,eplay_convq stub
        results_ceplayq = [
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.5, "pv": 1, "is_pv_conf": False},
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.8, "pv": 1, "is_pv_conf": False}
                ]
            }
        ]
        self.t.new_predictor_stub.setceplayqEplayconvqData(results_ceplayq)
        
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ocpc_deep_obid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_float_bid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_deep_float_bid_ratio", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_feedback", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_calc_first_price", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "limit_bid_obid_ratio", 0.02)

        # from testEplayScore:testEplayDeepBidRepair
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_eplay_deep_bid_repair", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_trans_id_from_feedbs", "1")
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info_to_tianlu", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_eplay_deep_bid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_eplay_pricesortscore_use_pricesortq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_into_print_simu", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_eplay_charge_fix", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_eplay_deepq_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=calc_score]." \
                "plugin_desc[plugin_name=calc_eplay_score].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=calc_score]" \
                ".plugin_desc[plugin_name=calc_eplay_score].plugin_params.exchange_pricesortq_in_eplay", \
                3500)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=calc_score]" \
                ".plugin_desc[plugin_name=calc_eplay_score].plugin_params.eplay_deepq_ftypes", \
                "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1251)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1251].stra_desc[name=smart_bid]" \
                ".plugin_desc[plugin_name=bes_ocpc_deep_obid].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1251].stra_desc[name=smart_bid]" \
                ".plugin_desc[plugin_name=bes_ocpc_deep_obid].plugin_params.exchange_ratio_in_eplay_deep_bid", 1.0)
        

        # conf for ceplayq, eplay_convq
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_srcids", '1249,1250,1251,1288,1408,1609,1527')
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", '1')
        self.t.feedas.ModifyConfByCfmod("global_params", "feedeplayq_mtids", "16518,16525,16532,16538,16510")
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_mtids", "16518,16525,16532,16538,16510")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", '1')

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        str = "gid_conf[gid=1].stra_desc[name=data_prepare]"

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
        # end testEplayScore:testEplayDeepBidRepair
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_print_eplay_deep_to_asp", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_eplay_deepq_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_get_enetity_id_from_proxy", "1")
         
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11, "entity_id": 1,
                   "user_id":1, "bid":1000, "ad_type":4, "ad_lib_src": 1, "mt_id": 16518,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":10000, "trans_form":1,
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

        bes_eplay_deepq_whitelist_dict = BesEplayDeepqWhiteListDict()
        bes_eplay_deepq_whitelist_dict.append(**{"src_id":1251, "entityid":1, "userid":1, "unitid":0})
        self.t.feedas.setReloadFile(BesEplayDeepqWhiteListDict, bes_eplay_deepq_whitelist_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[ocpc_bid] unitid[111] has float_bid[650.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[ocpc_bid] adv[1] record float_bid_before_limit[650.000000] "\
                "from float_bid[650.000000] before limit[200]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] adv[1] use unlimit float_bid[650.000000] instead float_bid[200.000000] "\
                "got new ratio[1.300000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesObidFloatCiliu(self):
        """ test testBesObidFloatCiliu """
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ocpc_deep_obid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_bidmode_support_user", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_float_bid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_deep_float_bid_ratio", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_feedback", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_calc_first_price", "1")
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
        
        bes_user_deep_bid_mode_dict = BesUseridDeepTypeBidModeDict()
        bes_user_deep_bid_mode_dict.append(**{"deep_trans_type":28, "user_id":1, "bid_mode":1})
        self.t.feedas.setReloadFile(BesUseridDeepTypeBidModeDict, bes_user_deep_bid_mode_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[ocpc_bid] unitid[111] has float_bid[650.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[ocpc_bid] adv[1] record float_bid_before_limit[650.000000] "\
                "from float_bid[650.000000] before limit[200]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "limit_bid_obid set adv[1] new_bid[200.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] adv[1] use unlimit float_bid[650.000000] instead float_bid[200.000000] "\
                "got new ratio[1.300000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] userid[1] deep_trans_type[28] set deep_bid_mode[1] from dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_ocpc_deep_obid] adv[111] userid[1] get bid_mode[1] from deep_transtype[28]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_ocpc_deep_obid] adv[111] userid[1] deep_transtype[28] bid_mode[1] not change bid."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_deep_obid] adv[111] userid[1] tu[6141075] adjust bid from [200.000000] to [192] "\
                "with final prem[0.960096] calc ratio[0.300000_0.200000] limit[1.200000_0.800000] "\
                "deepq[0.200120] deep_obid[40000] obid[10000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesObidFloatAfterCali(self):
        """ test testBesObidFloatAfterCali """
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":25000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set bes deeproiq
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        results_roiq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 2.00, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)

        # set ceplayq,eplay_convq stub
        results_ceplayq = [
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.5, "pv": 1, "is_pv_conf": False},
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.8, "pv": 1, "is_pv_conf": False}
                ]
            }
        ]
        self.t.new_predictor_stub.setceplayqEplayconvqData(results_ceplayq)
        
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ocpc_deep_obid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_float_bid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_deep_float_bid_ratio", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_feedback", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_calc_first_price", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "limit_bid_obid_ratio", 0.02)

        # from testEplayScore:testEplayDeepBidRepair
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_eplay_deep_bid_repair", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_trans_id_from_feedbs", "1")
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info_to_tianlu", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_eplay_deep_bid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_eplay_pricesortscore_use_pricesortq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_into_print_simu", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_eplay_charge_fix", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_eplay_deepq_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=calc_score]." \
                "plugin_desc[plugin_name=calc_eplay_score].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=calc_score]" \
                ".plugin_desc[plugin_name=calc_eplay_score].plugin_params.exchange_pricesortq_in_eplay", \
                3500)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=calc_score]" \
                ".plugin_desc[plugin_name=calc_eplay_score].plugin_params.eplay_deepq_ftypes", \
                "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1251)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1251].stra_desc[name=smart_bid]" \
                ".plugin_desc[plugin_name=bes_ocpc_deep_obid].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1251].stra_desc[name=smart_bid]" \
                ".plugin_desc[plugin_name=bes_ocpc_deep_obid].plugin_params.exchange_ratio_in_eplay_deep_bid", 1.0)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_smart_bid].alive", 1)

        

        # conf for cali
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_roiq_factor_by_idtype", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besroiq_only_pricescore", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_besroiq_calibration", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_float_bid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_feedbesroihq", "1")

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."\
                        "models[model_name=feedbesroihq].adv_response_handler", "besroihq_handler")
        

        bes_roiq_calibration_dict = BesRoiqCalibrationDict() 
        bes_roiq_calibration_dict.append(**{"cmatch": 672, "key": 1, 'level': 2, 
                'cn': '0', 'is_bes_cache_adv': '0', 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        self.t.feedas.setReloadFile(BesRoiqCalibrationDict, bes_roiq_calibration_dict)
        bes_roiq_factor_by_idtype_dict = BesRoiqFactorByIdTypeDict() 
        bes_roiq_factor_by_idtype_dict.append(**{"userid": 1, "has_idfa": 1, 'q_factor': 0.01
                    })
        self.t.feedas.setReloadFile(BesRoiqFactorByIdTypeDict, bes_roiq_factor_by_idtype_dict)
        

        # conf for smart_bid
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_ocpc_tu_smart_bid", "1")
        bes_smart_bid_dict = BesSmartBidDict()
        bes_smart_bid_dict.append(**{"cmatch":672, "app_sid":"1251_appsid",
            "tu":"6141075", "bid_ratio":0.9})
        bes_smart_bid_dict.append(**{"cmatch":672, "app_sid":"1251_appsid",
            "tu":"0", "bid_ratio":0.8})
        bes_smart_bid_dict.append(**{"cmatch":672, "app_sid":"0",
            "tu":"0", "bid_ratio":0.7})
        self.t.feedas.setReloadFile(BesSmartBidDict, bes_smart_bid_dict)
        

        # conf for ceplayq, eplay_convq
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_srcids", '1249,1250,1251,1288,1408,1609,1527')
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", '1')
        self.t.feedas.ModifyConfByCfmod("global_params", "feedeplayq_mtids", "16518,16525,16532,16538,16510")
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_mtids", "16518,16525,16532,16538,16510")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", '1')

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        str = "gid_conf[gid=1].stra_desc[name=data_prepare]"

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
        # end testEplayScore:testEplayDeepBidRepair
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_print_eplay_deep_to_asp", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_eplay_deepq_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_get_enetity_id_from_proxy", "1")
         
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11, "entity_id": 1,
                   "user_id":1, "bid":1000, "ad_type":4, "ad_lib_src": 1, "mt_id": 16518,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":10000, "trans_form":1,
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

        bes_eplay_deepq_whitelist_dict = BesEplayDeepqWhiteListDict()
        bes_eplay_deepq_whitelist_dict.append(**{"src_id":1251, "entityid":1, "userid":1, "unitid":0})
        self.t.feedas.setReloadFile(BesEplayDeepqWhiteListDict, bes_eplay_deepq_whitelist_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # bid
        exp_str = "[ocpc_bid] unitid[111] has float_bid[650.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[ocpc_bid] adv[1] record float_bid_before_limit[650.000000] "\
                "from float_bid[650.000000] before limit[200]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # bes_smart_bid
        exp_str = "[bes_smart_bid] adv[1] before bes_smart_bid float_bid[200.000000], bid_ratio[0.864000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_smart_bid] adv[1] after bes_smart_bid float_bid[180.000000], bid_ratio[0.864000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # besroiq_smart_bid  (cali)
        exp_str = "[besroiq_smart_bid] before besroiq calibration float_bid:[180.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[besroiq_smart_bid] besroiq calibration float_bid:[738.000000], new_roiq[205000], roiq[50000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # eplay
        exp_str = "[calc_eplay_score] adv[111] pricesort_q[12195], eplay_bid[0], float_bid[738.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # deep_bid_ratio
        exp_str = "[bes_ocpc_deep_obid] adv[1] use unlimit float_bid[650.000000] instead float_bid[738.000000] "\
                "got new ratio[0.317073]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesObidFloatCiliuNew(self):
        """ test testBesObidFloatCiliuNew """
        # set bes deeproiq
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        results_roiq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 2.00, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_roiq_prem_double_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bid_trace", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_float_bid", "1")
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ocpc_deep_obid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_bidmode_support_user", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_float_bid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_deep_float_bid_ratio", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_feedback", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_calc_first_price", "1")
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
        
        bes_user_deep_bid_mode_dict = BesUseridDeepTypeBidModeDict()
        bes_user_deep_bid_mode_dict.append(**{"deep_trans_type":28, "user_id":1, "bid_mode":1})
        self.t.feedas.setReloadFile(BesUseridDeepTypeBidModeDict, bes_user_deep_bid_mode_dict)

        new_dict = BesDeepRoiqPremDoubleDictNew()
        new_dict.append(**{"key":1, "cmatch":672, "deep_trans_type":28, "ad_id":111,\
                "tu": "6141075", "prem_uper_ratio": 0.3, "prem_uper_limit": 1.2,\
                "prem_down_ratio": 0.2, "prem_down_limit": 0.8, "target_dcvr":0.2})
        self.t.feedas.setReloadFile(BesDeepRoiqPremDoubleDictNew, new_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "userid[1], unitid[111] cmatch[672] tu[6141075] deeptranstype[28] "\
                "hit_bes_deeproiq_prem_double_dict_new[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[111] userid[1] tu[6141075] adjust bid from [200.000000] to [200] " \
                "with final prem[1.000180] calc ratio[0.300000_0.200000] " \
                "limit[1.200000_0.800000] deepq[0.200120] deep_obid[40000] obid[10000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "deep_adv[1] deep_strategy BES_FULL_SHALLOW bid[200] bid_trace[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



   
