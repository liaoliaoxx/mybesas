#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: chenshuaihua
@copyright: Baidu Inc
@date: 2021.11.15
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesRoiqCacheCalibration(FeedAsCase):
    """
    besroiq
    """
    OWNER = "chenshuaihua"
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
                "models[model_name=feedbesroiq].enabled", 1)
        #self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        #    "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1) 
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        update = {"cache_adv_list": [{"ideaid": 1,
            "matchtype": 0, "winfoid": 2, "bucket": 1,
            "orig_ctrq": 100, "orig_roiq": 200, "roiq": 200, "eplayq":10, "mining_type": 22}]}
        redisStubData.setData("bc_idfa_test_123_qimaolist1", update)
 
        confdict = {"DYNC_bes_media_info":"1",
                    "DYNC_add_bes_field":"1",
                    "DYNC_notice_add_tu_appsid_fix": "1",
                    "DYNC_bes_smart_bid_fix": "1",
                    "DYNC_add_bes_related_field":"1",
                "DYNC_add_tu_rta_whitelist": 1,
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_add_bes_cache_log": 1,
                "DYNC_enable_bes_roiq_cache_calibrate": 1,
                "DYNC_close_set_roiq_cali_in_smartbid": 1
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")
        besroiq_calibration_dict = BesRoiqCalibrationDict() 
        besroiq_calibration_dict.append(**{"cmatch": 672, "key": 111, 'level': 4, 
                'cn': 'baidu', 'is_bes_cache_adv': '1', 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        besroiq_calibration_dict.append(**{"cmatch": 672, "key": 111, 'level': 9, 
                'cn': 'baidu', 'is_bes_cache_adv': '100', 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        besroiq_calibration_dict.append(**{"cmatch": 672, "key": 222, 'level': 9, 
                'cn': 'baidu', 'is_bes_cache_adv': '200', 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.3\t]"
                    })
        besroiq_calibration_dict.append(**{"cmatch": 672, "key": 3, 'level': 7, 
                'cn': 'baidu', 'is_bes_cache_adv': '300', 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.4\t]"
                    })
        self.t.feedas.setReloadFile(BesRoiqCalibrationDict, besroiq_calibration_dict)
        besroiq_logit_delta_dict = BesRoiqLogitDeltaDict() 
        besroiq_logit_delta_dict.append(**{"cmatch": 672, "key": 111, 'level': 4, 'tu': '6141075',
            'k': 0, 'b': 0})
        self.t.feedas.setReloadFile(BesRoiqLogitDeltaDict, besroiq_logit_delta_dict)
 
    def testBesRoiqCacheCalibration(self):
        """ test roi response"""
        results = [{"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 0.001, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 0.02, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 10, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 0.5, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(results)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")

         
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100},
                {"idea_id":1, "unit_id":222, "plan_id":22,
                 "user_id":2, "bid":2000, "ad_type":4,
                 "bid_type":3, "ocpc_level":2, "ocpc_bid":100},
                {"idea_id":1, "unit_id":333, "plan_id":33,
                 "user_id":3, "bid":3000, "ad_type":4,
                 "bid_type":3, "ocpc_level":2, "ocpc_bid":100},
                {"idea_id":1, "unit_id":444, "plan_id":44,
                 "user_id":4, "bid":4000, "ad_type":4,
                 "bid_type":3, "ocpc_level":2, "ocpc_bid":100}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "Dict bes_roiq_calibrate_dict cmatch[672], key[111], level[4], cn[baidu], cali_flag[1], "
        "bin_idx[0], x[0.000200], x range found, a[0.100000], b[0.200000], cali_x[0.200020]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesRoiqLogitDeltaDict(self):
        """ test roi response"""
        results = [{"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 0.001, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 0.02, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 10, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 0.5, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(results)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_roiq_logit_delta", "1")

         
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11,
                "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100},
                {"idea_id":1, "unit_id":222, "plan_id":22,
                 "user_id":2, "bid":2000, "ad_type":4,
                 "bid_type":3, "ocpc_level":2, "ocpc_bid":100},
                {"idea_id":1, "unit_id":333, "plan_id":33,
                 "user_id":3, "bid":3000, "ad_type":4,
                 "bid_type":3, "ocpc_level":2, "ocpc_bid":100},
                {"idea_id":1, "unit_id":444, "plan_id":44,
                 "user_id":4, "bid":4000, "ad_type":4,
                 "bid_type":3, "ocpc_level":2, "ocpc_bid":100}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes_roiq_logit_delta, adv[1], tu_id[6141075], froiq[0.000200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "Dict bes_roiq_logit_delta_dict cmatch[672], key[111], level[4], cn[6141075], x[0.000200]"
        " k[0], b[0], new_x[0.500000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "after logit delta, adv[1], tu_id[6141075], new_roiq[0.500000], logit_delta_roiq[500000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesRoiqCacheCalibrationSupportMiningtype(self):
        """ testBesRoiqCacheCalibrationSupportMiningtype"""
        results = [{"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 0.001, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 0.02, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 10, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 0.5, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(results)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_roiq_calibrate_support_mining_type", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_close_set_roiq_cali_in_smartbid", "1")
        
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "mining_type": 100},
                {"idea_id":1, "unit_id":222, "plan_id":22,
                 "user_id":2, "bid":2000, "ad_type":4,
                 "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "mining_type": 200},
                {"idea_id":1, "unit_id":333, "plan_id":33,
                 "user_id":3, "bid":3000, "ad_type":4,
                 "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "mining_type": 300},
                {"idea_id":1, "unit_id":444, "plan_id":44,
                 "user_id":4, "bid":4000, "ad_type":4,
                 "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "mining_type": 400}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "Dict bes_roiq_calibrate_dict cmatch[672], key[111], level[9], cn[baidu], cali_flag[100], "
        "bin_idx[0], x[0.000200], x range found, a[0.100000], b[0.200000], cali_x[0.200020]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "Dict bes_roiq_calibrate_dict cmatch[672], key[222], level[9], cn[baidu], cali_flag[200], "
        "bin_idx[0], x[0.000200], x range found, a[0.100000], b[0.200000], cali_x[0.300020]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "Dict bes_roiq_calibrate_dict cmatch[672], key[3], level[7], cn[baidu], cali_flag[300], "
        "bin_idx[0], x[0.000200], x range found, a[0.100000], b[0.200000], cali_x[0.400020]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testSetBesRoiqCalibrationInDataPrepare(self):
        """ testSetBesRoiqCalibrationInDataPrepare"""
        results = [{"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 0.001, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 0.02, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 10, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq",
                      "q": 0.5, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(results)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=smart_bid]."
                "plugin_desc[plugin_name=ocpc_bid].alive", 0)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_close_set_roiq_cali_in_smartbid", "1")
         
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id":1, "unit_id":111, "plan_id":11,
                   "user_id":1, "bid":1000, "ad_type":4,
                   "bid_type":3, "ocpc_level":2, "ocpc_bid":100},
                {"idea_id":1, "unit_id":222, "plan_id":22,
                 "user_id":2, "bid":2000, "ad_type":4,
                 "bid_type":3, "ocpc_level":2, "ocpc_bid":100},
                {"idea_id":1, "unit_id":333, "plan_id":33,
                 "user_id":3, "bid":3000, "ad_type":4,
                 "bid_type":3, "ocpc_level":2, "ocpc_bid":100},
                {"idea_id":1, "unit_id":444, "plan_id":44,
                 "user_id":4, "bid":4000, "ad_type":4,
                 "bid_type":3, "ocpc_level":2, "ocpc_bid":100}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "Dict bes_roiq_calibrate_dict cmatch[672], key[111], level[4], cn[baidu], cali_flag[1], "
        "bin_idx[0], x[0.000200], x range found, a[0.100000], b[0.200000], cali_x[0.200020]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "before set roiq cali in data_prepare, adv[1], roiq[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "after set roiq cali in data_prepare, adv[1], roiq[200020]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[1] set roiq cali q[0.200020] in data_prepare"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
