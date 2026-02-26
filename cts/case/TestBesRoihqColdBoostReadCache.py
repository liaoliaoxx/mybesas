#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhangweidong04
@copyright: Baidu Inc
@date: 2021.06.16
"""
#from lib.feedasmodule.feedas_import import *
from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsLSRedisStubData, AssertTrue
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
import time


class TestBesRoihqReadCache(FeedAsCase):
    """
    bes roihq 
    """

    OWNER = "zhangweidong04"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ common conf """
        pass

    def testReadCache(self):
        """ test read cache"""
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
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_bes_ctrq_cache_calibrate": 0,
                "DYNC_enable_feedbesroihq_coldboost":1,
                "DYNC_fix_feedbesroihq_coldboost_skip_cache":1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" + \
            "set_status_before_predictor].alive", 1)          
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        update = {"cache_adv_list": [{"ideaid": 1,
            "matchtype": 0, "winfoid": 2, "bucket": 1, 
            "orig_ctrq": 100, "orig_roiq": 2, "eplayq":10, "mining_type": 22}]}
        redisStubData.setData("bc_idfa_test_123_qimaolist1", update)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":0, "unit_id": 11, "idea_id": 1, "ad_lib_src": 1, "q_value":111},
                  {"user_id":2, "unit_id": 22, "idea_id": 2, "ad_lib_src": 2, "q_value":222},
                  {"user_id":3, "unit_id": 33, "idea_id": 3, "ad_lib_src": 3, "q_value":333}]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "adv[1], user_id[0] skip roiq cache" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 

    def testEnableFeedbesroihqColdboostCache(self):
        """ test read cache"""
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
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_bes_ctrq_cache_calibrate": 0,
                "DYNC_enable_feedbesroihq_coldboost":1,
                "DYNC_fix_feedbesroihq_coldboost_skip_cache":1,
                "DYNC_enable_feedbesroihq_coldboost_read_cache":1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" + \
            "set_status_before_predictor].alive", 1)          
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        update = {"cache_adv_list": [{"ideaid": 1,
            "matchtype": 0, "winfoid": 2, "bucket": 1, 
            "orig_ctrq": 100, "orig_roiq": 2, "eplayq":10, "mining_type": 22}]}
        redisStubData.setData("bc_idfa_test_123_qimaolist1", update)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":0, "unit_id": 11, "idea_id": 1, "ad_lib_src": 1, "q_value":111},
                  {"user_id":2, "unit_id": 22, "idea_id": 2, "ad_lib_src": 2, "q_value":222},
                  {"user_id":3, "unit_id": 33, "idea_id": 3, "ad_lib_src": 3, "q_value":333}]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "adv[1], user_id[0] not skip cache adv" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
