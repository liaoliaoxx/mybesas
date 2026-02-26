#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: guosijie
@copyright: Baidu Inc
@date: 2021.10
"""
from lib.feedasmodule.feedas_import import *
import time
from control.globals import Global
from lib.commonlib.asserts import AssertTrue
from lib.commonlib.asserts import AssertFalse
from frame.lib.commonlib.timer import Timer
from lib.feedasmodule.feedas_module import FeedAsModule
from lib.feedasmodule.feedas_case import FeedAsCase
from lib.feedasmodule.feedas_feedproxystub import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
from lib.feedasmodule.reloadfile.top_query_dict import top_query_dict
from lib.feedasmodule.reloadfile.wise_query_cpm_trade_dict import hot_query_dict


class TestApknameFlt(FeedAsCase):
    """
    TestApknameFlt
    """
    OWNER = "guosijie"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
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
                             '{"key":"tu","value":"b796c8553e384053925d43ee1e3f23ac"},' \
                             '{"key":"app_sid","value":"ffb03d14"}]}'\
                                           ']}'
        confdict = {
            "src_num":1, 
            "src_id_0":1251,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
            cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def test_apk_name_rev(self):
        """test_apk_name_rev """
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_apk_name_pv_filter", "1")
        
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 111, "user_id": 111, "bid": 100, "apk_name": "com.jiubang.bookv4"}]


        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "proxy trans apk_name to as, apk_name[com.jiubang.bookv4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def test_apk_name_filter(self):
        """test_apk_name_filter """
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_apk_name_pv_filter", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_notice_add_tu_appsid_fix", "1")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1251)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "src_id_conf[src_id=1251].stra_desc[name=dedup].plugin_desc" \
                "[plugin_name=apk_name_dedup_filter].alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1251].stra_desc[name=dedup].plugin_desc" \
                "[plugin_name=apk_name_dedup_filter].plugin_params.apk_name_dedup_appsid", "ffb03d14")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "src_id_conf[src_id=1251].stra_desc[name=dedup].plugin_desc" \
                "[plugin_name=apk_name_dedup_filter].plugin_params.apk_name_dedup_tu", 
                "b796c8553e384053925d43ee1e3f23ac")
        confdict = {"DYNC_feedproxy_switch":"1", 
	                "DYNC_add_new_download_url":"1",
                    "DYNC_enable_uas":"1"}

        self.t.feedas.setConfsValue("switches", **confdict)
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 111, "user_id": 111, "bid": 100, "apk_name": "com.jiubang.bookv4"},
                  {"idea_id": 222, "user_id": 222, "bid": 100, "apk_name": "com.jiubang.bookv4"},
                  {"idea_id": 333, "user_id": 333, "bid": 100, "apk_name": "com.jiubang.bookv4"},
                  {"idea_id": 444, "user_id": 444, "bid": 100, "apk_name": "com.jiubang.bookv4"}]


        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        feedproxydata = FeedAsFeedProxyStubData()
        #feedproxydata.setAd(len(update), update)
        #self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "apk_name_dedup for appsid[ffb03d14], tu[b796c8553e384053925d43ee1e3f23ac]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "apk_name_dedup filter adv, apk_name[com.jiubang.bookv4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
