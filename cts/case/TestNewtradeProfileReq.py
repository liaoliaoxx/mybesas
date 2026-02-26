#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: songzihui
@copyright: Baidu Inc
@date: 2024.02.26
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
                    {"key": "app_sid", "value": "efc88c521"},
                    {"key": "userid", "value": "41144476"},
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
            }
        self.t.feedas.setConfsValue("switches", **confdict)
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


    def test_profile_0(self):
        """test_profile"""

        confdict = {
            "DYNC_enable_bes_wz_media_userid_label_log": 1,
            "DYNC_enable_new_trade_profile_v1":"1"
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
        dict2.append(**{"appsid": "hahaha", "trade1":"123", "trade2":"323", "if_wangzhuan":1})
        self.t.feedas.setReloadFile(AppsidProperty, dict2)

        dict3 = BesNewtradeAppsidProfileDict()
        dict3.append(**{"appsid": "1288_appsid", "tu": "1288_tu", "appsid_matrix": "小迈",
                "appsid_trade_1st": "工具", "appsid_trade_2nd": "计步", 
                "tu_crowd_tag": "新", "tu_crowd_channel": "快手"})
        self.t.feedas.setReloadFile(BesNewtradeAppsidProfileDict, dict3)

        dict4 = BesNewtradeUseridProfileDict()
        dict4.append(**{"new_trade_userid": "100001", "point": "百万医疗", "entity": "金融", "is_new_trade": 1})
        dict4.append(**{"new_trade_userid": "100002", "point": "百万医疗", "entity": "金融", "is_new_trade": 1})
        dict4.append(**{"new_trade_userid": "100003", "point": "百万医疗", "entity": "金融", "is_new_trade": 1})
        self.t.feedas.setReloadFile(BesNewtradeUseridProfileDict, dict4)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "appsid[1288_appsid] tu[1288_tu] matrix[小迈] trade_1st[工具] trade_2nd[计步] crowd_tag[新] crowd_channel[快手]",
            "userid[100001] point[百万医疗] entity[金融] is_new_trade[1]",
            "adv userid[100002] set new_trade_userid_profile_asplog: [百万医疗||金融||1]",
            "newtrade_appsid_label_profile set asplog: [小迈||工具||计步||新||快手]"
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        


    def test_profile_predictor(self):
        """test_profile"""
        

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)

        confdict = {
            "DYNC_enable_bes_wz_media_userid_label_log": 1,
            "DYNC_enable_new_trade_profile_v1":"1",
            "DYNC_enable_bes_newtrade_feature":"1",
            "DYNC_enable_feedbesroihq": "1"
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
        dict2.append(**{"appsid": "hahaha", "trade1":"123", "trade2":"323", "if_wangzhuan":1})
        self.t.feedas.setReloadFile(AppsidProperty, dict2)

        dict3 = BesNewtradeAppsidProfileDict()
        dict3.append(**{"appsid": "1288_appsid", "tu": "1288_tu", "appsid_matrix": "小迈",
                "appsid_trade_1st": "工具", "appsid_trade_2nd": "计步", 
                "tu_crowd_tag": "新", "tu_crowd_channel": "快手"})
        self.t.feedas.setReloadFile(BesNewtradeAppsidProfileDict, dict3)

        dict4 = BesNewtradeUseridProfileDict()
        dict4.append(**{"new_trade_userid": "100001", "point": "百万医疗", "entity": "金融", "is_new_trade": 1})
        dict4.append(**{"new_trade_userid": "100002", "point": "百万医疗", "entity": "金融", "is_new_trade": 1})
        dict4.append(**{"new_trade_userid": "100003", "point": "百万医疗", "entity": "金融", "is_new_trade": 1})
        self.t.feedas.setReloadFile(BesNewtradeUseridProfileDict, dict4)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "appsid[1288_appsid] tu[1288_tu] matrix[小迈] trade_1st[工具] trade_2nd[计步] crowd_tag[新] crowd_channel[快手]",
            "userid[100001] point[百万医疗] entity[金融] is_new_trade[1]",
            "adv userid[100002] set new_trade_userid_profile_asplog: [百万医疗||金融||1]",
            "newtrade_appsid_label_profile set asplog: [小迈||工具||计步||新||快手]"
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        
        exp_str = "get_new_trade_point: [百万医疗]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_new_trade_entity: [金融]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "get_is_new_trade: [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "get_appsid_matrix [小迈]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "get_appsid_trade_1st [工具]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "get_appsid_trade_2nd [计步]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 

    






