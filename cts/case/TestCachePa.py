#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: huminyan01
@copyright: Baidu Inc
@date: 2021-07-12
"""
from lib.feedasmodule.feedas_import import *

class TestCachePaCase(FeedAsCase):
    """
    test cahce pa
    """
    OWNER = "huminyan01"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置

        confdict = {
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_add_bes_cache_by_tu": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_bes_feedas_log_update_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_tu_ignore_feedas_module": 1,
                "DYNC_enable_skip_cache": 1,
                "DYNC_rta_session_cache": 1,
                "DYNC_rta_nores_skip_process": 0,
                "DYNC_enable_cache_pa": 1,
                "DYNC_enable_cache_multi_product": 1,
                "DYNC_pa_flow_control_fix": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)

    def testConfMultiProdctConfBes(self):
        """
        test cache pa & bes with conf, no hit cache,
        """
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
                                                     '{"key":"tu","value":"6141074"},' \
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
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=cache_and_filter_advs].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1, "bid":4200, "ad_type":188, "plan_id": 1, "unit_id": 1, "mining_type": 60},
                {"idea_id":222, "bid":900, "ad_type":188, "plan_id": 2, "unit_id": 2, "mining_type": 60},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 3, "unit_id": 3, "mining_type": 60},
                {"idea_id":444, "bid":900, "ad_type":1000, "plan_id": 4, "unit_id": 4, "mining_type": 60},
                {"idea_id":555, "bid":900, "ad_type":2000, "plan_id": 5, "unit_id": 5, "mining_type": 60},
                {"idea_id":666, "bid":900, "ad_type":1001, "plan_id": 6, "unit_id": 6, "mining_type": 60},
                {"idea_id":777, "bid":900, "ad_type":4000, "plan_id": 7, "unit_id": 7, "mining_type": 60},
                {"idea_id":888, "bid":900, "ad_type":188, "plan_id": 8, "unit_id": 8, "mining_type": 60},
                {"idea_id":999, "bid":900, "ad_type":188, "plan_id": 9, "unit_id": 9, "mining_type": 60},
                {"idea_id":1000, "bid":900, "ad_type":188, "plan_id": 10, "unit_id": 10, "mining_type": 60},
                {"idea_id":231, "bid":900, "ad_type":188, "plan_id": 11, "unit_id": 11, "mining_type": 60},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 12, "unit_id": 11, "mining_type": 60}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_strs = ["src_id[1250] in bes_cache_srcids[1378,1301,1250] true",
                "src_id[1250] in pa_cache_srcids[1250,1092,1288,1093] true",
                "cache_product[3], cache priority[4]",
                "ori_adv_num=11, cache_count=11, cache_truncate_num=15",
                "redis_key=idfa_test_123_6141074, write success write_count=11",
                "response module, cache adv[1], cache_ad_type[0], adv_type[188]",
                "response module, cache adv[444], cache_ad_type[2], adv_type[1000]",
                "response module, cache adv[666], cache_ad_type[2], adv_type[1001]",
                "response module, cache adv[777], cache_ad_type[2], adv_type[4000]",
                ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_false_strs = [
                "cache adv in truncate, adv[444] ad_type[1000], skip"
                ]
        for false_str in exp_false_strs:
            AssertFalse(self.t.checker.checkWfLogfromStr(false_str))


    def testConfMultiProdctHitCacheBes(self):
        """
        test cache pa & bes with conf, hit cache,
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"device_id", "value":"idfa_test_123" },'\
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fc_mt_whitelist_new","value_list":['\
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177"}]},' \
                                                 '{"key":"fenrun_1250","value_list":[' \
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=cache_and_filter_advs].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)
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
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        update = {"cache_adv_list": [
            {"ideaid": 1, "matchtype": 0, "winfoid": 2, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2, "eplayq":10, "ad_type": 0},
            {"ideaid": 2, "matchtype": 0, "winfoid": 3, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2, "eplayq":10, "ad_type": 1},
            {"ideaid": 444, "matchtype": 0, "winfoid": 12, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2, "eplayq":10, "ad_type": 2},
            {"ideaid": 666, "matchtype": 0, "winfoid": 13, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2, "eplayq":10, "ad_type": 2},
            {"ideaid": 777, "matchtype": 0, "winfoid": 14, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2, "eplayq":10, "ad_type": 2}
            ]}
        redisStubData.setData("idfa_test_123_6141075", update)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
               #"ignore_feedas_module is[1], ignore goldengate module",
               # "ignore_feedas_module is[1], ignore feedpat_process_module",
                #"ignore_feedas_module is[1], ignore pa_pre_process_module",
                #"ignore_feedas_module is[1], ignore pa_bdrp_process_module",
               # "goldengate value need_request_pat[1]",
               # "ignore_feedas_module is[1], ignore pdsq",
        exp_strs = ["src_id[1250] in bes_cache_srcids[1378,1301,1250] true",
                "src_id[1250] in pa_cache_srcids[1250,1092,1288,1093] true",
                "cache_product[3], cache priority[4]",
                "parse redis result success, redis_key[idfa_test_123_6141075]",
                "parse redis, adv[2] ad_type[1]",
                "parse redis, adv[444] ad_type[2]",
                "parse redis, adv[666] ad_type[2]",
                "parse redis, adv[777] ad_type[2]",
                "default adv size[4] rta adv size[1]",
                ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testOnlyConfPaNoHitCacheBes(self):
        """
        test cache pa with conf, not hit cache, bes flow
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"device_id", "value":"idfa_test_123" },'\
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fc_mt_whitelist_new","value_list":['\
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177"}]},' \
                                                 '{"key":"fenrun_1288","value_list":[' \
                                                     '{"key":"wi","value":"1288_wi"},' \
                                                     '{"key":"fn","value":"1288_fn"},' \
                                                     '{"key":"ctk","value":"1288_ctk"},' \
                                                     '{"key":"tu","value":"6141075"},' \
                                                     '{"key":"tm","value":"1288_tm"},' \
                                                     '{"key":"acid","value":"1288_acid"},' \
                                                     '{"key":"sdk_v","value":"1288_sdkv"},' \
                                                     '{"key":"ssp","value":"1288_ssp"},' \
                                                     '{"key":"td","value":"1288_td"},' \
                                                     '{"key":"ch","value":"1288_ch"},' \
                                                     '{"key":"nttp","value":"1288_nttp"},' \
                                                     '{"key":"app_sid","value":"1288_appsid"}]}'\
                                                 ']}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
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
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=cache_and_filter_advs].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.InsertConfByCfmod("strategy_plugin",
            "[src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name="
                    "default_show_control].plugin_params]", '')
        self.t.feedas.InsertConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name="
                    "default_show_control].plugin_params.random_truncate_coefficient", 2.0)
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1, "bid":4200, "ad_type":188, "plan_id": 1, "unit_id": 1, "mining_type": 60},
                {"idea_id":222, "bid":900, "ad_type":188, "plan_id": 2, "unit_id": 2, "mining_type": 60},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 3, "unit_id": 3, "mining_type": 60},
                {"idea_id":444, "bid":900, "ad_type":1000, "plan_id": 4, "unit_id": 4, "mining_type": 60},
                {"idea_id":555, "bid":900, "ad_type":2000, "plan_id": 5, "unit_id": 5, "mining_type": 60},
                {"idea_id":666, "bid":900, "ad_type":1001, "plan_id": 6, "unit_id": 6, "mining_type": 60},
                {"idea_id":777, "bid":900, "ad_type":4000, "plan_id": 7, "unit_id": 7, "mining_type": 60},
                {"idea_id":888, "bid":900, "ad_type":188, "plan_id": 8, "unit_id": 8, "mining_type": 60},
                {"idea_id":999, "bid":900, "ad_type":188, "plan_id": 9, "unit_id": 9, "mining_type": 60},
                {"idea_id":1000, "bid":900, "ad_type":188, "plan_id": 10, "unit_id": 10, "mining_type": 60},
                {"idea_id":231, "bid":900, "ad_type":188, "plan_id": 11, "unit_id": 11, "mining_type": 60},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 12, "unit_id": 11, "mining_type": 60}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        #TODO add check Log
        exp_strs = [
                "src_id[1288] in pa_cache_srcids[1250,1092,1288,1093] true",
                "cache_product[2], cache priority[4]",
                "ori_adv_num=11, cache_count=3, cache_truncate_num=15",
                "redis_key=idfa_test_123_6141075, write success write_count=3",
                "response module, cache adv[444], cache_ad_type[2], adv_type[1000]",
                "response module, cache adv[666], cache_ad_type[2], adv_type[1001]",
                "response module, cache adv[777], cache_ad_type[2], adv_type[4000]",
                ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_notice_str = [
                "prod_cache_cnt=(0,3"
                ]
        for notice_str in exp_notice_str:
            AssertTrue(self.t.checker.checkNoticeLogfromStr(notice_str))


    def testOnlyConfPaHitCacheBes(self):
        """
        test cache pa with conf, hit cache, bes flow
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"device_id", "value":"idfa_test_123" },'\
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fc_mt_whitelist_new","value_list":['\
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177"}]},' \
                                                 '{"key":"fenrun_1288","value_list":[' \
                                                     '{"key":"wi","value":"1288_wi"},' \
                                                     '{"key":"fn","value":"1288_fn"},' \
                                                     '{"key":"ctk","value":"1288_ctk"},' \
                                                     '{"key":"tu","value":"6141075"},' \
                                                     '{"key":"tm","value":"1288_tm"},' \
                                                     '{"key":"acid","value":"1288_acid"},' \
                                                     '{"key":"sdk_v","value":"1288_sdkv"},' \
                                                     '{"key":"ssp","value":"1288_ssp"},' \
                                                     '{"key":"td","value":"1288_td"},' \
                                                     '{"key":"ch","value":"1288_ch"},' \
                                                     '{"key":"nttp","value":"1288_nttp"},' \
                                                     '{"key":"app_sid","value":"1288_appsid"}]}'\
                                                 ']}'
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)
        confdict = {
            "src_num":1,
            "src_id_0":1288,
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
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=cache_and_filter_advs].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.InsertConfByCfmod("strategy_plugin",
            "[src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name="
                    "default_show_control].plugin_params]", '')
        self.t.feedas.InsertConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name="
                    "default_show_control].plugin_params.random_truncate_coefficient", 2.0)
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1, "bid":4200, "ad_type":188, "plan_id": 1, "unit_id": 1, "mining_type": 60},
                {"idea_id":222, "bid":900, "ad_type":188, "plan_id": 2, "unit_id": 2, "mining_type": 60},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 3, "unit_id": 3, "mining_type": 60},
                {"idea_id":444, "bid":900, "ad_type":1000, "plan_id": 4, "unit_id": 4, "mining_type": 60},
                {"idea_id":555, "bid":900, "ad_type":2000, "plan_id": 5, "unit_id": 5, "mining_type": 60},
                {"idea_id":666, "bid":900, "ad_type":1001, "plan_id": 6, "unit_id": 6, "mining_type": 60},
                {"idea_id":777, "bid":900, "ad_type":4000, "plan_id": 7, "unit_id": 7, "mining_type": 60},
                {"idea_id":888, "bid":900, "ad_type":188, "plan_id": 8, "unit_id": 8, "mining_type": 60},
                {"idea_id":999, "bid":900, "ad_type":188, "plan_id": 9, "unit_id": 9, "mining_type": 60},
                {"idea_id":1000, "bid":900, "ad_type":188, "plan_id": 10, "unit_id": 10, "mining_type": 60},
                {"idea_id":231, "bid":900, "ad_type":188, "plan_id": 11, "unit_id": 11, "mining_type": 60},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 12, "unit_id": 11, "mining_type": 60}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        update = {"cache_adv_list": [
            {"ideaid": 1, "matchtype": 0, "winfoid": 2, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2, "eplayq":10, "ad_type": 0},
            {"ideaid": 2, "matchtype": 0, "winfoid": 3, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2, "eplayq":10, "ad_type": 1},
            {"ideaid": 444, "matchtype": 0, "winfoid": 12, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2, "eplayq":10, "ad_type": 2},
            {"ideaid": 666, "matchtype": 0, "winfoid": 13, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2, "eplayq":10, "ad_type": 2},
            {"ideaid": 777, "matchtype": 0, "winfoid": 14, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2, "eplayq":10, "ad_type": 2}
            ]}
        redisStubData.setData("idfa_test_123_6141075", update)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_strs = [
                "src_id[1288] in pa_cache_srcids[1250,1092,1288,1093] true",
                "cache_product[2], cache priority[4]",
                "parse redis result success, redis_key[idfa_test_123_6141075]",
                "parse redis, adv[2] ad_type[1]",
                "parse redis, adv[444] ad_type[2]",
                "parse redis, adv[666] ad_type[2]",
                "parse redis, adv[777] ad_type[2]",
                "default adv size[3] rta adv size[0]",
                ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testOnlyConfBesNoHitCache(self):
        """
        test only cache bes with conf, not hit cache
        """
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
                                                     '{"key":"tu","value":"6141075"},' \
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
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=cache_and_filter_advs].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "pa_cache_srcids", "1092,1288,1093")
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1, "bid":4200, "ad_type":188, "plan_id": 1, "unit_id": 1, "mining_type": 60},
                {"idea_id":222, "bid":900, "ad_type":188, "plan_id": 2, "unit_id": 2, "mining_type": 60},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 3, "unit_id": 3, "mining_type": 60},
                {"idea_id":444, "bid":900, "ad_type":1000, "plan_id": 4, "unit_id": 4, "mining_type": 60},
                {"idea_id":555, "bid":900, "ad_type":2000, "plan_id": 5, "unit_id": 5, "mining_type": 60},
                {"idea_id":666, "bid":900, "ad_type":1001, "plan_id": 6, "unit_id": 6, "mining_type": 60},
                {"idea_id":777, "bid":900, "ad_type":4000, "plan_id": 7, "unit_id": 7, "mining_type": 60},
                {"idea_id":888, "bid":900, "ad_type":188, "plan_id": 8, "unit_id": 8, "mining_type": 60},
                {"idea_id":999, "bid":900, "ad_type":188, "plan_id": 9, "unit_id": 9, "mining_type": 60},
                {"idea_id":1000, "bid":900, "ad_type":188, "plan_id": 10, "unit_id": 10, "mining_type": 60},
                {"idea_id":231, "bid":900, "ad_type":188, "plan_id": 11, "unit_id": 11, "mining_type": 60},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 12, "unit_id": 11, "mining_type": 60}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        #TODO add check Log
        exp_strs = ["src_id[1250] in bes_cache_srcids[1378,1301,1250] true",
                "cache_product[1], cache priority[4]",
                "ori_adv_num=11, cache_count=11, cache_truncate_num=15",
                "redis_key=idfa_test_123_6141075, write success write_count=11",
                "response module, cache adv[1], cache_ad_type[0], adv_type[188]",
                ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_false_strs = [
                "src_id[1250] in pa_cache_srcids[1092,1288,1093] true",
                ]
        for false_str in exp_false_strs:
            AssertFalse(self.t.checker.checkWfLogfromStr(false_str))


    def testOnlyConfBesHitCache(self):
        """
        test cache pa with conf, hit cache, bes flow
        """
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
                                                     '{"key":"tu","value":"6141075"},' \
                                                     '{"key":"tm","value":"1250_tm"},' \
                                                     '{"key":"acid","value":"1250_acid"},' \
                                                     '{"key":"sdk_v","value":"1250_sdkv"},' \
                                                     '{"key":"ssp","value":"1250_ssp"},' \
                                                     '{"key":"td","value":"1250_td"},' \
                                                     '{"key":"ch","value":"1250_ch"},' \
                                                     '{"key":"nttp","value":"1250_nttp"},' \
                                                     '{"key":"app_sid","value":"1250_appsid"}]}'\
                                                 ']}'
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=cache_and_filter_advs].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)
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
        self.t.feedas.ModifyConfByCfmod("global_params", "pa_cache_srcids", "1092,1288,1093")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=cache_and_filter_advs].alive", 1)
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
        redisStubData.setData("idfa_test_123_6141075", update)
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
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        update = {"cache_adv_list": [
            {"ideaid": 1, "matchtype": 0, "winfoid": 2, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2, "eplayq":10, "ad_type": 0},
            {"ideaid": 2, "matchtype": 0, "winfoid": 3, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2, "eplayq":10, "ad_type": 1}
            ]}
        redisStubData.setData("idfa_test_123_6141075", update)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        #TODO add check Log
        exp_strs = ["src_id[1250] in bes_cache_srcids[1378,1301,1250] true",
                "cache_product[1], cache priority[4]",
                "parse redis result success, redis_key[idfa_test_123_6141075]",
                "parse redis, adv[2] ad_type[1]",
                "default adv size[1] rta adv size[1]",
                ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testCacheComplementAdvsBes(self):
        """
        test cache complement advs bes
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"iadex","value":"4338377200609987599,2450014305"},' \
                                                 '{"key":"device_id", "value":"idfa_test_123" },'\
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fc_mt_whitelist_new","value_list":['\
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177"}]},' \
                                                 '{"key":"fenrun_1250","value_list":[' \
                                                     '{"key":"wi","value":"1250_wi"},' \
                                                     '{"key":"fn","value":"1250_fn"},' \
                                                     '{"key":"ctk","value":"1250_ctk"},' \
                                                     '{"key":"tu","value":"6141074"},' \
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_cache_complement_adv", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_fix_iad_ex", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_iad_ex", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_get_enetity_id_from_proxy", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_fix_bes_as_check_matchtype_valid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=cache_and_filter_advs].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)

        cache_complement_advs_dict = CacheComplementAdvsDict()
        cache_complement_advs_dict.append(**{"tu": "6141074", "customer_id":427460789, 
        "app_bits": "[\t10\t]", "complement_limit": 5, 
        "ads_info": "[\t21212\t15\t12532\t100\t100\t100\t38\t187\t0\t0\t0\t100\t22\t66\
\t0\t0\t0\t0\t0\t100\t100\t0\t[\t]\t[\t]\t[\t]\t[\t]\t21213\t15\t12533\t100\t100\t100\
\t38\t187\t0\t0\t0\t100\t33\t66\t0\t0\t0\t0\t0\t100\t100\t0\t[\t]\t[\t]\t[\t]\t[\t]\t21214\
\t15\t12534\t100\t100\t100\t38\t187\t0\t0\t0\t100\t11\t66\t0\t0\t0\t0\t0\t100\t100\t0\
\t[\t]\t[\t]\t[\t]\t[\t]\t21215\t15\t12535\t100\t100\t100\t38\t187\t0\t0\t0\t100\t55\t66\
\t0\t0\t0\t0\t0\t100\t100\t0\t[\t]\t[\t]\t[\t]\t[\t]\t21216\t15\t12536\t100\t100\t100\t38\
\t187\t0\t0\t0\t100\t77\t66\t0\t0\t0\t0\t0\t100\t100\t0\t[\t]\t[\t]\t[\t]\t[\t]\t]"})
        self.t.feedas.setReloadFile(CacheComplementAdvsDict, cache_complement_advs_dict)

        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1, "bid":4200, "ad_type":188, "plan_id": 1, "unit_id": 1,
                 "mining_type": 60, "entity_id": 427460789},
                {"idea_id":222, "bid":900, "ad_type":188, "plan_id": 2, "unit_id": 2, "mining_type": 60,
                 "entity_id": 886},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 3, "unit_id": 3, "mining_type": 60, 
                 "entity_id": 887},
                {"idea_id":444, "bid":900, "ad_type":1000, "plan_id": 4, "unit_id": 4, "mining_type": 60,
                 "entity_id": 427460789},
                {"idea_id":555, "bid":900, "ad_type":2000, "plan_id": 5, "unit_id": 5, "mining_type": 60},
                {"idea_id":666, "bid":900, "ad_type":1001, "plan_id": 6, "unit_id": 6, "mining_type": 60},
                {"idea_id":777, "bid":900, "ad_type":4000, "plan_id": 7, "unit_id": 7, "mining_type": 60},
                {"idea_id":888, "bid":900, "ad_type":188, "plan_id": 8, "unit_id": 8, "mining_type": 60},
                {"idea_id":999, "bid":900, "ad_type":188, "plan_id": 9, "unit_id": 9, "mining_type": 60},
                {"idea_id":1000, "bid":900, "ad_type":188, "plan_id": 10, "unit_id": 10, "mining_type": 60},
                {"idea_id":231, "bid":900, "ad_type":188, "plan_id": 11, "unit_id": 11, "mining_type": 60},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 12, "unit_id": 11, "mining_type": 60}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "entity[427460789] app[10] is installed"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "entity[427460789] need complement adv_num[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "entity[427460789] add adv[21212] unit_id[22] ctrq[100] bid[100] ad_type[187]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "entity[427460789] add adv[21213] unit_id[33] ctrq[100] bid[100] ad_type[187]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "entity[427460789] add adv[21214] unit_id[11] ctrq[100] bid[100] ad_type[187]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "entity[427460789] add adv[21215] unit_id[55] ctrq[100] bid[100] ad_type[187]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "entity[427460789] add adv[21216] unit_id[77] ctrq[100] bid[100] ad_type[187]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

    
