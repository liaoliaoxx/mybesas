#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: gaoyuan28
@copyright: Baidu Inc
@date: 2022-08-29
"""
from lib.feedasmodule.feedas_import import *

class TestCacheAware(FeedAsCase):
    """
    test redis
    """
    OWNER = "gaoyuan28"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ common conf """
        pass
    
    def testBesCacheAware(self):
        """ test bes cache aware"""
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
                "DYNC_enable_besctrq_cache_stat": 1,
                "DYNC_enable_bes_ctrq_cache_aware": 1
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
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1251].product_type", "5")
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            ("gid_conf[gid=1].stra_desc[name=data_prepare]."
             "plugin_desc[plugin_name=set_status_before_predictor].alive"), 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=process_xbox_before_predictor].alive", 1) 
        tuMappingLevelDictNew = TuMappingLevelDictNew()
        tuMappingLevelDictNew.append(**{"tu": "6522270", "group_tu":"6522270,6141074", "group_ratio":"1.0,1.0"})
        self.t.feedas.setReloadFile(TuMappingLevelDictNew, tuMappingLevelDictNew)
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        update = {"cache_adv_list": [{"ideaid": 1,
            "matchtype": 0, "winfoid": 2, "bucket": 1, "orig_ctrq": 150000, "orig_roiq": 2}]}
        redisStubData.setData("idfa_test_123_6522271", update)

        bes_cache_aware_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
        ]
        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesCacheAwareXbox_MapperData(len(bes_cache_aware_xbox_data), bes_cache_aware_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str =  "add slot cache_depth slotid is [1540], feasign is [4901776300124436074]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add slot unitid_cachedepth slotid is [1541], feasign is [10637106499284036735]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1], cache_aware_weight_sum_pair[1.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before cache_aware adv[1] ctrq[150000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after cache_aware adv[1] ctrq[324185]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
