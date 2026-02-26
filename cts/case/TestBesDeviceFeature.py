#!/usr/bin/env python
# -*- coding: gbk -*-

"""
unit test for device features

@author: zhongxiaodong
@copyright: Baidu Inc
@date: 2023.03.07
"""

from lib.commonlib.asserts import AssertTrue
from lib.feedasmodule.feedas_case import FeedAsCase
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
from lib.feedasmodule.feedas_feedproxystub import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import *


class TestBesDeviceFeature(FeedAsCase):
    """
    test of device features
    """

    OWNER = "zhongxiaodong"
    RESTART = False
    quick = ['ALL']
    slow = []
    ignorelist = []

    def setUp(self):
        """common config"""
        confdict = {
            "src_num": 1,
            "src_id_0": 1249,
            "req_num_0": 3,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                                  "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                                  "{\"key\":\"app_sid\", \"value\":\"test_appsid\"},"
                                  "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                                  "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                                  "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                                  "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                                  "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                                  "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                                  "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                                  "{\"key\":\"app_trade1\",\"value\":\"121\"},"
                                  "{\"key\":\"app_trade2\",\"value\":\"122\"},"
                                  "{\"key\":\"site_trade\",\"value\":\"science\"},"
                                  "{\"key\":\"kaiwu_sdk_version\",\"value\":\"sb_feeds_flow\"},"
                                  "{\"key\":\"nttp\",\"value\":\"test_nttp\"},"
                                  "{\"key\":\"dev_tp\",\"value\":\"HUAWEI-xxxx\"}"
                                  "]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"
                         "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                                        "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                                        "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                                                           ".plugin_desc[plugin_name=process_xbox_before_predictor]"
                                                           ".alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                                        "gid_conf[gid=1].stra_desc[name=data_prepare]"
                                        ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        # self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        #         "gid_conf[gid=1].stra_desc[name=smart_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                                        "gid_conf[gid=1].stra_desc[name=smart_bid]"
                                        ".plugin_desc[plugin_name=ocpc_bid].alive",
                                        1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=unified_predict_phase]"
                                        ".models[model_name=feedbesroiq].enabled",
                                        1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                                        "new_predict_phases[phase_name=unified_predict_phase]"
                                        ".models[model_name=feedbesroihq].enabled",
                                        1)

        confdict = {"DYNC_add_bes_field": "1",
                    "DYNC_monitor_url_add_media_id": "1",
                    "DYNC_notice_add_tu_appsid_fix": "1",
                    "DYNC_enable_repair_video_tag": "1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_fix_forum_feas": "1",
                    "DYNC_bes_smart_bid_fix": "1",
                    "DYNC_bes_media_info": "1",
                    "DYNC_ocpc_first_level_request_feedroiq": "1",
                    "DYNC_add_bes_related_field": "1"}

        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

    def testDevicePrices(self):
        """
        TestDevicePrices
        """
        confdict = {
            "src_num": 1,
            "src_id_0": 1249,
            "req_num_0": 3,
            "bes_level": 6,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                                  "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                                  "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                                  "{\"key\":\"app_sid\", \"value\":\"test_appsid\"},"
                                  "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                                  "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                                  "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                                  "{\"key\":\"bes_arti_title\",\"value\":\"arti_title\"},"
                                  "{\"key\":\"bes_arti_label\",\"value\":\"arti_label\"},"
                                  "{\"key\":\"bes_arti_category\",\"value\":\"arti_category\"},"
                                  "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                                  "{\"key\":\"app_trade1\",\"value\":\"121\"},"
                                  "{\"key\":\"app_trade2\",\"value\":\"122\"},"
                                  "{\"key\":\"site_trade\",\"value\":\"science\"},"
                                  "{\"key\":\"kaiwu_sdk_version\",\"value\":\"sb_feeds_flow\"},"
                                  "{\"key\":\"nttp\",\"value\":\"test_nttp\"},"
                                  "{\"key\":\"device_id\",\"value\":\"imei_123\"},"
                                  "{\"key\":\"device_id_type\",\"value\":\"1\"},"
                                  "{\"key\":\"dev_tp\",\"value\":\"huawei-HMW-W09\"}"
                                  "]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;"
                         "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;"
                         "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        # wosid=1 ios, wosid=2, android;
        # imei or idfa value is calc accroding to wosid and device_id_type(1:imei)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_game_profile_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_lp_sdktime_profile", "1")
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                                        "src_infos[src_id=1249].product_type",
                                        "5")

        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
            "status": "0",
            "result_status": "0",
            "result": {
                "cmatch_lptime_profile": "672:1",
                "mt_id_lptime_profile": "16513:1",
                "rank_lptime_profile": "2:1",
                "word_lptime_profile": "厨房封锅:1",
                "winfoid_lptime_profile": "1234556:22",
                "userid_lptime_profile": "111111:2",
                "brand_lptime_profile": "核酸排队:2",
                "company_lptime_profile": "百度公司:1",
                "trans_type_lptime_profile": "3:11",
                "query_lptime_profile": "卸载叮咚:12",
                "title_lptime_profile": "退出团购:2",
                "bidword_lptime_profile": "厨房封锅:3",
                "trade1_lptime_profile": "电商:1",
                "trade2_lptime_profile": "淘宝:2",
                "unitid_lptime_profile": "123:10",
                "atid_lptime_profile": "2:3",
                "wnettype_lptime_profile": "4:10",
                "mining_type_lptime_profile": "41:10",
                "feed_csid_lptime_profile": "-",
                "video_id_lptime_profile": "-",
                "program_adv_flag_lptime_profile": "-",
                "feed_virtual_mt_ids_lptime_profile": "-",
                "feed_ad_entity_tag_lptime_profile": "小红书:10",
                "at_flag_lptime_profile": "2:111",
                "adv_nst_info_lptime_profile": "-"
            }
        }

        xboxInfo = [xboxData1]
        mapperdata.setBesLpSdkTimeProfile_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        confdict = {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        device_prices = DevicePricesDict()
        device_prices.append(**{"device_model": "huawei-HMW-W09", "selling_price": 3,
                                "current_price": 1, "selling_timestamp": 1564588800})

        self.t.feedas.setReloadFile(DevicePricesDict, device_prices)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_prices", "1")
        self.t.feedas.restart()

        update = [
            {"idea_id": 1111, "unit_id": 111, "plan_id": 11, "user_id": 1, "bid": 1000,
             "ad_type": 4, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 100, 'trans_type': 4,
             "media_category": 11},
            {"idea_id": 2222, "unit_id": 222, "plan_id": 22, "user_id": 2, "bid": 2000,
             "ad_type": 4, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 100, 'trans_type': 4,
             "media_category": 22},
            {"idea_id": 3333, "unit_id": 333, "plan_id": 33, "user_id": 3, "bid": 3000,
             "ad_type": 4, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 100, 'trans_type': 4,
             "media_category": 33},
            {"idea_id": 4444, "unit_id": 333, "plan_id": 33, "user_id": 3, "bid": 3000,
             "ad_type": 4, "bid_type": 3, "ocpc_level": 1, "ocpc_bid": 100, 'trans_type': 4,
             "media_category": 44},
            {"idea_id": 5555, "unit_id": 555, "plan_id": 55, "user_id": 5, "bid": 3000,
             "ad_type": 5, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 100, 'trans_type': 3,
             "media_category": 44}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.tester.sendReq()

        exp_str = "achieve device_model selling_price[3], current_price[1], selling_timestamp[1564588800]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get_device_selling_price : 3"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get_device_current_price : 1"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "device_selling_timestamp : 1564588800"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
