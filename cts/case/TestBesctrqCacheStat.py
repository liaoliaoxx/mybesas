#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhangweidong04
@copyright: Baidu Inc
@date: 2022-04-14
"""
from lib.feedasmodule.feedas_import import *

class TestLiteSearchRedisCase(FeedAsCase):
    """
    test redis
    """
    OWNER = "zhangweidong04"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置

    

    def testBesRedisDelCacheTuMappingHitTuLevel(self):
        """ test cache"""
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
                                                     '{"key":"tu","value":"6522271"},' \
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
                "DYNC_add_tu_rta_whitelist": 1,
                "DYNC_feedproxy_switch": 0,
                "DYNC_component_mt": 1,
                "DYNC_add_rm_bad_key": 1,
                "DYNC_bes_random_truncate": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_cache_tu_assemble": 1,
                "DYNC_enable_bes_mget_redis": 1,
                "DYNC_async_bes_cache_write_redis": 1,
                "DYNC_pre_generate_redis_key": 1,
                "DYNC_enable_bes_mget_redis_new": 1,
                "DYNC_disable_cpm_level": 1,
                "DYNC_feed_cache_write_new_redis": 1,
                "DYNC_enable_besctrq_cache_stat": 1
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        bes_tu_to_min_cpm_dict = BesTuToMinCpmDict()
        bes_tu_to_min_cpm_dict.append(**{"tu": "6522271", "min_cpm":"0"})
        self.t.feedas.setReloadFile(BesTuToMinCpmDict, bes_tu_to_min_cpm_dict)
        tuMappingLevelDictNew = TuMappingLevelDictNew()
        tuMappingLevelDictNew.append(**{"tu": "6522271", "group_tu":"6522271,6141074", "group_ratio":"1.0,1.0"})
        self.t.feedas.setReloadFile(TuMappingLevelDictNew, tuMappingLevelDictNew)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        confdict = {
            "src_num":1,
            "src_id_0":1250,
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
        self.t.feedas.InsertConfByCfmod("strategy_plugin",
            "[src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name="
                    "default_show_control].plugin_params]", '')
        self.t.feedas.InsertConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name="
                    "default_show_control].plugin_params.random_truncate_coefficient", 2.0)
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        update = {"cache_adv_list": [{"ideaid": 1,
            "matchtype": 0, "winfoid": 2, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2}]}
        redisStubData.setData("idfa_test_123_6141074_6522271", update)
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1, "bid":4200, "ad_type":188, "plan_id": 1, "unit_id": 1, "mining_type": 60},
                {"idea_id":222, "bid":900, "ad_type":188, "plan_id": 2, "unit_id": 2, "mining_type": 60},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 3, "unit_id": 3, "mining_type": 60},
                {"idea_id":444, "bid":900, "ad_type":188, "plan_id": 4, "unit_id": 4, "mining_type": 60},
                {"idea_id":555, "bid":900, "ad_type":188, "plan_id": 5, "unit_id": 5, "mining_type": 60},
                {"idea_id":666, "bid":900, "ad_type":188, "plan_id": 6, "unit_id": 6, "mining_type": 60},
                {"idea_id":777, "bid":900, "ad_type":188, "plan_id": 7, "unit_id": 7, "mining_type": 60},
                {"idea_id":888, "bid":900, "ad_type":188, "plan_id": 8, "unit_id": 8, "mining_type": 60},
                {"idea_id":999, "bid":900, "ad_type":188, "plan_id": 9, "unit_id": 9, "mining_type": 60},
                {"idea_id":1000, "bid":900, "ad_type":188, "plan_id": 10, "unit_id": 10, "mining_type": 60},
                {"idea_id":231, "bid":900, "ad_type":188, "plan_id": 11, "unit_id": 11, "mining_type": 60},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 12, "unit_id": 11, "mining_type": 60}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "besctrq_cache_stat_key hit_tu_level value[idfa_test_123_6522271_6141074_besctrq_cache_stat]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set besctrq_cache_stat[1] to asp log"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add redis command del idfa_test_123_6522271_6141074_besctrq_cache_stat"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besctrq_cache_stat succeed to remove redis, key[idfa_test_123_6522271_6141074_besctrq_cache_stat]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testBesRedisDelCacheTuMapping(self):
        """ test cache"""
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
                                                     '{"key":"tu","value":"6522271"},' \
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
                "DYNC_add_tu_rta_whitelist": 1,
                "DYNC_feedproxy_switch": 0,
                "DYNC_component_mt": 1,
                "DYNC_add_rm_bad_key": 1,
                "DYNC_bes_random_truncate": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_cache_tu_assemble": 1,
                "DYNC_enable_bes_mget_redis": 1,
                "DYNC_async_bes_cache_write_redis": 1,
                "DYNC_pre_generate_redis_key": 1,
                "DYNC_enable_bes_mget_redis_new": 1,
                "DYNC_disable_cpm_level": 1,
                "DYNC_feed_cache_write_new_redis": 1,
                "DYNC_enable_besctrq_cache_stat": 1
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        bes_tu_to_min_cpm_dict = BesTuToMinCpmDict()
        bes_tu_to_min_cpm_dict.append(**{"tu": "6522271", "min_cpm":"0"})
        self.t.feedas.setReloadFile(BesTuToMinCpmDict, bes_tu_to_min_cpm_dict)
        tuMappingLevelDictNew = TuMappingLevelDictNew()
        tuMappingLevelDictNew.append(**{"tu": "6522270", "group_tu":"6522270,6141074", "group_ratio":"1.0,1.0"})
        self.t.feedas.setReloadFile(TuMappingLevelDictNew, tuMappingLevelDictNew)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        confdict = {
            "src_num":1,
            "src_id_0":1250,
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
        self.t.feedas.InsertConfByCfmod("strategy_plugin",
            "[src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name="
                    "default_show_control].plugin_params]", '')
        self.t.feedas.InsertConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name="
                    "default_show_control].plugin_params.random_truncate_coefficient", 2.0)
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        update = {"cache_adv_list": [{"ideaid": 1,
            "matchtype": 0, "winfoid": 2, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2}]}
        redisStubData.setData("idfa_test_123_6522271", update)
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1, "bid":4200, "ad_type":188, "plan_id": 1, "unit_id": 1, "mining_type": 60},
                {"idea_id":222, "bid":900, "ad_type":188, "plan_id": 2, "unit_id": 2, "mining_type": 60},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 3, "unit_id": 3, "mining_type": 60},
                {"idea_id":444, "bid":900, "ad_type":188, "plan_id": 4, "unit_id": 4, "mining_type": 60},
                {"idea_id":555, "bid":900, "ad_type":188, "plan_id": 5, "unit_id": 5, "mining_type": 60},
                {"idea_id":666, "bid":900, "ad_type":188, "plan_id": 6, "unit_id": 6, "mining_type": 60},
                {"idea_id":777, "bid":900, "ad_type":188, "plan_id": 7, "unit_id": 7, "mining_type": 60},
                {"idea_id":888, "bid":900, "ad_type":188, "plan_id": 8, "unit_id": 8, "mining_type": 60},
                {"idea_id":999, "bid":900, "ad_type":188, "plan_id": 9, "unit_id": 9, "mining_type": 60},
                {"idea_id":1000, "bid":900, "ad_type":188, "plan_id": 10, "unit_id": 10, "mining_type": 60},
                {"idea_id":231, "bid":900, "ad_type":188, "plan_id": 11, "unit_id": 11, "mining_type": 60},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 12, "unit_id": 11, "mining_type": 60}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "besctrq_cache_stat_key not hit_tu_level value[idfa_test_123_6522271_besctrq_cache_stat]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ("parse besctrq_cache_stat redis response success, "
                   "redis_key[idfa_test_123_6522271_besctrq_cache_stat] value[1]"
                  )
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set besctrq_cache_stat[1] to asp log"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add redis command del idfa_test_123_6522271_besctrq_cache_stat"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besctrq_cache_stat succeed to remove redis, key[idfa_test_123_6522271_besctrq_cache_stat]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testRedisReadCacheTuMappingHitTuLevel(self):
        """ test read tu mapping new"""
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
                                                     '{"key":"tu","value":"6522271"},' \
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
                "DYNC_add_tu_rta_whitelist": 1,
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_add_bes_cache_by_tu": 1,
                "DYNC_enable_cache_multi_product": 0,
                "DYNC_cache_tu_assemble": 1,
                "DYNC_enable_bes_mget_redis": 1,
                "DYNC_async_bes_cache_write_redis": 1,
                "DYNC_pre_generate_redis_key": 1,
                "DYNC_enable_bes_mget_redis_new": 1,
                "DYNC_enable_besctrq_cache_stat": 1
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        tuMappingLevelDictNew = TuMappingLevelDictNew()
        tuMappingLevelDictNew.append(**{"tu": "6522271", "group_tu":"6522271,6141074", "group_ratio":"1.0,1.0"})
        self.t.feedas.setReloadFile(TuMappingLevelDictNew, tuMappingLevelDictNew)
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        update = {"cache_adv_list": [{"ideaid": 1,
            "matchtype": 0, "winfoid": 2, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2}]}
        redisStubData.setData("idfa_test_123_6141074_6522271", update)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "besctrq_cache_stat_key hit_tu_level value[idfa_test_123_6522271_6141074_besctrq_cache_stat]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ("parse besctrq_cache_stat redis response success, "
                   "redis_key[idfa_test_123_6522271_6141074_besctrq_cache_stat] value[1]"
                  )
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set besctrq_cache_stat[1] to asp log"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
   
    def testRedisReadCacheTuMapping(self):
        """ test read tu mapping new"""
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
                                                     '{"key":"tu","value":"6522271"},' \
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
                "DYNC_add_tu_rta_whitelist": 1,
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_add_bes_cache_by_tu": 1,
                "DYNC_enable_cache_multi_product": 0,
                "DYNC_cache_tu_assemble": 1,
                "DYNC_enable_bes_mget_redis": 1,
                "DYNC_async_bes_cache_write_redis": 1,
                "DYNC_pre_generate_redis_key": 1,
                "DYNC_enable_bes_mget_redis_new": 1,
                "DYNC_enable_besctrq_cache_stat": 1
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            ("gid_conf[gid=1].stra_desc[name=data_prepare]."
             "plugin_desc[plugin_name=set_status_before_predictor].alive"), 1)
        tuMappingLevelDictNew = TuMappingLevelDictNew()
        tuMappingLevelDictNew.append(**{"tu": "6522270", "group_tu":"6522270,6141074", "group_ratio":"1.0,1.0"})
        self.t.feedas.setReloadFile(TuMappingLevelDictNew, tuMappingLevelDictNew)
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        update = {"cache_adv_list": [{"ideaid": 1,
            "matchtype": 0, "winfoid": 2, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2}]}
        redisStubData.setData("idfa_test_123_6522271", update)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "besctrq_cache_stat_key not hit_tu_level value[idfa_test_123_6522271_besctrq_cache_stat]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ("parse besctrq_cache_stat redis response success, "
                   "redis_key[idfa_test_123_6522271_besctrq_cache_stat] value[1]"
                  )
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set besctrq_cache_stat[1] to asp log"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
