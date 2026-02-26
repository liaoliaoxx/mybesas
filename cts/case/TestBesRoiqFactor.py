#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhoujie17
@copyright: Baidu Inc
@date: 2023-04-07
"""
from lib.feedasmodule.feedas_import import *

class TestBesRoiqFactor(FeedAsCase):
    """
    Test PredictorAdvHandler
    """
    OWNER = "zhoujie17"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common config"""
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"b4447_idfa_v2", "type":5, "crypto":1, "source":1},'  # idfa
                '{"id":"9EE5CDEAA29D10B31F940C434A447B9D", "type":8, "crypto":3, "source":1},' # baidu_id
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"dc_cuid\",\"value\":\"cuid_123\"},"
                "{\"key\":\"os_id\",\"value\":\"1\"},"
                "{\"key\":\"wosid\",\"value\":\"1\"},"
                "{\"key\":\"device_id\",\"value\":\"imei_123\"},"
                "{\"key\":\"imei_md5\",\"value\":\"imei_md5_123\"},"
                "{\"key\":\"oaid_v\",\"value\":\"oaid_123\"},"
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"passport_user_id_ums\",\"value\":\"987654321\"},"
                "{\"key\":\"dev_tp\",\"value\":\"test_bes_brand\"},"
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"wi\", \"value\":\"1251_wi\"}," \
                    "{\"key\":\"fn\", \"value\":\"1251_fn\"}," \
                    "{\"key\":\"ctk\", \"value\":\"1251_ctk\"}," \
                    "{\"key\":\"tu\", \"value\":\"6141075\"}," \
                    "{\"key\":\"tm\", \"value\":\"1251_tm\"}," \
                    "{\"key\":\"acid\", \"value\":\"1251_acid\"}," \
                    "{\"key\":\"sdk_v\", \"value\":\"1251_sdkv\"}," \
                    "{\"key\":\"ssp\", \"value\":\"1251_ssp\"}," \
                    "{\"key\":\"td\", \"value\":\"1251_td\"}," \
                    "{\"key\":\"ch\", \"value\":\"1251_ch\"}," \
                    "{\"key\":\"nttp\", \"value\":\"1251_nttp\"}," \
                    "{\"key\":\"app_sid\", \"value\":\"1251_appsid\"}"
                    "]}"
            "]}",
            "req_print":"wuid:wiaui_1309841333_7833;wosid:1;wosver:windows;wbwsid:800;"\
                    "wpt:2;cuid:cuid_test"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        switches = {
                "DYNC_enable_feedbesroihq": 1,
                "DYNC_enable_bes_device_id_info": 1,
                "DYNC_enable_device_v2_cover_v1": 1,
                "DYNC_enable_idfa_v2": 1,
                "DYNC_enable_bes_roiq_cache_calibrate": 1,
                "DYNC_enable_besroiq_only_pricescore": 1,
                "DYNC_besroiq_calibration": 1
                }   
        self.t.feedas.setConfsValue("switches", **switches)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=besroiq_smart_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]."\
                        "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."\
                        "models[model_name=feedbesroihq].adv_response_handler", "besroihq_handler")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1301")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0")

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":4004, "bid":1000, "ad_type":4, \
                        "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 1, "media_category": 11}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

    def test_ios_q_factor_after_cali(self):
        """ test_ios_q_factor_after_cali """

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_roiq_factor_by_idtype", "1")

        bes_roiq_calibration_dict = BesRoiqCalibrationDict() 
        bes_roiq_calibration_dict.append(**{"cmatch": 713, "key": 4004, 'level': 2, 
                'cn': '0', 'is_bes_cache_adv': '0', 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        self.t.feedas.setReloadFile(BesRoiqCalibrationDict, bes_roiq_calibration_dict)
        bes_roiq_factor_by_idtype_dict = BesRoiqFactorByIdTypeDict() 
        bes_roiq_factor_by_idtype_dict.append(**{"userid": 4004, "has_idfa": 1, 'q_factor': 0.01
                    })
        self.t.feedas.setReloadFile(BesRoiqFactorByIdTypeDict, bes_roiq_factor_by_idtype_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes_roiq_factor_by_idtype, after cali, froiq:[0.201200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adj_search_by_idtype after cali, ret:[1], froiq:[0.002012]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besroiq calibration roiq:[2012], bid:[167]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_roiq_factor_by_idtype_dict seek succ, userid[4004], "\
                  "has_idfa[1], q[0.201200], q_factor[0.010000], cali_q:[0.002012]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_ios_q_factor_skip_cali(self):
        """ test_ios_q_factor_skip_cali """

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_roiq_factor_by_idtype", "1")

        bes_roiq_calibration_dict = BesRoiqCalibrationDict() 
        bes_roiq_calibration_dict.append(**{"cmatch": 7134, "key": 4004, 'level': 2, 
                'cn': '0', 'is_bes_cache_adv': '0', 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        self.t.feedas.setReloadFile(BesRoiqCalibrationDict, bes_roiq_calibration_dict)
        bes_roiq_factor_by_idtype_dict = BesRoiqFactorByIdTypeDict() 
        bes_roiq_factor_by_idtype_dict.append(**{"userid": 4004, "has_idfa": 1, 'q_factor': 0.01
                    })
        self.t.feedas.setReloadFile(BesRoiqFactorByIdTypeDict, bes_roiq_factor_by_idtype_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes_roiq_factor_by_idtype, skip cali"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besroiq ios_q_facotor before roiq:[12000], bid:[1000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besroiq ios_q_facotor roiq:[120], bid:[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_roiq_factor_by_idtype_dict seek succ, userid[4004], has_idfa[1], "\
                 "q[0.012000], q_factor[0.010000], cali_q:[0.000120]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_ios_q_factor_miss(self):
        """ test_ios_q_factor_miss """

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_roiq_factor_by_idtype", "1")

        bes_roiq_calibration_dict = BesRoiqCalibrationDict() 
        bes_roiq_calibration_dict.append(**{"cmatch": 7134, "key": 4004, 'level': 2, 
                'cn': '0', 'is_bes_cache_adv': '0', 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        self.t.feedas.setReloadFile(BesRoiqCalibrationDict, bes_roiq_calibration_dict)
        bes_roiq_factor_by_idtype_dict = BesRoiqFactorByIdTypeDict() 
        bes_roiq_factor_by_idtype_dict.append(**{"userid": 4, "has_idfa": 1, 'q_factor': 0.01
                    })
        self.t.feedas.setReloadFile(BesRoiqFactorByIdTypeDict, bes_roiq_factor_by_idtype_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes_roiq_factor_by_idtype_dict seeking, userid:[4004], has_idfa:[1], q:[0.012000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_roiq_factor_by_idtype_dict seek null"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_roiq_factor_by_idtype_skip_cali, ret:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
