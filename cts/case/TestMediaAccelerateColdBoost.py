#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: yuyang37
@copyright: Baidu Inc
@date: 2023.10.16
"""
from lib.feedasmodule.feedas_import import *
import time

class TestMediaAccelerateColdBoost(FeedAsCase):
    """
    TestMediaAccelerateColdBoost
    """
    OWNER = "yuyang37"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ setUp"""
        confdict = {
                "DYNC_notice_add_tu_appsid_fix":"1",
                "DYNC_add_bes_level": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_uas":"1",
                "DYNC_enable_intentservice":"1",
                "DYNC_enable_uc2intentserivce":"1",
                "DYNC_enable_lite_intentservice":"1",
                "DYNC_enable_intent_req_alignment_by_flag": "1",
                "DYNC_tianlu_ignore_req":"1",
                "DYNC_add_intent_title_bidword":"1",
                "DYNC_use_intent_pid_cid":"1",
                "DYNC_set_no_upin_srcids":"1",
                "DYNC_fix_use_intent_pid_cid":"1",
                "DYNC_uas_by_intent":"1",
                "DYNC_get_enetity_id_from_proxy":"1",
                "DYNC_set_as_product_type":"1",
                "DYNC_mt_mulit_size_info":"1",
                "DYNC_add_mt_whitelist_new":"1",
                "DYNC_enable_bes_adjust_mt_info":"1",
                "DYNC_component_mt":"1",
                "DYNC_bes_media_accelerate_coldboost":"1",
        }

        self.t.feedas.setConfsValue("switches", **confdict)

        self.update = [
            {"user_id":100001, "winfo_id":100001, "idea_id":100001, "mt_id":16515, "bid":5000,
                "entity_id": 100001, "mining_type":200, "trans_type":4},
            {"user_id":100002, "winfo_id":100002, "idea_id":100002, "mt_id":16515, "bid":5,
                "entity_id": 100002, "mining_type":200, "trans_type":4},
            {"user_id":100003, "winfo_id":100003, "idea_id":100003, "mt_id":16515, "bid":5000,
                "entity_id": 100003, "mining_type":200, "trans_type":4},
        ]

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 44)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1301].gid", 44)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1301].product_type", 5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_media_accelerate_coldboost_plugin].alive", 1)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                                "show_src_exp_conf[src_id=1301].exper[exper_id=0].truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1301].src_params.as_truncate_num", 6)

        # predictor
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=truncate]."
                "plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_new].plugin_params.minbid", 10)

        self.t.feedas.ModifyConfByCfmod("global_params", "usercenter_srcids", "1301,1250")
        self.t.feedas.ModifyConfByCfmod("global_params", "no_upin_srcids", "1301")
        self.t.feedas.ModifyConfByCfmod("global_params", "lite_intentservice_srcids", "1301")

        # qingqiu
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "ignore_kaiwu":1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"location_type\",\"value\":\"0\"},"
                "{\"key\":\"tu\",\"value\":\"tu1\"},"
                "{\"key\":\"app_sid\",\"value\":\"appsid1\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                "{\"key\":\"tu\",\"value\":\"tu1\"},"
                "{\"key\":\"app_sid\",\"value\":\"appsid1\"}"
                "]}"
            "]}" % mt_group,
            "adx_req_trans": "{\"id\":\"123\","
                "\"is_intent_feature\":false,"
                "\"is_intent_prefetch\":true"
            "}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def test_media_accelerate_cold_boost_plugin(self):
        """test_media_accelerate_cold_boost_plugin"""
        # tuappsid whitelist
        bes_media_accelerate_flow_control_dict = BesMediaAccelerateFlowControlDict()
        bes_media_accelerate_flow_control_dict.append(**{"cmatch":713, "app_sid":"appsid1",
            "tu": "tu1", "flow_control_ratio":1.0, "flow_control_bucket_ratio":1.0})
        self.t.feedas.setReloadFile(BesMediaAccelerateFlowControlDict, bes_media_accelerate_flow_control_dict)

        bes_media_accelerate_cold_boost_dict = BesMediaAccelerateColdboostDict()
        bes_media_accelerate_cold_boost_dict.append(**{"cmatch":713, "app_sid":"appsid1",
            "tu": "tu1", "trans_type":0, "mining_type":-1, "entity_id_new":0,
            "user_id":100001, "target_cpm":300000, "upper_limit":100.0})
        self.t.feedas.setReloadFile(BesMediaAccelerateColdboostDict, bes_media_accelerate_cold_boost_dict)

        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(self.update), self.update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "besas: cmatch[713] appsid[appsid1] tu[tu1] find flow_control_ratio[1.00]",
            "besas: flow control part",
            "besas: accelerate_asn[3], req_num[3] as_truncate_num[6]",
            "besas: cmatch[713] appsid[appsid1] tu[tu1] trans_type[4] " \
            "mining_type[200] entity_id_new[100001] user_id[100001] find dict" \
            " target_cpm[300000] upper_limit[100.00]",
            "besas: set target_cpm[300000000] > min_cpm[0], need accelerate",
            "besas: accelerate_flag[1] accelerate_i[1]"

        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_media_accelerate_cold_boost_bucket_plugin(self):
        """test_media_accelerate_cold_boost_bucket_plugin"""
        # tuappsid whitelist
        bes_media_accelerate_flow_control_dict = BesMediaAccelerateFlowControlDict()
        bes_media_accelerate_flow_control_dict.append(**{"cmatch":713, "app_sid":"appsid1",
            "tu": "tu1", "flow_control_ratio":1.0, "flow_control_bucket_ratio":1.0})
        self.t.feedas.setReloadFile(BesMediaAccelerateFlowControlDict, bes_media_accelerate_flow_control_dict)

        bes_media_accelerate_cold_boost_dict = BesMediaAccelerateColdboostDict()
        bes_media_accelerate_cold_boost_dict.append(**{"cmatch":713, "app_sid":"appsid1",
            "tu": "tu1", "trans_type":0, "mining_type":-1, "entity_id_new":0,
            "user_id":100001, "target_cpm":300000, "upper_limit":100.0})
        self.t.feedas.setReloadFile(BesMediaAccelerateColdboostDict, bes_media_accelerate_cold_boost_dict)

        bes_media_accelerate_cold_boost_bucket_dict = BesMediaAccelerateColdboostBucketDict()
        bes_media_accelerate_cold_boost_bucket_dict.append(**{"cmatch":713, "app_sid":"appsid1",
            "tu": "tu1", "trans_type":0, "mining_type":-1, "entity_id_new":0,
            "user_id":100001, "upper_limit":100.0, "bucket_type":1,
            "bucket_target_cpm":"[\t1\t3000000\t300000\t]"})
        self.t.feedas.setReloadFile(BesMediaAccelerateColdboostBucketDict, bes_media_accelerate_cold_boost_bucket_dict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_media_accelerate_coldboost_bucket", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_bes_boost_log", "1")

        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(self.update), self.update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "besas: cmatch[713] appsid[appsid1] tu[tu1] find flow_control_ratio[1.00] adcpm_bucket_ratio[1.00]",
            "besas: accelerate_asn[3], req_num[3] as_truncate_num[6]",

            "besas: hit bucket dict and flow_control_bucket_ratio part",
            "besas: cmatch[713] appsid[appsid1] tu[tu1] trans_type[4] mining_type[200] " \
            "entity_id_new[100001] user_id[100001] find adcpm_bucket_dict " \
            "bucket_left[1] bucket_right[3000000] target_cpm[300000] upper_limit[100.00] bucket_type[1] " \
            "adv->accelerate_type[2]",

            "besas: set target_cpm[300000000] > min_cpm[0], need accelerate",
            "besas: accelerate_flag[1] accelerate_i[1]",

            "besas: ad_extra_info_pb set boost_id[adx_2] accelerate_type"
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))    
