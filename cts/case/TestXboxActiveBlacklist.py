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

class TestXboxActiveBlacklist(FeedAsCase):
    """
    XboxCenter module
    """
    OWNER = "xujiaheng01"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        self.t.feedas.setGflag("enable_feed_user_xbox_center", "yes")
        self.t.feedas.setGflag("enable_feeduserq")
        self.t.feedas.setGflag("use_user_embedding")
        self.t.feedas.setGflag("bda_test")

        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "flow_type": 1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"409B37FD-0000-AAAA-CCCC-FD42CFAADF72", "type":1, "crypto":1, "source":1, "ori_type":5},' # device_id
                '{"id":"409B37FD-0000-AAAA-CCCC-FD42CFAADF72", "type":5, "crypto":1, "source":2},' # idfa
                '{"id":"409B37FD-3F49-4A7B-AA00-AABBCC00DDEE", "type":6, "crypto":1, "source":2},'  # caid
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"dc_cuid\",\"value\":\"cuid_123\"},"
                "{\"key\":\"os_id\",\"value\":\"1\"},"
                "{\"key\":\"wosid\",\"value\":\"2\"},"
                "{\"key\":\"device_id\",\"value\":\"IDFA_123\"},"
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
                    "wpt:2;cuid:cuid_A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        confdict = {
            "DYNC_ums_srcids":"1",
            "DYNC_add_user_xbox_center": "1",
            "DYNC_add_bes_related_field": "1",

            "DYNC_enable_uas": 1,
            "DYNC_uas_bes_oaid": 1,
            "DYNC_enable_bes_device_id_info": 1,
            "DYNC_enable_device_id_ori_type": 1,

                
            "DYNC_active_blacklist_xbox": 1,
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("global_params", "active_blacklist_table_name", "active-blacklist")
        self.t.feedas.ModifyConfByCfmod("global_params", "active_blacklist_xbox_srcids", "1288,1301,1501")
        self.t.feedas.ModifyConfByCfmod("global_params", "active_blacklist_req_bits", "31")
        self.t.feedas.ModifyConfByCfmod("global_params", "active_blacklist_func_bits", "3")

        self.mapperdata = FeedAsXboxStubData()
        self.xboxInfo = []

        base = 100000
        self.proxy_stub = []
        for i in range(0, 5):
            userid = {"user_id": base + i, "winfo_id": base + i, "idea_id": base + i}
            self.proxy_stub.append(userid)
        self.feedproxydata = FeedAsFeedProxyStubData()
        self.feedproxydata.setAd(len(self.proxy_stub), self.proxy_stub)
        self.t.feedproxystub.setFPData(self.feedproxydata)


        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "active_blacklist_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=active_blacklist_filter].alive", 1) 


    def testActiveBlacklistXbox1(self):
        """testActiveBlacklistXbox"""
    
        base = 100000
        for i in range(0, 2):
            xboxData = {
                "status":"0",
                "result_status":"0",
                "result": {"userids": [base + i]}
            }
            self.xboxInfo.append(xboxData)
        self.mapperdata.setActiveBlacklist_MapperData(len(self.xboxInfo), self.xboxInfo)
        self.t.xboxstub.setMapper(self.mapperdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "start active_blacklist_filter",
            "delete adv[100000] by active_blacklist_filter",
            "delete adv[100001] by active_blacklist_filter",
            "adv[100002] pass active_blacklist_filter",
            "adv[100003] pass active_blacklist_filter",
            "adv[100004] pass active_blacklist_filter",
            "finish active_blacklist_filter",
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

