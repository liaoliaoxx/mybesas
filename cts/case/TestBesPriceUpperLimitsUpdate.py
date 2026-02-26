#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: youtao
@copyright: Baidu Inc
@date: 2018.11.21
"""
from lib.feedasmodule.feedas_import import *
import time

FTYPE_FOR_ALL = 65535

class TestBesPriceUpperLimitsUpdateCase(FeedAsCase):
    """
    limit price between minbid and ori_bid 
    """

    OWNER = "youtao"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
         
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
       
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", "1288")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1]."\
                                        "stra_desc[name=prepare]."\
                                        "plugin_desc[plugin_name=bes_adjust_for_sort]."\
                                        "alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1]."\
                                        "stra_desc[name=price]."\
                                        "plugin_desc[plugin_name=bes_adjust_price]."\
                                        "alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1]."\
                                        "stra_desc[name=price]."\
                                        "plugin_desc[plugin_name=bes_price_upper_lower_limits]."\
                                        "alive", 1)
        
        confdict = {
                    "DYNC_bes_mingtou_adjust_ratio":"1",
                    "DYNC_calc_ad_cpm":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":51, "ad_lib_src":4, "bid":5000},
                  {"user_id":52, "ad_lib_src":4, "bid":4000},
                  {"user_id":53, "ad_lib_src":4, "bid":3000},
                  {"user_id":54, "ad_lib_src":4, "bid":2000}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

    def testUpperLimitForBesPriceCpc(self):
        """test upper limitation for bes price"""

        confdict = {
                    "DYNC_bes_price_max_min_thr":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1]."\
                                        "stra_desc[name=price]."\
                                        "plugin_desc[plugin_name=bes_price_upper_lower_limits]."\
                                        "plugin_params.limit_price_no_more_than_ori_bid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1]."\
                                        "stra_desc[name=price]."\
                                        "plugin_desc[plugin_name=bes_price_upper_lower_limits]."\
                                        "plugin_params.is_set_max_price", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1]."\
                                        "stra_desc[name=price]."\
                                        "plugin_desc[plugin_name=bes_price_upper_lower_limits]."\
                                        "plugin_params.max_price_value", 4000)
        
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":51, "ad_lib_src":4, "bid":5000, "bid_type":1, \
                   "ocpc_level":1, "ocpc_bid":4000}, \
                  {"user_id":52, "ad_lib_src":4, "bid":4000, "bid_type":1, \
                   "ocpc_level":1, "ocpc_bid":3000}, \
                  {"user_id":53, "ad_lib_src":4, "bid":3000, "bid_type":1, \
                   "ocpc_level":1, "ocpc_bid":2000},
                  {"user_id":54, "ad_lib_src":4, "bid":2000, "bid_type":1, \
                   "ocpc_level":1, "ocpc_bid":1000}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feedbs stub
        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":51, "key_2":"*", "ad_lib_src":4,
            "ad_cpm_ratio": 5.0, "adv_sort_ratio": 5.0, "adv_price_ratio": 5.0})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":51, "key_2":"*", "ad_lib_src":FTYPE_FOR_ALL,
            "ad_cpm_ratio": 2.0, "adv_sort_ratio": 2.0, "adv_price_ratio": 2.0})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"*", "ad_lib_src":4,
            "ad_cpm_ratio": 3.0, "adv_sort_ratio": 3.0, "adv_price_ratio": 3.0})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"*", "ad_lib_src":FTYPE_FOR_ALL,
            "ad_cpm_ratio": 4.0, "adv_sort_ratio": 4.0, "adv_price_ratio": 4.0})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        #test upper limitation: price > ori_bid (user_id:51)
        exp_str = "bes price before upper limit: price[9780] ori_bid[5000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes price after upper limit: price[5000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes price is too larger, after adjust[4000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #test upper limitation: price < ori_bid (user_id:53)
        exp_str = "bes price before upper limit: price[15] ori_bid[3000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes price after upper limit: price[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #test cpc adv execute the condition
        exp_str = "bes_price_upper_limit_update, adv_type [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testUpperLimitForBesPriceOcpcLevel2(self):
        """test upper limitation for bes price"""

        confdict = {
                    "DYNC_bes_price_max_min_thr":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1]."\
                                        "stra_desc[name=price]."\
                                        "plugin_desc[plugin_name=bes_price_upper_lower_limits]."\
                                        "plugin_params.limit_price_no_more_than_ori_bid", 1)
        
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":51, "ad_lib_src":4, "bid":5000, "bid_type":3, \
                   "ocpc_level":2, "ocpc_bid":4000}, \
                  {"user_id":52, "ad_lib_src":4, "bid":4000, "bid_type":3, \
                   "ocpc_level":2, "ocpc_bid":3000}, \
                  {"user_id":53, "ad_lib_src":4, "bid":3000, "bid_type":3, \
                   "ocpc_level":2, "ocpc_bid":2000},
                  {"user_id":54, "ad_lib_src":4, "bid":2000, "bid_type":3, \
                   "ocpc_level":2, "ocpc_bid":1000}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feedbs stub
        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":51, "key_2":"*", "ad_lib_src":4,
            "ad_cpm_ratio": 5.0, "adv_sort_ratio": 5.0, "adv_price_ratio": 5.0})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":51, "key_2":"*", "ad_lib_src":FTYPE_FOR_ALL,
            "ad_cpm_ratio": 2.0, "adv_sort_ratio": 2.0, "adv_price_ratio": 2.0})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"*", "ad_lib_src":4,
            "ad_cpm_ratio": 3.0, "adv_sort_ratio": 3.0, "adv_price_ratio": 3.0})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"*", "ad_lib_src":FTYPE_FOR_ALL,
            "ad_cpm_ratio": 4.0, "adv_sort_ratio": 4.0, "adv_price_ratio": 4.0})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        #test upper limitation: price > ori_bid (user_id:51)
        exp_str = "bes price before upper limit: price[9780] ori_bid[5000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes price after upper limit: price[9780]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #test upper limitation: price < ori_bid (user_id:53)
        exp_str = "bes price before upper limit: price[15] ori_bid[3000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes price after upper limit: price[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #test ocpc_level_2 adv execute the condition
        exp_str = "bes_price_upper_limit_update, adv_type [3]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

    def testUpperLimitForBesPriceOcpcLevel1(self):
        """test upper limitation for bes price"""

        confdict = {
                    "DYNC_bes_price_max_min_thr":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1]."\
                                        "stra_desc[name=price]."\
                                        "plugin_desc[plugin_name=bes_price_upper_lower_limits]."\
                                        "plugin_params.limit_price_no_more_than_ori_bid", 1)
        
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":51, "ad_lib_src":4, "bid":5000, "bid_type":3, \
                   "ocpc_level":1, "ocpc_bid":4000}, \
                  {"user_id":52, "ad_lib_src":4, "bid":4000, "bid_type":3, \
                   "ocpc_level":1, "ocpc_bid":3000}, \
                  {"user_id":53, "ad_lib_src":4, "bid":3000, "bid_type":3, \
                   "ocpc_level":1, "ocpc_bid":2000},
                  {"user_id":54, "ad_lib_src":4, "bid":2000, "bid_type":3, \
                   "ocpc_level":1, "ocpc_bid":1000}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feedbs stub
        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":51, "key_2":"*", "ad_lib_src":4,
            "ad_cpm_ratio": 5.0, "adv_sort_ratio": 5.0, "adv_price_ratio": 5.0})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":51, "key_2":"*", "ad_lib_src":FTYPE_FOR_ALL,
            "ad_cpm_ratio": 2.0, "adv_sort_ratio": 2.0, "adv_price_ratio": 2.0})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"*", "ad_lib_src":4,
            "ad_cpm_ratio": 3.0, "adv_sort_ratio": 3.0, "adv_price_ratio": 3.0})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"*", "ad_lib_src":FTYPE_FOR_ALL,
            "ad_cpm_ratio": 4.0, "adv_sort_ratio": 4.0, "adv_price_ratio": 4.0})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        #test upper limitation: price > ori_bid (user_id:51)
        exp_str = "bes price before upper limit: price[9780] ori_bid[5000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes price after upper limit: price[5000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #test upper limitation: price < ori_bid (user_id:53)
        exp_str = "bes price before upper limit: price[15] ori_bid[3000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes price after upper limit: price[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #test ocpc_level_1 adv execute the condition
        exp_str = "bes_price_upper_limit_update, adv_type [3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testUpperLimitForBesPriceCpm(self):
        """test upper limitation for bes price"""

        confdict = {
                    "DYNC_bes_price_max_min_thr":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1]."\
                                        "stra_desc[name=price]."\
                                        "plugin_desc[plugin_name=bes_price_upper_lower_limits]."\
                                        "plugin_params.limit_price_no_more_than_ori_bid", 1)
        
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":51, "ad_lib_src":4, "bid":5000, "bid_type":2, \
                   "ocpc_level":2, "ocpc_bid":4000}, \
                  {"user_id":52, "ad_lib_src":4, "bid":4000, "bid_type":2, \
                   "ocpc_level":2, "ocpc_bid":3000}, \
                  {"user_id":53, "ad_lib_src":4, "bid":3000, "bid_type":2, \
                   "ocpc_level":2, "ocpc_bid":2000},
                  {"user_id":54, "ad_lib_src":4, "bid":2000, "bid_type":2, \
                   "ocpc_level":2, "ocpc_bid":1000}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feedbs stub
        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":51, "key_2":"*", "ad_lib_src":4,
            "ad_cpm_ratio": 5.0, "adv_sort_ratio": 5.0, "adv_price_ratio": 5.0})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":51, "key_2":"*", "ad_lib_src":FTYPE_FOR_ALL,
            "ad_cpm_ratio": 2.0, "adv_sort_ratio": 2.0, "adv_price_ratio": 2.0})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"*", "ad_lib_src":4,
            "ad_cpm_ratio": 3.0, "adv_sort_ratio": 3.0, "adv_price_ratio": 3.0})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"*", "ad_lib_src":FTYPE_FOR_ALL,
            "ad_cpm_ratio": 4.0, "adv_sort_ratio": 4.0, "adv_price_ratio": 4.0})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        #test upper limitation: price > ori_bid (user_id:51)
        exp_str = "bes price before upper limit: price[25000] ori_bid[5000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes price after upper limit: price[5000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #test upper limitation: price < ori_bid (user_id:53)
        exp_str = "bes price before upper limit: price[12000] ori_bid[4000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes price after upper limit: price[4000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #test cpm adv execute the condition
        exp_str = "bes_price_upper_limit_update, adv_type [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
