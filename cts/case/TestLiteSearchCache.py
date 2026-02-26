#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: cuilu03
@copyright: Baidu Inc
@date: 2022-04-27
"""
from lib.feedasmodule.feedas_import import *

class TestLiteSearchRedisCase(FeedAsCase):
    """
    test redis
    """
    OWNER = "hewu"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置

    def testBesRedisWriteDeviceBlackList(self):
        """ test write tu mapping new"""
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"device_id", "value":"0000_0000" },'\
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"ua", "value":"2022"},' \
                                                 '{"key":"ip", "value":"0427"},' \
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
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_cache_multi_product": 0,
                "DYNC_cache_tu_assemble": 1,
                "DYNC_enable_bes_mget_redis": 1,
                "DYNC_async_bes_cache_write_redis": 1,
                "DYNC_pre_generate_redis_key": 1,
                "DYNC_enable_bes_mget_redis_new": 1,
                "DYNC_disable_cpm_level": 1,
                "DYNC_check_device_id": 1,
                "DYNC_supply_device_id": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "cache_empty_by_epvq", "1")
        bes_tu_to_min_cpm_dict = BesTuToMinCpmDict()
        bes_tu_to_min_cpm_dict.append(**{"tu": "6522271", "min_cpm":"0"})
        self.t.feedas.setReloadFile(BesTuToMinCpmDict, bes_tu_to_min_cpm_dict)
        device_id_blacklist_dict = DeviceIdBlacklist()
        device_id_blacklist_dict.append(**{"device_id": "0000_0000"})
        self.t.feedas.setReloadFile(DeviceIdBlacklist, device_id_blacklist_dict)
        tuMappingLevelDictNew = TuMappingLevelDictNew()
        tuMappingLevelDictNew.append(**{"tu": "6522271", "group_tu":"6522271,6141074", "group_ratio":"1.0,1.0"})
        self.t.feedas.setReloadFile(TuMappingLevelDictNew, tuMappingLevelDictNew)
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=cache_and_filter_advs].alive", 1)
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
        exp_str = "device_id[0000_0000] in device_id_blacklist_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "redis key in write device_id[f528764d624db129b32c21fbca0cb8d6] tu[6522271_6522271]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "redis key in write device_id[f528764d624db129b32c21fbca0cb8d6] tu[6522271_6141074]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "didn't get any redis adv from all tu"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "redis_key=, write success"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_tu_to_min_cpm_dict loss min cpm info for tu[6141074]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_tu_to_min_cpm_dict->min_cpm[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesRedisDelDeviceBlackList(self):
        """ test cache"""
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"device_id", "value":"0000_0000" },'\
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"ua", "value":"2022"},' \
                                                 '{"key":"ip", "value":"0427"},' \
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
                "DYNC_check_device_id": 1,
                "DYNC_supply_device_id": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "cache_empty_by_epvq", "1")
        bes_tu_to_min_cpm_dict = BesTuToMinCpmDict()
        bes_tu_to_min_cpm_dict.append(**{"tu": "6522271", "min_cpm":"0"})
        self.t.feedas.setReloadFile(BesTuToMinCpmDict, bes_tu_to_min_cpm_dict)
        device_id_blacklist_dict = DeviceIdBlacklist()
        device_id_blacklist_dict.append(**{"device_id": "0000_0000"})
        self.t.feedas.setReloadFile(DeviceIdBlacklist, device_id_blacklist_dict)
        tuMappingLevelDictNew = TuMappingLevelDictNew()
        tuMappingLevelDictNew.append(**{"tu": "6522271", "group_tu":"6522271,6141074", "group_ratio":"1.0,1.0"})
        self.t.feedas.setReloadFile(TuMappingLevelDictNew, tuMappingLevelDictNew)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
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
        redisStubData.setData("f528764d624db129b32c21fbca0cb8d6_6141074_6522271", update)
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
        exp_str = "SET f528764d624db129b32c21fbca0cb8d6_6522271_6522271 for del"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "SET f528764d624db129b32c21fbca0cb8d6_6141074_6522271 for del"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "src_id[1250] in bes_cache_srcids[1378,1301,1250] true"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_level[0] in allow_bes_levels[0,1,2,3,4,5,6] true"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse redis result success, redis_key[f528764d624db129b32c21fbca0cb8d6_6141074_6522271]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesRedisWriteCacheEmpty(self):
        """ test write empty"""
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
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_cache_multi_product": 0,
                "DYNC_cache_tu_assemble": 1,
                "DYNC_enable_bes_mget_redis": 1,
                "DYNC_async_bes_cache_write_redis": 1,
                "DYNC_pre_generate_redis_key": 1,
                "DYNC_enable_bes_mget_redis_new": 1,
                "DYNC_disable_cpm_level": 1,
                "DYNC_cache_empty_adv_list": 1,
                "DYNC_add_epvq_ratio": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "cache_empty_by_epvq", "1")
        bes_tu_to_min_cpm_dict = BesTuToMinCpmDict()
        bes_tu_to_min_cpm_dict.append(**{"tu": "6522271", "min_cpm":"0"})
        self.t.feedas.setReloadFile(BesTuToMinCpmDict, bes_tu_to_min_cpm_dict)
        tuMappingLevelDictNew = TuMappingLevelDictNew()
        tuMappingLevelDictNew.append(**{"tu": "6522271", "group_tu":"6522271,6141074", "group_ratio":"1.0,1.0"})
        self.t.feedas.setReloadFile(TuMappingLevelDictNew, tuMappingLevelDictNew)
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=cache_and_filter_advs].alive", 1)
        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.deleteAllAd()
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "redis key in write device_id[idfa_test_123] tu[6522271_6522271]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "redis key in write device_id[idfa_test_123] tu[6522271_6141074]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "didn't get any redis adv from all tu"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "redis_key=, write success"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_tu_to_min_cpm_dict loss min cpm info for tu[6141074]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_tu_to_min_cpm_dict->min_cpm[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set empty cache key ttl:1200"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "key_ttl for this epvq_level is 1440"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesRedisReadCacheEmpty(self):
        """ test read cache empty"""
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
                "DYNC_cache_empty_adv_list": 1,
                "DYNC_disable_remove_empty_cache": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "cache_empty_by_epvq", "1")
        bes_tu_to_min_cpm_dict = BesTuToMinCpmDict()
        bes_tu_to_min_cpm_dict.append(**{"tu": "6522271", "min_cpm":"0"})
        self.t.feedas.setReloadFile(BesTuToMinCpmDict, bes_tu_to_min_cpm_dict)
        tuMappingLevelDictNew = TuMappingLevelDictNew()
        tuMappingLevelDictNew.append(**{"tu": "6522271", "group_tu":"6522271,6141074", "group_ratio":"1.0,1.0"})
        self.t.feedas.setReloadFile(TuMappingLevelDictNew, tuMappingLevelDictNew)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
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
        update = {"cache_type": 1, "cache_flag": 2}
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
        exp_str = "should not rm empty cache"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv_size=0 from redis"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "src_id[1250] in bes_cache_srcids[1378,1301,1250] true"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_level[0] in allow_bes_levels[0,1,2,3,4,5,6] true"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse redis result success, redis_key[idfa_test_123_6141074_6522271]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "default adv size[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesRedisWriteCacheEmptyTtl(self):
        """ test write empty"""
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
                                                     '{"key":"app_sid","value":"1250_appsid_1"}]}'\
                                                 ']}'
        confdict = {
                "DYNC_add_tu_rta_whitelist": 1,
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_cache_multi_product": 0,
                "DYNC_cache_tu_assemble": 1,
                "DYNC_enable_bes_mget_redis": 1,
                "DYNC_async_bes_cache_write_redis": 1,
                "DYNC_pre_generate_redis_key": 1,
                "DYNC_enable_bes_mget_redis_new": 1,
                "DYNC_disable_cpm_level": 1,
                "DYNC_cache_empty_adv_list": 1,
                "DYNC_disable_zero_ttl":1,
                "DYNC_use_tu_ttl_dict":1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "cache_empty_by_epvq", "1")
        bes_tu_to_min_cpm_dict = BesTuToMinCpmDict()
        bes_tu_to_min_cpm_dict.append(**{"tu": "6522271", "min_cpm":"0"})
        self.t.feedas.setReloadFile(BesTuToMinCpmDict, bes_tu_to_min_cpm_dict)
        tu_key_ttl_list = TuKeyTtlList()
        tu_key_ttl_list.append(**{"tu": "6522271", "key_ttl":900, "empty_ttl":0})
        self.t.feedas.setReloadFile(TuKeyTtlList, tu_key_ttl_list)
        tuMappingLevelDictNew = TuMappingLevelDictNew()
        tuMappingLevelDictNew.append(**{"tu": "6522271", "group_tu":"6522271,6141074", "group_ratio":"1.0,1.0"})
        self.t.feedas.setReloadFile(TuMappingLevelDictNew, tuMappingLevelDictNew)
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=cache_and_filter_advs].alive", 1)
        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.deleteAllAd()
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "don't cache because ttl is 0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set empty cache key ttl:0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesRedisWriteCacheEmptyBlack(self):
        """ test write empty"""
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
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_cache_multi_product": 0,
                "DYNC_cache_tu_assemble": 1,
                "DYNC_enable_bes_mget_redis": 1,
                "DYNC_async_bes_cache_write_redis": 1,
                "DYNC_pre_generate_redis_key": 1,
                "DYNC_enable_bes_mget_redis_new": 1,
                "DYNC_disable_cpm_level": 1,
                "DYNC_cache_empty_adv_list": 1,
                "DYNC_use_empty_cache_tu_blacklist":1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "cache_empty_by_epvq", "1")
        bes_tu_to_min_cpm_dict = BesTuToMinCpmDict()
        bes_tu_to_min_cpm_dict.append(**{"tu": "6522271", "min_cpm":"0"})
        self.t.feedas.setReloadFile(BesTuToMinCpmDict, bes_tu_to_min_cpm_dict)
        empty_cache_tu_black_list = EmptyCacheTuBlacklist()
        empty_cache_tu_black_list.append(**{"tu": "6522271"})
        self.t.feedas.setReloadFile(EmptyCacheTuBlacklist, empty_cache_tu_black_list)
        tuMappingLevelDictNew = TuMappingLevelDictNew()
        tuMappingLevelDictNew.append(**{"tu": "6522271", "group_tu":"6522271,6141074", "group_ratio":"1.0,1.0"})
        self.t.feedas.setReloadFile(TuMappingLevelDictNew, tuMappingLevelDictNew)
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=cache_and_filter_advs].alive", 1)
        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.deleteAllAd()
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "redis key in write device_id[idfa_test_123] tu[6522271_6522271]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "redis key in write device_id[idfa_test_123] tu[6522271_6141074]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "didn't get any redis adv from all tu"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "redis_key=, write success"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_tu_to_min_cpm_dict loss min cpm info for tu[6141074]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_tu_to_min_cpm_dict->min_cpm[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set empty cache key ttl:1200"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu[6522271] in enpty_cache_tu_blacklist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesRedisReadCacheEmptyBlack(self):
        """ test read cache empty"""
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
                "DYNC_cache_empty_adv_list": 1,
                "DYNC_use_empty_cache_tu_blacklist":1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "cache_empty_by_epvq", "1")
        bes_tu_to_min_cpm_dict = BesTuToMinCpmDict()
        bes_tu_to_min_cpm_dict.append(**{"tu": "6522271", "min_cpm":"0"})
        self.t.feedas.setReloadFile(BesTuToMinCpmDict, bes_tu_to_min_cpm_dict)
        empty_cache_tu_black_list = EmptyCacheTuBlacklist()
        empty_cache_tu_black_list.append(**{"tu": "6522271"})
        self.t.feedas.setReloadFile(EmptyCacheTuBlacklist, empty_cache_tu_black_list)
        tuMappingLevelDictNew = TuMappingLevelDictNew()
        tuMappingLevelDictNew.append(**{"tu": "6522271", "group_tu":"6522271,6141074", "group_ratio":"1.0,1.0"})
        self.t.feedas.setReloadFile(TuMappingLevelDictNew, tuMappingLevelDictNew)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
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
        update = {"cache_type": 1, "cache_flag": 2}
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
        exp_str = "should not rm empty cache"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv_size=0 from redis"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "src_id[1250] in bes_cache_srcids[1378,1301,1250] true"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_level[0] in allow_bes_levels[0,1,2,3,4,5,6] true"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse redis result success, redis_key[idfa_test_123_6141074_6522271]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "default adv size[0]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu[6522271] in enpty_cache_tu_blacklist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testRedisReadCacheFromAfd(self):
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
                "DYNC_enable_cache_from_afd": 1,
                "DYNC_cache_empty_adv_list": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "cache_empty_by_epvq", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        cache_package = '[{"req_succ":1, "multi_tu":0}]'
        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "cache_package":cache_package,
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "req cache[1] from afd-bes"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "generate mget redis key new success"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "generate mget redis key new success"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get cache res from afd-bes, don't req redis"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "redis key device_id[idfa_test_123] tu[6522271]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
