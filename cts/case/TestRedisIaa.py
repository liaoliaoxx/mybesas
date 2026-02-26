#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: xujiaheng01
@copyright: Baidu Inc
@date: 2023.03.20
"""
from lib.feedasmodule.feedas_import import *
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
from lib.feedasmodule.feedas_feedproxystub import FeedAsFeedProxyStubData
import time
import random

class TestRedisIaa(FeedAsCase):
    """
    TestRedisIaa
    """
    OWNER = "xujiaheng01"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""

        self.general_trans_data = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "os_id", "value": "2"},
                    {"key": "device_id", "value": "device_id_123"},
                    {"key": "device_id_type", "value": "1"},
                    {"key": "oaid_v", "value": "oaid_123"},
                    {"key": "realtime_control_label", "value": "2"},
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

        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "flow_type": 1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data),
            "req_print":"wuid:wiaui_1309841333_7833;wosid:2;wosver:windows;wbwsid:800;"\
                    "wpt:2;cuid:cuid_A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_fix_deviceid_to_imei": 1, #device_id为imei时替换imei
            "DYNC_url_wildcard_oaid": 1, #解析oaid

            "DYNC_add_mt_whitelist_new": 1,
            "DYNC_mt_mulit_size_info": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        confdict = {
            "DYNC_ums_srcids":"1",
            "DYNC_add_user_xbox_center": "1",
            "DYNC_add_bes_related_field": "1",

            "DYNC_enable_uas": 1,
            "DYNC_uas_bes_oaid": 1,
            "DYNC_enable_bes_device_id_info": 1,
            "DYNC_enable_device_id_ori_type": 1,
   
            "DYNC_add_bes_cache": 1,
            "DYNC_enable_redis": 1,
            "DYNC_add_litesearch_redis_module": 1,
            "DYNC_add_bes_cache_by_tu": 1,
            "DYNC_enable_cache_multi_product": 0,
            "DYNC_cache_tu_assemble": 1,
            "DYNC_enable_bes_mget_redis": 1,
            "DYNC_async_bes_cache_write_redis": 1,
            "DYNC_pre_generate_redis_key": 1,
            "DYNC_enable_bes_mget_redis_new": 1,
            "DYNC_move_plugin_to_data_prepare_parallel": 1,

            "DYNC_buy_sell_interact_with_redis": 1,
            "DYNC_winq_support_skip_buy_sell": 1,
            "DYNC_bid_exit_skip_buy_sell": 1,
            
            # "DYNC_buy_sell_redis_v1": 1,

            "DYNC_buy_sell_asp_log_v8": 1,
            }
        self.t.feedas.setConfsValue("switches", **confdict)

        # self.t.feedas.setGflag("qa_feature_diff_test")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)

        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288]"
                                        ".src_params.as_truncate_num", 6)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", \
                1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_new].plugin_params.minbid", 10)


        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "redis_installed_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=redis_installed_filter].alive", 1)


        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=price].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=price]" \
                ".plugin_desc[-1].plugin_name", "async_redis_installed_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=price]" \
                ".plugin_desc[plugin_name=async_redis_installed_filter].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=appsid_crowd_bid_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_winq_extract].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_bid_exit].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_winq_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=appsid_crowd_adcpm_support].alive", 1)

        base = 100000
        self.proxy_stub = []
        for i in range(0, 5):
            userid = {"user_id": base + i, "winfo_id": base + i, "idea_id": base + i, 
                    "ocpc_bid": 1000 + i, "bid": 100 + i}
            self.proxy_stub.append(userid)
        self.feedproxydata = FeedAsFeedProxyStubData()
        self.feedproxydata.setAd(len(self.proxy_stub), self.proxy_stub)
        self.t.feedproxystub.setFPData(self.feedproxydata)

        lst = time.localtime()[:3]
        self.time = "{:0>4}{:0>2}{:0>2}".format(lst[0], lst[1], lst[2])


    def testRedisIaa2(self):
        """testRedisIaa2"""

        confdict = {
            "DYNC_iaa_buy_redis": 1,
            "DYNC_iaa_freq_redis": 1,
            "DYNC_iaa_install_redis": 1,
            "DYNC_buy_sell_redis_fix": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        redisStubData.setIncrData("buy_1288_appsid_device_id_123", 100)
        redisStubData.setIncrData("freq_1288_appsid_" + self.time + "_oaid_123", 200)
        redisStubData.setIncrData("install_xixixi_oaid_123", 100)

        dict0 = BuySellBaseinfo()
        dict0.append(**{"userid": 100002, "appsid":"xixixi"})
        dict0.append(**{"userid": 100004, "appsid":"hahaha"})
        dict0.append(**{"userid": 100000, "appsid":""})
        self.t.feedas.setReloadFile(BuySellBaseinfo, dict0)
        
        dict1 = BuySellRedisInfo()
        dict1.append(**{"appsid":"1288_appsid", "device_id_bits":31, "redis_infos":"[\t1000\t0\t1000\t50\t]"})
        dict1.append(**{"appsid":"xixixi", "device_id_bits":31, "redis_infos":"[\t2000\t0\t2000\t0\t2000\t0\t]"})
        dict1.append(**{"appsid":"hahaha", "device_id_bits":31, "redis_infos":"[\t1000\t0\t1000\t0\t]"})
        self.t.feedas.setReloadFile(BuySellRedisInfo, dict1)

        dict2 = AppsidProperty()
        dict2.append(**{"appsid": "1288_appsid", "trade1":"123", "trade2":"321", "if_wangzhuan":1})
        dict2.append(**{"appsid": "xixixi", "trade1":"123", "trade2":"321", "if_wangzhuan":1})
        self.t.feedas.setReloadFile(AppsidProperty, dict2)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
        # req
        "after seek device_id from AppsidCrowdTag [1]",
        "after seek imei from AppsidCrowdTag [1]",
        "after seek oaid from AppsidCrowdTag [1]",
        "after seek device_id from DirtyDeviceID [1]",
        "after seek imei from DirtyDeviceID [1]",
        "after seek oaid from DirtyDeviceID [1]",
        "check if dirty device_id[0]",
        "check if app_sid[1288_appsid], device_id[device_id_123] hit appsid_crowd_tag_dict, result[0]",
        "buy redis appsid[1288_appsid] device_id_bits[31] key_ttl[1000] value[0]",
        "freq redis appsid[1288_appsid] device_id_bits[31] key_ttl[1000] value[50]",
        "appsid[1288_appsid] trade1[123] trade2[321] if_wangzhuan[1]",
        # data_prepare
        ## preprocess
        "before prepare, crowd_tag[0]",
        "after read buy redis, crowd_tag[1020] epv[100] thr[0]",
        "after read freq redis, crowd_tag[1020] epv[0] thr[50]",
        ## process
        "set adv[100004] appsid[hahaha] in iaa_filter",
        "set adv[100002] appsid[xixixi] in iaa_filter",
        "delete adv[100000] appsid[] for iaa_filter self blacklist",
        # "appsid[xixixi] trade1[123] trade2[321] if_wangzhuan[1]",

        # smart_bid
        "response value[200] compare value[50] crowd_tag[201]",
        "skip appsid_crowd_bid_support",

        # filter
        "install redis appsid[xixixi] device_id_bits[31] key_ttl[2000] value[0]",
        "delete adv[100002] for async_redis_installed_filter",
        # post
        "src_res_num[1]",
        "buy redis appsid[1288_appsid] device_id_bits[31] key_ttl[1000] value[0]",
        "freq redis appsid[1288_appsid] device_id_bits[31] key_ttl[1000] value[50]",
        "buy redis appsid[hahaha] device_id_bits[31] key_ttl[1000] value[0]",
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testRedisIaa3(self):
        """testRedisIaa3"""

        confdict = {
            "DYNC_iaa_buy_redis": 1,
            "DYNC_iaa_freq_redis": 1,
            "DYNC_iaa_install_redis": 1,
            "DYNC_buy_sell_redis_fix": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        redisStubData.setIncrData("buy_1288_appsid_device_id_123", 100)
        redisStubData.setIncrData("freq_1288_appsid_" + self.time + "_oaid_123", 200)
        redisStubData.setIncrData("install_xixixi_oaid_123", 100)

        dict0 = BuySellBaseinfo()
        dict0.append(**{"userid": 100002, "appsid":"xixixi"})
        dict0.append(**{"userid": 100004, "appsid":"xixixi"})
        dict0.append(**{"userid": 100000, "appsid":""})
        self.t.feedas.setReloadFile(BuySellBaseinfo, dict0)
        
        dict1 = BuySellRedisInfo()
        dict1.append(**{"appsid":"1288_appsid", "device_id_bits":31, "redis_infos":"[\t1000\t0\t1000\t50\t]"})
        dict1.append(**{"appsid":"xixixi", "device_id_bits":31, "redis_infos":"[\t2000\t0\t2000\t0\t2000\t0\t]"})
        dict1.append(**{"appsid":"hahaha", "device_id_bits":31, "redis_infos":"[\t1000\t0\t1000\t0\t]"})
        self.t.feedas.setReloadFile(BuySellRedisInfo, dict1)

        dict2 = AppsidProperty()
        dict2.append(**{"appsid": "1288_appsid", "trade1":"123", "trade2":"321", "if_wangzhuan":1})
        dict2.append(**{"appsid": "xixixi", "trade1":"123", "trade2":"321", "if_wangzhuan":1})
        self.t.feedas.setReloadFile(AppsidProperty, dict2)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
        # req
        "after seek device_id from AppsidCrowdTag [1]",
        "after seek imei from AppsidCrowdTag [1]",
        "after seek oaid from AppsidCrowdTag [1]",
        "after seek device_id from DirtyDeviceID [1]",
        "after seek imei from DirtyDeviceID [1]",
        "after seek oaid from DirtyDeviceID [1]",
        "check if dirty device_id[0]",
        "check if app_sid[1288_appsid], device_id[device_id_123] hit appsid_crowd_tag_dict, result[0]",
        "buy redis appsid[1288_appsid] device_id_bits[31] key_ttl[1000] value[0]",
        "freq redis appsid[1288_appsid] device_id_bits[31] key_ttl[1000] value[50]",
        "appsid[1288_appsid] trade1[123] trade2[321] if_wangzhuan[1]",
        # data_prepare
        ## preprocess
        "before prepare, crowd_tag[0]",
        "after read buy redis, crowd_tag[1020] epv[100] thr[0]",
        "after read freq redis, crowd_tag[1020] epv[0] thr[50]",
        ## process
        "set adv[100004] appsid[xixixi] in iaa_filter",
        "set adv[100002] appsid[xixixi] in iaa_filter",
        "delete adv[100000] appsid[] for iaa_filter self blacklist",
        # "appsid[xixixi] trade1[123] trade2[321] if_wangzhuan[1]",

        # smart_bid
        "response value[200] compare value[50] crowd_tag[201]",
        "skip appsid_crowd_bid_support",

        # filter
        "install redis appsid[xixixi] device_id_bits[31] key_ttl[2000] value[0]",
        "length match",
        "before IaaInstallOnRPC result[0]",
        "after IaaInstallOnRPC result[100]",
        "delete adv[100002] for async_redis_installed_filter",
        "delete adv[100004] for async_redis_installed_filter",
        # post
        "src_res_num[1]",
        "buy redis appsid[1288_appsid] device_id_bits[31] key_ttl[1000] value[0]",
        "freq redis appsid[1288_appsid] device_id_bits[31] key_ttl[1000] value[50]",
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testRealtimeRedis1(self):
        """退化成单流的情况 case1"""

        confdict = {
            "DYNC_enable_realtime_redis": 1,
            "DYNC_enable_realtime_control_label": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_realtime_redis")
        self.t.feedas.setGflag("bda_test")
        
        redisStubData = FeedAsRedisStubData(self.mp.m.env_num)
        redis_data = {
            "timestamp": 100004000, "eshow": 20000, "click": 2000, "bid":22222
        }
        redisStubData.saveRealtimeControlData("2_1288_appsid_1288_tu", redis_data)

        self.t.feedas.ModifyConfByCfmod("global_params", "realtime_redis_virtual_time", 100005000)         

        dict0 = RealtimeMtCompDict()
        dict0.append(**{"expid": 2, "appsid": "1288_appsid", "tu": "1288_tu", "target_ctr": 0.5, 
                "local_eshow": 10000, "local_click": 40, "local_timestamp": 100004500, "local_bid": 12345, 
                "default_bid": 4, "return_mode": 1})
        self.t.feedas.setReloadFile(RealtimeMtCompDict, dict0)

        dict0 = RealtimeMtCompParams()
        dict0.append(**{"media": "*", 
                "func_params": "[\t0\t0.6\t50\t0.9\t100\t1.1\t130\t1.2\t200\t2\t]", 
                "weight_params": "[\t0\t1\t0\t50\t0.8\t0.2\t80\t0.6\t0.4"
                        "\t120\t0.6\t0.4\t150\t0.8\t0.2\t200\t1\t0\t]", 
                "ratio_max": 1.5, "ratio_min": 0.5})
        self.t.feedas.setReloadFile(RealtimeMtCompParams, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "case1: time remote[100004000] local[100004500]",
            "check fast data invalid",
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testRealtimeRedis2(self):
        """退化成单流的情况 case2"""

        confdict = {
            "DYNC_enable_realtime_redis": 1,
            "DYNC_enable_realtime_control_label": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_realtime_redis")
        self.t.feedas.setGflag("bda_test")
        
        redisStubData = FeedAsRedisStubData(self.mp.m.env_num)
        redis_data = {
            "timestamp": 100004000, "eshow": 40000, "click": 4000, "bid":22222
        }
        redisStubData.saveRealtimeControlData("2_1288_appsid_1288_tu", redis_data)

        self.t.feedas.ModifyConfByCfmod("global_params", "realtime_redis_virtual_time", 100855000)         

        dict0 = RealtimeMtCompDict()
        dict0.append(**{"expid": 2, "appsid": "1288_appsid", "tu": "1288_tu", "target_ctr": 0.5, 
                "local_eshow": 10000, "local_click": 4000, "local_timestamp": 100003000, "local_bid": 12345, 
                "default_bid": 4, "return_mode": 1})
        self.t.feedas.setReloadFile(RealtimeMtCompDict, dict0)

        dict0 = RealtimeMtCompParams()
        dict0.append(**{"media": "*", 
                "func_params": "[\t0\t0.6\t50\t0.9\t100\t1.1\t130\t1.2\t200\t2\t]", 
                "weight_params": "[\t0\t1\t0\t50\t0.8\t0.2\t80\t0.6\t0.4"
                        "\t120\t0.6\t0.4\t150\t0.8\t0.2\t200\t1\t0\t]", 
                "ratio_max": 1.5, "ratio_min": 0.5})
        self.t.feedas.setReloadFile(RealtimeMtCompParams, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "case2: time remote[100004000] tolerant[1200] cur[100855000]",
            "strategy[102] day bid[0.56] ratio[0.60] -> final_bid[0.33]",
            "final bid: 0.56",
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    
    def testRealtimeRedis3(self):
        """退化成单流的情况 case3"""

        confdict = {
            "DYNC_enable_realtime_redis": 1,
            "DYNC_enable_realtime_control_label": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_realtime_redis")
        self.t.feedas.setGflag("bda_test")
        
        redisStubData = FeedAsRedisStubData(self.mp.m.env_num)
        redis_data = {
            "timestamp": 110004000, "eshow": 20000, "click": 10000, "bid":22222
        }
        redisStubData.saveRealtimeControlData("2_1288_appsid_1288_tu", redis_data)

        self.t.feedas.ModifyConfByCfmod("global_params", "realtime_redis_virtual_time", 110005000)         

        dict0 = RealtimeMtCompDict()
        dict0.append(**{"expid": 2, "appsid": "1288_appsid", "tu": "1288_tu", "target_ctr": 0.5, 
                "local_eshow": 10000, "local_click": 4000, "local_timestamp": 100003000, "local_bid": 12345, 
                "default_bid": 4, "return_mode": 1})
        self.t.feedas.setReloadFile(RealtimeMtCompDict, dict0)

        dict0 = RealtimeMtCompParams()
        dict0.append(**{"media": "*", 
                "func_params": "[\t0\t0.6\t50\t0.9\t100\t1.1\t130\t1.2\t200\t2\t]", 
                "weight_params": "[\t0\t1\t0\t50\t0.8\t0.2\t80\t0.6\t0.4"
                        "\t120\t0.6\t0.4\t150\t0.8\t0.2\t200\t1\t0\t]", 
                "ratio_max": 1.5, "ratio_min": 0.5})
        self.t.feedas.setReloadFile(RealtimeMtCompParams, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "case3: time remote[110004000] local[100003000] tolerant[7200]",
            "strategy[103] day bid[1.11] ratio[1.10] -> final_bid[1.22]",
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testRealtimeRedis4_1(self):
        """正常使用的情况 case4.1"""

        confdict = {
            "DYNC_enable_realtime_redis": 1,
            "DYNC_enable_realtime_control_label": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_realtime_redis")
        self.t.feedas.setGflag("bda_test")
        
        redisStubData = FeedAsRedisStubData(self.mp.m.env_num)
        redis_data = {
            "timestamp": 100801000, "eshow": 20000, "click": 11000, "bid":22222
        }
        redisStubData.saveRealtimeControlData("2_1288_appsid_1288_tu", redis_data)

        self.t.feedas.ModifyConfByCfmod("global_params", "realtime_redis_virtual_time", 100705000)         

        dict0 = RealtimeMtCompDict()
        dict0.append(**{"expid": 2, "appsid": "1288_appsid", "tu": "1288_tu", "target_ctr": 0.5, 
                "local_eshow": 10000, "local_click": 4000, "local_timestamp": 100799000, "local_bid": 12345, 
                "default_bid": 4, "return_mode": 1})
        self.t.feedas.setReloadFile(RealtimeMtCompDict, dict0)

        dict0 = RealtimeMtCompParams()
        dict0.append(**{"media": "*", 
                "func_params": "[\t0\t0.6\t50\t0.9\t100\t1.1\t130\t1.2\t200\t2\t]", 
                "weight_params": "[\t0\t1\t0\t50\t0.8\t0.2\t80\t0.6\t0.4"
                        "\t120\t0.6\t0.4\t150\t0.8\t0.2\t200\t1\t0\t]", 
                "ratio_max": 1.5, "ratio_min": 0.5})
        self.t.feedas.setReloadFile(RealtimeMtCompParams, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "case4.1: time remote[1167] local[1166]",
            "strategy[104] day bid[1.11] ratio[1.10] -> final_bid[1.22]",
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    
    def testRealtimeRedis4_2(self):
        """正常使用的情况 case4.2"""

        confdict = {
            "DYNC_enable_realtime_redis": 1,
            "DYNC_enable_realtime_control_label": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_realtime_redis")
        self.t.feedas.setGflag("bda_test")
        
        redisStubData = FeedAsRedisStubData(self.mp.m.env_num)
        redis_data = {
            "timestamp": 100004000, "eshow": 20000, "click": 11000, "bid":22222
        }
        redisStubData.saveRealtimeControlData("2_1288_appsid_1288_tu", redis_data)

        self.t.feedas.ModifyConfByCfmod("global_params", "realtime_redis_virtual_time", 100005000)         

        dict0 = RealtimeMtCompDict()
        dict0.append(**{"expid": 2, "appsid": "1288_appsid", "tu": "1288_tu", "target_ctr": 0.5, 
                "local_eshow": 10000, "local_click": 22000, "local_timestamp": 100003000, "local_bid": 12345, 
                "default_bid": 4, "return_mode": 1})
        self.t.feedas.setReloadFile(RealtimeMtCompDict, dict0)

        dict0 = RealtimeMtCompParams()
        dict0.append(**{"media": "*", 
                "func_params": "[\t0\t0.6\t50\t0.9\t100\t1.1\t130\t1.2\t200\t2\t]", 
                "weight_params": "[\t0\t1\t0\t50\t0.8\t0.2\t80\t0.6\t0.4"
                        "\t120\t0.6\t0.4\t150\t0.8\t0.2\t200\t1\t0\t]", 
                "ratio_max": 1.5, "ratio_min": 0.5})
        self.t.feedas.setReloadFile(RealtimeMtCompParams, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
           "case4.2: check valid fail",
           "strategy[105] day bid[1.23] ratio[2.00] -> final_bid[2.47]",
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testRealtimeRedis4_3(self):
        """正常使用的情况 case4.3"""

        confdict = {
            "DYNC_enable_realtime_redis": 1,
            "DYNC_enable_realtime_control_label": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_realtime_redis")
        self.t.feedas.setGflag("bda_test")
        
        redisStubData = FeedAsRedisStubData(self.mp.m.env_num)
        redis_data = {
            "timestamp": 100004000, "eshow": 20000, "click": 11000, "bid":22222
        }
        redisStubData.saveRealtimeControlData("2_1288_appsid_1288_tu", redis_data)

        self.t.feedas.ModifyConfByCfmod("global_params", "realtime_redis_virtual_time", 100005000)         

        dict0 = RealtimeMtCompDict()
        dict0.append(**{"expid": 2, "appsid": "1288_appsid", "tu": "1288_tu", "target_ctr": 0.5, 
                "local_eshow": 10000, "local_click": 4000, "local_timestamp": 100003000, "local_bid": 12345, 
                "default_bid": 4, "return_mode": 1})
        self.t.feedas.setReloadFile(RealtimeMtCompDict, dict0)

        dict0 = RealtimeMtCompParams()
        dict0.append(**{"media": "*", 
                "func_params": "[\t0\t0.6\t50\t0.9\t100\t1.1\t130\t1.2\t200\t2\t]", 
                "weight_params": "[\t0\t1\t0\t50\t0.8\t0.2\t80\t0.6\t0.4"
                        "\t120\t0.6\t0.4\t150\t0.8\t0.2\t200\t1\t0\t]", 
                "ratio_max": 1.5, "ratio_min": 0.5})
        self.t.feedas.setReloadFile(RealtimeMtCompParams, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "seek realtime_control_label[2] appsid[1288_appsid] tu[1288_tu] -> hit[1]",
            "set default bid[4]",
            "case4.3: double source strategy",
            "index[0] timestamp[100003000] eshow[10000] click[4000] bid[12345] "
                    "avg_bid[1.23] ctr[0.40] ctr_bias[80]",
            "index[1] timestamp[100004000] eshow[20000] click[11000] bid[22222] "
                    "avg_bid[1.11] ctr[0.55] ctr_bias[110]",
            "index[2] timestamp[0] eshow[10000] click[7000] bid[9877] avg_bid[0.99] "
                    "ctr[0.70] ctr_bias[140]",

            "day bid[1.11] weight[0.60] ratio[1.10] &  hour bid[0.99] weight[0.40] ratio[1.20] -> final_bid[1.21]",
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    
    def testRealtimeRedis4_4(self):
        """正常使用的情况 case4.4"""

        confdict = {
            "DYNC_enable_realtime_redis": 1,
            "DYNC_enable_realtime_control_label": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_realtime_redis")
        self.t.feedas.setGflag("bda_test")
        
        redisStubData = FeedAsRedisStubData(self.mp.m.env_num)
        redis_data = {
            "timestamp": 100004000, "eshow": 20000, "click": 11000, "bid":22222
        }
        redisStubData.saveRealtimeControlData("2_1288_appsid_1288_tu", redis_data)

        self.t.feedas.ModifyConfByCfmod("global_params", "realtime_redis_virtual_time", 100005000)         

        dict0 = RealtimeMtCompDict()
        dict0.append(**{"expid": 2, "appsid": "1288_appsid", "tu": "1288_tu", "target_ctr": 0.5, 
                "local_eshow": 10000, "local_click": 10990, "local_timestamp": 100003000, "local_bid": 12345, 
                "default_bid": 4, "return_mode": 1})
        self.t.feedas.setReloadFile(RealtimeMtCompDict, dict0)

        dict0 = RealtimeMtCompParams()
        dict0.append(**{"media": "*", 
                "func_params": "[\t0\t0.6\t50\t0.9\t100\t1.1\t130\t1.2\t200\t2\t]", 
                "weight_params": "[\t0\t1\t0\t50\t0.8\t0.2\t80\t0.6\t0.4"
                        "\t120\t0.6\t0.4\t150\t0.8\t0.2\t200\t1\t0\t]", 
                "ratio_max": 1.5, "ratio_min": 0.5})
        self.t.feedas.setReloadFile(RealtimeMtCompParams, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "case4.4: invalid delta data, fallback",
            "strategy[106] day bid[1.11] ratio[1.10] -> final_bid[1.22]",
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
