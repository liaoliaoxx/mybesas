#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhaorutoa
@copyright: Baidu Inc
@date: 2021.12.23
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesDeepRoiqCalibration(FeedAsCase):
    """
    bes_deeproiq
    """
    OWNER = "zhaorutao"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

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
                "DYNC_close_set_deep_cali_in_smartbid": 1
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")
        bes_deeproiq_calibration_dict = BesDeepRoiqCalibrationDict() 
        bes_deeproiq_calibration_dict.append(**{"cmatch": 672, "key": 111, 'level': 4, 
                'tu': '6141075', 'is_bes_cache_adv': '0', 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        self.t.feedas.setReloadFile(BesDeepRoiqCalibrationDict, bes_deeproiq_calibration_dict)
        bes_deeproiq_logit_delta_dict = BesDeepRoiqLogitDeltaDict() 
        bes_deeproiq_logit_delta_dict.append(**{"cmatch": 672, "key": 111, 'level': 4, 
            'tu': '6141075', 'k':0, 'b':0})
        self.t.feedas.setReloadFile(BesDeepRoiqLogitDeltaDict, bes_deeproiq_logit_delta_dict)
 
 
    def testBesDeepRoiqCalibration(self):
        """ test roi response"""
        # set bes deeproiq
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")

         
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100,
                   "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[1], tu_id[6141075], deeproiq[0.001202], raw deepq[0], deepq[1202]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "Dict bes_deep_roiq_calibrate_dict cmatch[672], key[111], level[4], tu[6141075], cache_adv_flag[0], "
        "bin_idx[0], x[0.001202], x range found, a[0.100000], b[0.200000], cali_x[0.200120]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1], tu_id[6141075], new_deeproiq[0.200120], new_raw deepq[200120], new_deepq[200120]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesDeepRoiqLogitDelta(self):
        """ test deep roiq logit delta"""
        # set bes deeproiq
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cache_with_bs_deeproiq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_logit_delta", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")

        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100,
                   "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "before logit delta, adv[1], tu_id[6141075], deeproiq[0.001202], raw deepq[0], deepq[1202]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "after logit delta, adv[1], tu_id[6141075], new_deeproiq[0.500000],"
        " new_raw deepq[500000], new_deepq[500000], logit_delta_deeproiq[500000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testSetBesDeepRoiqCalibrationInDataPrepare(self):
        """ testSetBesDeepRoiqCalibrationInDataPrepare"""
        # set bes deeproiq
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_close_set_deep_cali_in_smartbid", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")

         
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100,
                   "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[1], tu_id[6141075], deeproiq[0.001202], raw deepq[0], deepq[1202]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "Dict bes_deep_roiq_calibrate_dict cmatch[672], key[111], level[4], tu[6141075], cache_adv_flag[0], "
        "bin_idx[0], x[0.001202], x range found, a[0.100000], b[0.200000], cali_x[0.200120]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1], tu_id[6141075], new_deeproiq[0.200120], new_raw deepq[200120], new_deepq[200120]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before set deeproiq cali in data_prepare, adv[1], deeproiq[1202]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after set deeproiq cali in data_prepare, adv[1], deeproiq[200120]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1] set deep cali q[0.200120] in data_prepare"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
