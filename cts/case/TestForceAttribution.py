#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: lilongfei02
@copyright: Baidu Inc
@date: 2023.03.20
"""
from lib.feedasmodule.feedas_import import *
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
from lib.feedasmodule.feedas_feedproxystub import FeedAsFeedProxyStubData

class ForceAttribution(FeedAsCase):
    """
    TestforceAttributio
    """
    OWNER = "lilongfei02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        

        self.general_trans_data = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "os_id", "value": "2"},
                    {"key": "device_id", "value": "device_id_123"},
                    {"key": "device_id_type", "value": "1"},
                    {"key": "oaid_v", "value": "oaid_123"},
                    {"key": "fenrun_1288", "value_list":[
                        {"key": "wi", "value": "1288_wi"},
                        {"key": "fn", "value": "1288_fn"},
                        {"key": "ctk", "value": "1288_ctk"},
                        {"key": "tu", "value": "1288_tu"},
                        {"key": "tm", "value": "1288_tm"},
                        {"key": "acid", "value": "1288_acid"},
                        {"key": "sdk_v", "value": "1288_sdkv"},
                        {"key": "ssp", "value": "1288_ssp"},
                        {"key": "td", "value": "1288_td"},
                        {"key": "ch", "value": "1288_ch"},
                        {"key": "nttp", "value": "1288_nttp"},
                        {"key": "app_sid", "value": "1288_appsid"}
                        ]
                    },
                    {"key": "mt_group", "value": 
                        '[{"mt":"16515","size_group":[{"height":"1920","width":"1080"}]},'
                        '{"mt":"3176","size_group":[{"height":"1920","width":"1080"}]},'
                        '{"mt":"3177","size_group":[{"height":"1920","width":"1080"}]}]'},
                ]
        }

        self.bes_device_id_list = [
            {"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":1, "crypto":1, "source":1, "ori_type":2},# device_id
            {"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2}, # oaid
            {"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},  # imei2
            {"id":"9EE5CDEAA29D10B31F940C434A447B9D", "type":8, "crypto":3, "source":1}, # baidu_id
            {"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}
        ]

        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "flow_type": 1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list": json.dumps(self.bes_device_id_list),
            "general_trans_data": json.dumps(self.general_trans_data),
            "req_print":"wuid:wiaui_1309841333_7833;wosid:2;wosver:windows;wbwsid:800;"\
                    "wpt:2;cuid:1CD739AEA8895AA8D62B5C880C75852D|VGXTOUU26"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
   
            "DYNC_enable_redis": 1,
            "DYNC_add_litesearch_redis_module": 1,
            "DYNC_enable_bes_mget_redis": 1,
            "DYNC_async_bes_cache_write_redis": 1,
            "DYNC_pre_generate_redis_key": 1,
            "DYNC_enable_bes_mget_redis_new": 1,

            "DYNC_enable_force_attribution": 1,
            "DYNC_enable_bes_device_id_info": 1,
            "DYNC_fix_gbk": 1,
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_force_attribution", "yes")


    def testForceAttributionBrand(self):
        """testForceAttribution"""

        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)        
        redisStubData.setStringData("BES_MTJ_BRAND_1CD739AEA8895AA8D62B5C880C75852D|VGXTOUU26", "抖音".decode('gbk'))

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "force_attribution redis",
            "force_attribution_redis, brand:",
            "hierarchy_trigger_signals add item force_attribution_brands"
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testForceAttributionBrandNew(self):
        """testForceAttributionBrandNew"""

        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)        
        redisStubData.setStringData("BES_MTJ_BRAND_NEW_8a1234cc-abcd-efgh-b913-cc33dd77c5d5",\
             "抖音|1704336926_美团|1704336928".decode('gbk'))

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_force_attribution_update", "1")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "force_attribution_time_interval", "1576800000")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "force_attribution_redis, result size:2",
            "hierarchy_trigger_signals add item force_attribution_brands size: [2]"
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testForceAttributionBrandLog(self):
        """testForceAttributionBrandLog"""

        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)        
        redisStubData.setStringData("BES_MTJ_BRAND_NEW_8a1234cc-abcd-efgh-b913-cc33dd77c5d5",\
             "抖音|1704336926_美团|1704336928".decode('gbk'))

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_force_attribution_update", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_force_attribution_log", "1")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "force_attribution_time_interval", "1576800000")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "force_attribution_redis, result size:2",
            "hierarchy_trigger_signals add item force_attribution_brands size: [2]",
            "force attribution log brands"
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


  