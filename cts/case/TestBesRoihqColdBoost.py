#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author:zhangweidong04
@copyright: Baidu Inc
@date: 2021-07-15
"""
from lib.commonlib.asserts import AssertTrue
from lib.commonlib.asserts import AssertFalse
from lib.feedasmodule.feedas_case import FeedAsCase
from lib.feedasmodule.feedas_feedproxystub import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import TransTypeTagDict
from lib.feedasmodule.feedas_import import FeedbesroihqColdboostDict
from lib.feedasmodule.feedas_ls_redisclient import FeedAsLSRedisStubData
class TestBesRoihqColdBoost(FeedAsCase):
    """
    TestBesRoihqColdBoost
    """
    OWNER = "zhangweidong04"
    RESTART = False
    quick = []
    slow = []
    ignorelist = ['ALL'] # TODO: need fix

    def setUp(self):
        """common config"""
        """
        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"app_trade1\",\"value\":\"121\"},"
                "{\"key\":\"app_trade2\",\"value\":\"122\"},"
                "{\"key\":\"site_trade\",\"value\":\"science\"},"
                "{\"key\":\"kaiwu_sdk_version\",\"value\":\"sb_feeds_flow\"},"
                "{\"key\":\"nttp\",\"value\":\"test_nttp\"},"
                "{\"key\":\"dev_tp\",\"value\":\"bes_brand\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"device_id", "value":"idfa_test_123" },'\
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fc_mt_whitelist_new","value_list":['\
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177"}]},' \
                                                 '{"key":"fenrun_1250","value_list":[' \
                                                     '{"key":"wi","value":"1250_wi"},' \
                                                     '{"key":"fn","value":"1250_fn"},' \
                                                     '{"key":"ctk","value":"1250_ctk"},' \
                                                     '{"key":"tu","value":"6141074"},' \
                                                     '{"key":"tm","value":"1250_tm"},' \
                                                     '{"key":"acid","value":"1250_acid"},' \
                                                     '{"key":"sdk_v","value":"1250_sdkv"},' \
                                                     '{"key":"ssp","value":"1250_ssp"},' \
                                                     '{"key":"td","value":"1250_td"},' \
                                                     '{"key":"ch","value":"1250_ch"},' \
                                                     '{"key":"nttp","value":"1250_nttp"},' \
                                                     '{"key":"app_sid","value":"1250_appsid"}]}'\
                                                 ']}'
        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]."\
                        "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        #self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        #        "gid_conf[gid=1].stra_desc[name=smart_bid].plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."\
                                   "models[model_name=feedbesroihq_coldboost].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        confdict = {
                    "DYNC_component_mt": 1,
                    "DYNC_enable_redis": 1,
                    "DYNC_add_litesearch_redis_module": 1,
                    "DYNC_add_bes_field":"1",
                    "DYNC_fix_qimao_cache": 1,
                    "DYNC_monitor_url_add_media_id": "1",
                    "DYNC_notice_add_tu_appsid_fix": "1",
                    "DYNC_enable_repair_video_tag": "1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_fix_forum_feas": "1",
                    "DYNC_bes_smart_bid_fix": "1",
                    "DYNC_bes_media_info": "1",
                    "DYNC_ocpc_first_level_request_feedroiq": "1",
                    "DYNC_add_bes_related_field":"1",
                    "DYNC_enable_skip_cache":"1",
                    "DYNC_add_bes_cache":"1",
                    "DYNC_enable_feedbesroihq_coldboost":"1"
                    }

        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

    def testFeedBesroihqColdBoost(self):
        """
        test  besroihq cold boost
        """
        confdict = { "bes_level":6}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        results = [{"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]},
                   ]
        self.t.new_predictor_stub.setFeedBesRoiHqData(results)

        results = [{"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq_coldboost", "q": 0.05, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqColdboostData(results)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
                {"idea_id":111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 1,
                 "media_category": 11},
                {"idea_id":222, "unit_id":222, "plan_id":22, "user_id":2, "bid":2000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3,
                 "media_category": 22},
                {"idea_id":333, "unit_id":333, "plan_id":33, "user_id":0, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 33},
                 ]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        update = {"cache_adv_list": [{"ideaid": 111,
            "matchtype": 0, "winfoid": 2, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2, "eplayq":10, "mining_type": 22}]}
        redisStubData.setData("bc_idfa_test_123_qimaolist1", update)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """ check help function """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))


        checkDbLogExprLogic("adv[333], user_id[0] insert to advlist_coldboost")()
        checkDbLogExprLogic("predictor_advlists[feedbesroihq_coldboost] found")()
        checkDbLogExprLogic("feedbesroihq_coldboost is on")()
        checkDbLogExprLogic("adv[333], user_id[0], give feedbesroihq_coldboost [50000] to orig_roiq")()
        checkDbLogExprLogic("feedbesroihq_orig value [11000]")()
        checkDbLogExprLogic("feedbesroihq_orig value [12000]")()
        checkDbLogExprLogic("feedbesroihq_orig value [13000]")()
        checkDbLogExprLogic("feedbesroihq_coldboost value [50000]")()
        checkDbLogExprLogic("enable_feedbesroihq_coldboost im_ad_print ideaid[333], bsq_info[0%0%0%13000%50000]")()
        checkDbLogExprLogic("im_ad_print ideaid[333], bsq_info[0%0%0%13000%50000]")()
        checkDbLogExprLogic("enable_feedbesroihq_coldboost im_ad_print ideaid[222], bsq_info[0%0%0%12000%0]")()
        checkDbLogExprLogic("im_ad_print ideaid[222], bsq_info[0%0%0%12000%0]")()

    def testLevelFeedBesroihqColdBoost(self):
        """
        test  besroihq level cold boost
        """
        confdict = {"bes_level":6}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_enable_feedbesroihq_coldboost_level":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        results = [{"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]},
                   ]
        self.t.new_predictor_stub.setFeedBesRoiHqData(results)

        results = [{"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq_coldboost", "q": 0.05, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqColdboostData(results)
        cold_boost_dict = FeedbesroihqColdboostDict()
        cold_boost_dict.append(**{"boost_key":"333", "boost_type":"1"})
#        cold_boost_dict.append(**{"boost_key":"1", "boost_type":"2"})
#        cold_boost_dict.append(**{"boost_key":"2", "boost_type":"2"})
        self.t.feedas.setReloadFile(FeedbesroihqColdboostDict, cold_boost_dict)


        feedbsdata = FeedAsFeedProxyStubData()
        update = [
                {"idea_id":111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 1,
                 "media_category": 11},
                {"idea_id":222, "unit_id":222, "plan_id":22, "user_id":2, "bid":2000, \
                 "ad_type":4, "ad_lib_src":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3,
                 "media_category": 22, "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                                     "deep_trans_type":28, "deep_ocpc_bid":40000}},
                {"idea_id":333, "unit_id":333, "plan_id":33, "user_id":0, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 33},
                 ]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        update = {"cache_adv_list": [{"ideaid": 111,
            "matchtype": 0, "winfoid": 2, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2, "eplayq":10, "mining_type": 22}]}
        redisStubData.setData("bc_idfa_test_123_qimaolist1", update)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """ check help function """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        checkDbLogExprLogic("adv[333], user_id[0] insert to advlist_coldboost")()
        checkDbLogExprLogic("predictor_advlists[feedbesroihq_coldboost] found")()
        checkDbLogExprLogic("feedbesroihq_coldboost is on")()
        checkDbLogExprLogic("adv[333], user_id[0], give feedbesroihq_coldboost [50000] to orig_roiq")()
        checkDbLogExprLogic("feedbesroihq_orig value [11000]")()
        checkDbLogExprLogic("feedbesroihq_orig value [12000]")()
        checkDbLogExprLogic("feedbesroihq_orig value [13000]")()
        checkDbLogExprLogic("feedbesroihq_coldboost value [50000]")()
        checkDbLogExprLogic("enable_feedbesroihq_coldboost im_ad_print ideaid[333], bsq_info[0%0%0%13000%50000]")()
        checkDbLogExprLogic("im_ad_print ideaid[333], bsq_info[0%0%0%13000%50000]")()
        checkDbLogExprLogic("enable_feedbesroihq_coldboost im_ad_print ideaid[222], bsq_info[0%0%0%12000%0]")()
        checkDbLogExprLogic("im_ad_print ideaid[222], bsq_info[0%0%0%12000%0]")()

        results = [{"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq_coldboost", "q": 0.05, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq_coldboost", "q": 0.05, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq_coldboost", "q": 0.05, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqColdboostData(results)
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"tu","value":"tu123"}]}'
        confdict = {"general_trans_data":general_trans_data}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_feedbesroihq_tu_coldboost": "1",
                    "DYNC_enable_bes_rawdeeproiq_model":"1",
                    "DYNC_ocpc_deep_trans_info":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        checkDbLogExprLogic("tu [tu123] hit whitelist, visit feedbesroihq coldboost model")()
        checkDbLogExprLogic("adv[111], user_id[1] insert to advlist_coldboost")()
        checkDbLogExprLogic("adv[111], user_id[1], give feedbesroihq_coldboost [50000] to orig_roiq")()
        checkDbLogExprLogic("adv[222], user_id[2] is hint adv")()
        checkDbLogExprLogic("is_use_bes_rawdeeproiq[1] use BES_RAWDEEPROIQ_MODEL")()

    def testFeedBesroihqCmatchColdBoost(self):
        """
        test  besroihq cmatch cold boost
        """
        confdict = {"bes_level":6}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_enable_feedbesroihq_coldboost_level":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        results = [{"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]},
                   ]
        self.t.new_predictor_stub.setFeedBesRoiHqData(results)

        results = [{"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq_coldboost", "q": 0.05, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqColdboostData(results)
        cold_boost_dict = FeedbesroihqColdboostDict()
        cold_boost_dict.append(**{"boost_key":"333", "boost_type":"1"})
#        cold_boost_dict.append(**{"boost_key":"1", "boost_type":"2"})
#        cold_boost_dict.append(**{"boost_key":"2", "boost_type":"2"})
        self.t.feedas.setReloadFile(FeedbesroihqColdboostDict, cold_boost_dict)


        feedbsdata = FeedAsFeedProxyStubData()
        update = [
                {"idea_id":111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 1,
                 "media_category": 11},
                {"idea_id":222, "unit_id":222, "plan_id":22, "user_id":2, "bid":2000, \
                 "ad_type":4, "ad_lib_src":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3,
                 "media_category": 22, "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                                     "deep_trans_type":28, "deep_ocpc_bid":40000}},
                {"idea_id":333, "unit_id":333, "plan_id":33, "user_id":0, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 33},
                 ]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        update = {"cache_adv_list": [{"ideaid": 111,
            "matchtype": 0, "winfoid": 2, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2, "eplayq":10, "mining_type": 22}]}
        redisStubData.setData("bc_idfa_test_123_qimaolist1", update)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """ check help function """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        checkDbLogExprLogic("adv[333], user_id[0] insert to advlist_coldboost")()
        checkDbLogExprLogic("predictor_advlists[feedbesroihq_coldboost] found")()
        checkDbLogExprLogic("feedbesroihq_coldboost is on")()
        checkDbLogExprLogic("adv[333], user_id[0], give feedbesroihq_coldboost [50000] to orig_roiq")()
        checkDbLogExprLogic("feedbesroihq_orig value [11000]")()
        checkDbLogExprLogic("feedbesroihq_orig value [12000]")()
        checkDbLogExprLogic("feedbesroihq_orig value [13000]")()
        checkDbLogExprLogic("feedbesroihq_coldboost value [50000]")()
        checkDbLogExprLogic("enable_feedbesroihq_coldboost im_ad_print ideaid[333], bsq_info[0%0%0%13000%50000]")()
        checkDbLogExprLogic("im_ad_print ideaid[333], bsq_info[0%0%0%13000%50000]")()
        checkDbLogExprLogic("enable_feedbesroihq_coldboost im_ad_print ideaid[222], bsq_info[0%0%0%12000%0]")()
        checkDbLogExprLogic("im_ad_print ideaid[222], bsq_info[0%0%0%12000%0]")()

        results = [{"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq_coldboost", "q": 0.05, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq_coldboost", "q": 0.05, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq_coldboost", "q": 0.05, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqColdboostData(results)
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"tu","value":"tu12"}]}'
        confdict = {"general_trans_data":general_trans_data}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_feedbesroihq_tu_coldboost": "1",
                    "DYNC_feedbesroihq_cmatch_coldboost":"1",
                    "DYNC_enable_bes_rawdeeproiq_model":"1",
                    "DYNC_ocpc_deep_trans_info":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        checkDbLogExprLogic("cmatch [672] hit whitelist, visit feedbesroihq coldboost model")()
        checkDbLogExprLogic("adv[111], user_id[1] insert to advlist_coldboost")()
        checkDbLogExprLogic("adv[111], user_id[1], give feedbesroihq_coldboost [50000] to orig_roiq")()
