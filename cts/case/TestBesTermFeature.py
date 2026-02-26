#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wangwenjing05
@copyright: Baidu Inc
@date: 2022.04.24
"""
from lib.commonlib.asserts import AssertTrue
from lib.commonlib.asserts import AssertFalse
from lib.feedasmodule.feedas_case import FeedAsCase
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
from lib.feedasmodule.feedas_feedproxystub import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import FeedFlowIdDict
from lib.feedasmodule.feedas_import import CoecUnitidCvrDict
from lib.feedasmodule.feedas_import import CoecTranstypeTrade2CmatchDict
from lib.feedasmodule.feedas_import import user_trade
from lib.feedasmodule.feedas_import import BesRoiqBrandFormatDict
from lib.feedasmodule.feedas_import import FeedUserLevelDict
from lib.feedasmodule.feedas_import import TransTypeTagDict
from lib.feedasmodule.feedas_import import TuMappingMediaId
from lib.feedasmodule.feedas_import import TuTradeDict
from lib.feedasmodule.feedas_import import TuSceneTagsDict
from lib.feedasmodule.feedas_import import FakeTransTypeDict
from lib.feedasmodule.feedas_import import IdeaImageTagDict
from lib.feedasmodule.feedas_import import FeedAsIntentServiceStubData
from lib.feedasmodule.feedas_import import IntentServiceTuAppsidWhiteListDict
from lib.feedasmodule.feedas_import import TuInfoDict
from lib.feedasmodule.feedas_import import AppInfoDict
from lib.feedasmodule.feedas_import import GameCategoryDict
from lib.feedasmodule.feedas_import import *
from lib.requestlib.request_import import *

class TestBesTermFeature(FeedAsCase):
    """
    TestBesFeature
    """
    OWNER = "wangwenjing05"
    RESTART = False
    quick = []
    slow = []
    ignorelist = ['ALL']

    def setUp(self):
        """common config"""
        request = Request1249()
        self.t.feedas.setConfsValue("imas_tester", **request.get())
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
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
                "gid_conf[gid=1].stra_desc[name=smart_bid].plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)
        confdict = {"DYNC_bes_media_info":"1",
                    "DYNC_add_bes_field":"1",
                    "DYNC_monitor_url_add_media_id": "1",
                    "DYNC_notice_add_tu_appsid_fix": "1",
                    "DYNC_enable_repair_video_tag": "1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_fix_forum_feas": "1",
                    "DYNC_bes_smart_bid_fix": "1",
                    "DYNC_bes_media_info": "1",
                    "DYNC_ocpc_first_level_request_feedroiq": "1",
                    "DYNC_add_bes_related_field":"1"}

        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")


    def test_interested_term(self):
        """
        test_tu_and_app_info
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        #wosid=1 ios, wosid=2, android; 
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei) 

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_interested_term_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_term_log", "1")
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")


        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "clks_pattern": "1:0:1:0", \
                    "main_interest_2day": "啥时解封", \
                    "general_interest_2day": "啥时解封", \
                    "main_interest_7day": "物资久等", \
                    "general_interest_7day": "物资久等", \
                    "main_interest_14day": "决战叮咚", \
                    "general_interest_14day": "决战叮咚", \
                    "main_interest_30day": "居家办公", \
                    "general_interest_30day": "居家办公"
                }
        }


        xboxData2 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "clks_pattern":"2:0:2:0", \
                    "main_interest_2day": "啥时解封?", \
                    "general_interest_2day": "啥时解封?", \
                    "main_interest_7day": "物资久等?", \
                    "general_interest_7day": "物资久等?", \
                    "main_interest_14day": "决战叮咚?", \
                    "general_interest_14day": "决战叮咚?", \
                    "main_interest_30day": "居家办公?", \
                    "general_interest_30day": "居家办公?"
                }
        }

        xboxInfo = [xboxData1, xboxData2]
        mapperdata.setBesInterestedTerm_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11},
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2, "bid":2000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 22},
                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 33},
                {"idea_id":4444, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":1, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 44},
                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":5, "bid":3000, \
                 "ad_type":5, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3,
                 "media_category": 44}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        checkDbLogExprLogic("bes interested term add [bes] xbox key. " \
                "imei [imei_123], imei_md5 [d1ce3806f32dd1a989b3f79152c55bfd]")()
        checkDbLogExprLogic("bes interested term add [mtj] xbox key. " \
                "mob_ecrypted_cuid [A377367517B4C7570DE8A5B1EB191DD2]")()
        checkDbLogExprLogic("bes interested term  result, clks_pattern_bes[1:0:1:0], " \
            "main_interest_2day_bes[啥时\u0001解封],general_interest_2day_bes[啥时\u0001解封], " \
            "main_interest_7day_bes[物资\u0001久等], general_interest_7day_bes[物资\u0001久等]," \
            "main_interest_14day_bes[决战\u0001叮咚], general_interest_14day_bes[决战\u0001叮咚], " \
            "main_interest_30day_bes[居家\u0001办公],general_interest_30day_bes[居家\u0001办公]")()

        checkDbLogExprLogic("bes interested term  result, clks_pattern_mtj[2:0:2:0], " \
        "main_interest_2day_mtj[啥时\u0001解封?],general_interest_2day_mtj[啥时\u0001解封?], " \
        "main_interest_7day_mtj[物资\u0001久等?], general_interest_7day_mtj[物资\u0001久等?]," \
        "main_interest_14day_mtj[决战\u0001叮咚?], general_interest_14day_mtj[决战\u0001叮咚?], " \
        "main_interest_30day_mtj[居家\u0001办公?],general_interest_30day_mtj[居家\u0001办公?]")()

        checkDbLogExprLogic("get_clks_pattern_bes [1:0:1:0]")()
        checkDbLogExprLogic("get_main_interest_2day_bes [啥时\u0001解封]")()
        checkDbLogExprLogic("get_general_interest_2day_bes [啥时\u0001解封]")()
        checkDbLogExprLogic("get_main_interest_7day_bes [物资\u0001久等]")()
        checkDbLogExprLogic("get_general_interest_7day_bes [物资\u0001久等]")()
        checkDbLogExprLogic("get_main_interest_14day_bes [决战\u0001叮咚]")()
        checkDbLogExprLogic("get_general_interest_14day_bes [决战\u0001叮咚]")()
        checkDbLogExprLogic("get_main_interest_30day_bes [居家\u0001办公]")()
        checkDbLogExprLogic("get_general_interest_30day_bes [居家\u0001办公]")()

        checkDbLogExprLogic("get_clks_pattern_mtj [2:0:2:0]")()
        checkDbLogExprLogic("get_main_interest_2day_mtj [啥时\u0001解封?]")()
        checkDbLogExprLogic("get_general_interest_2day_mtj [啥时\u0001解封?]")()
        checkDbLogExprLogic("get_main_interest_7day_mtj [物资\u0001久等?]")()
        checkDbLogExprLogic("get_general_interest_7day_mtj [物资\u0001久等?]")()
        checkDbLogExprLogic("get_main_interest_14day_mtj [决战\u0001叮咚?]")()
        checkDbLogExprLogic("get_general_interest_14day_mtj [决战\u0001叮咚?]")()
        checkDbLogExprLogic("get_main_interest_30day_mtj [居家\u0001办公?]")()
        checkDbLogExprLogic("get_general_interest_30day_mtj [居家\u0001办公?]")()

        checkDbLogExprLogic("bes_term set asplog: bes_interests[1:0:1:0|啥时\u0001解封|"\
                "啥时\u0001解封|物资\u0001久等|物资\u0001久等|决战\u0001叮咚|决战\u0001叮咚|"\
                "居家\u0001办公|居家\u0001办公],mtj_interests[2:0:2:0|啥时\u0001解封?|"\
                "决战\u0001叮咚?|居家\u0001办公?|居家\u0001办公?]")()


    def test_ad_devid_matched_term(self):
        """
        test_ad_devid_matched_term
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
                "{\"key\":\"device_id_type\",\"value\":\"imei\"},"
                "{\"key\":\"imei_md5\",\"value\":\"android_imei_md5_123\"},"
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ad_devid_matched_term_request", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "ad_devid_matched_term_xbox_name", "ad-devid-matched-term")
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")


        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "matched_term_2day_bes": "啥时解封", \
                    "matched_term_7day_bes": "物资久等", \
                    "matched_term_14day_bes": "决战叮咚", \
                    "matched_term_30day_bes": "居家办公", \
                    "matched_term_2day_mtj": "啥时解封?", \
                    "matched_term_7day_mtj": "物资久等?", \
                    "matched_term_14day_mtj": "决战叮咚?", \
                    "matched_term_30day_mtj": "居家办公?"
                }
        }

        xboxData2 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "matched_term_2day_bes": "啥时解封!", \
                    "matched_term_7day_bes": "物资久等!", \
                    "matched_term_14day_bes": "决战叮咚!", \
                    "matched_term_30day_bes": "居家办公!", \
                    "matched_term_2day_mtj": "啥时解封...", \
                    "matched_term_7day_mtj": "物资久等...", \
                    "matched_term_14day_mtj": "决战叮咚...", \
                    "matched_term_30day_mtj": "居家办公..."
                }
        }

        xboxInfo = [xboxData1, xboxData2, xboxData1, xboxData2, xboxData1 ]
        mapperdata.setAdDevIdMatchedTerm_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11, "title":"title1"},
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2, "bid":2000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 22, "title":"title2"},
                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 33, "title":"title3"},
                {"idea_id":4444, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":1, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 44, "title":"title4"},
                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":5, "bid":3000, \
                 "ad_type":5, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3,
                 "media_category": 44, "title":"title5"}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 
        self.t.feedas.restart()
        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        checkDbLogExprLogic("ad devid matched term add xbox key. title [title1], " \
                "idfa [imei_123], idfa_md5 [d1ce3806f32dd1a989b3f79152c55bfd]")()
        checkDbLogExprLogic("ad devid matched term result, title [title1], "
            "matched_term_2day_bes [啥时\u0001解封], matched_term_7day_bes [物资\u0001久等], "
            "matched_term_14day_bes [决战\u0001叮咚], matched_term_30day_bes [居家\u0001办公], "
            "matched_term_2day_mtj [啥时\u0001解封?], matched_term_7day_mtj [物资\u0001久等?], "
            "matched_term_14day_mtj [决战\u0001叮咚?], matched_term_30day_mtj [居家\u0001办公?]")()
        checkDbLogExprLogic("add ad_devid_matched_term_len monitor: [5]")()

        checkDbLogExprLogic("get_matched_term_2day_bes [啥时\u0001解封]")()
        checkDbLogExprLogic("get_matched_term_2day_mtj [啥时\u0001解封?]")()
        checkDbLogExprLogic("get_matched_term_7day_bes [物资\u0001久等]")()
        checkDbLogExprLogic("get_matched_term_7day_mtj [物资\u0001久等?]")()
        checkDbLogExprLogic("get_matched_term_14day_bes [决战\u0001叮咚]")()
        checkDbLogExprLogic("get_matched_term_14day_mtj [决战\u0001叮咚?]")()
        checkDbLogExprLogic("get_matched_term_30day_bes [居家\u0001办公]")()
        checkDbLogExprLogic("get_matched_term_30day_mtj [居家\u0001办公?]")()



    def test_ad_devid_matched_term_cuid(self):
        """
        test_ad_devid_matched_term key is cuid
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ad_devid_matched_term_request", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "ad_devid_matched_term_xbox_name", "ad-devid-matched-term")
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")


        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "matched_term_2day_bes": "啥时解封", \
                    "matched_term_7day_bes": "物资久等", \
                    "matched_term_14day_bes": "决战叮咚", \
                    "matched_term_30day_bes": "居家办公", \
                    "matched_term_2day_mtj": "啥时解封?", \
                    "matched_term_7day_mtj": "物资久等?", \
                    "matched_term_14day_mtj": "决战叮咚?", \
                    "matched_term_30day_mtj": "居家办公?"
                }
        }

        xboxData2 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "matched_term_2day_bes": "啥时解封!", \
                    "matched_term_7day_bes": "物资久等!", \
                    "matched_term_14day_bes": "决战叮咚!", \
                    "matched_term_30day_bes": "居家办公!", \
                    "matched_term_2day_mtj": "啥时解封...", \
                    "matched_term_7day_mtj": "物资久等...", \
                    "matched_term_14day_mtj": "决战叮咚...", \
                    "matched_term_30day_mtj": "居家办公..."
                }
        }

        xboxInfo = [xboxData1, xboxData2, xboxData1, xboxData2, xboxData1 ]
        mapperdata.setAdDevIdMatchedTerm_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11, "title":"title1"},
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2, "bid":2000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 22, "title":"title2"},
                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 33, "title":"title3"},
                {"idea_id":4444, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":1, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 44, "title":"title4"},
                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":5, "bid":3000, \
                 "ad_type":5, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3,
                 "media_category": 44, "title":"title5"}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 
        self.t.feedas.restart()
        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        checkDbLogExprLogic("ad devid matched term add xbox key. title [title1], " \
                "mob_ecrypted_cuid [A377367517B4C7570DE8A5B1EB191DD2]")()
        checkDbLogExprLogic("ad devid matched term result, title [title1], "
            "matched_term_2day_bes [啥时\u0001解封], matched_term_7day_bes [物资\u0001久等], "
            "matched_term_14day_bes [决战\u0001叮咚], matched_term_30day_bes [居家\u0001办公], "
            "matched_term_2day_mtj [啥时\u0001解封?], matched_term_7day_mtj [物资\u0001久等?], "
            "matched_term_14day_mtj [决战\u0001叮咚?], matched_term_30day_mtj [居家\u0001办公?]")()
        checkDbLogExprLogic("add ad_devid_matched_term_len monitor: [5]")()

        checkDbLogExprLogic("get_matched_term_2day_bes [啥时\u0001解封]")()
        checkDbLogExprLogic("get_matched_term_2day_mtj [啥时\u0001解封?]")()
        checkDbLogExprLogic("get_matched_term_7day_bes [物资\u0001久等]")()
        checkDbLogExprLogic("get_matched_term_7day_mtj [物资\u0001久等?]")()
        checkDbLogExprLogic("get_matched_term_14day_bes [决战\u0001叮咚]")()
        checkDbLogExprLogic("get_matched_term_14day_mtj [决战\u0001叮咚?]")()
        checkDbLogExprLogic("get_matched_term_30day_bes [居家\u0001办公]")()
        checkDbLogExprLogic("get_matched_term_30day_mtj [居家\u0001办公?]")()

    def test_sdk_feature(self):
        """
        test sdk field raw feature and novel feature
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"},"
                "{\"key\":\"bes_arti_ctnts_l1\",\"value\":\"cntnts_l1_test\"},"
                "{\"key\":\"bes_arti_ctnts_l2\",\"value\":\"cntnts_l2_test\"},"
                "{\"key\":\"bes_arti_chptr_num\",\"value\":\"1300\"},"
                "{\"key\":\"bes_arti_series_stat\",\"value\":\"1\"},"
                "{\"key\":\"user_info_gender\",\"value\":\"2\"},"
                "{\"key\":\"user_info_fav_book\",\"value\":\"fav_book_test\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2", 
            "adx_req_trans":"{\"id\":\"123\",\"mobile\": {"
                            "\"pure_mode\": 1, \"carrier_id\":\"carrier_id_test\","
                            "\"total_device_memory_mb\": 11111, \"device_memory_size\": 888,"
                            "\"screen_element_density\": 3.5}}"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")


        confdict= {"DYNC_seperate_roiq_model": "1",
                   "DYNC_parse_sdk_fields_to_asplog": "1",
                   "DYNC_add_adx_trans": "1" }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11, "title":"title1"},
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2, "bid":2000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 22, "title":"title2"},
                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 33, "title":"title3"},
                {"idea_id":4444, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":1, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 44, "title":"title4"},
                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":5, "bid":3000, \
                 "ad_type":5, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3,
                 "media_category": 44, "title":"title5"}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 
        self.t.feedas.restart()
        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))


        checkDbLogExprLogic("get contents_level1[cntnts_l1_test]")()
        checkDbLogExprLogic("get contents_level2[cntnts_l2_test]")()
        checkDbLogExprLogic("get user_info_fav_book[fav_book_test]")()
        checkDbLogExprLogic("get carrier_id raw [carrier_id_test]")()
        checkDbLogExprLogic("get left_memory_size raw [888]")()
        reverse_checkDbLogExprLogic("get left_memory_size ori")()
        checkDbLogExprLogic("get device_memory_size raw [11111]")()
        reverse_checkDbLogExprLogic("get device_memory_size ori")()
        checkDbLogExprLogic("get screen_density raw [3.500000]")()
        reverse_checkDbLogExprLogic("get screen_density ori")()


    def test_mobile_operator(self):
        """
        test sdk field raw feature and novel feature
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"},"
                "{\"key\":\"bes_arti_ctnts_l1\",\"value\":\"cntnts_l1_test\"},"
                "{\"key\":\"bes_arti_ctnts_l2\",\"value\":\"cntnts_l2_test\"},"
                "{\"key\":\"bes_arti_chptr_num\",\"value\":\"1300\"},"
                "{\"key\":\"bes_arti_series_stat\",\"value\":\"1\"},"
                "{\"key\":\"user_info_gender\",\"value\":\"2\"},"
                "{\"key\":\"user_info_fav_book\",\"value\":\"fav_book_test\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2", 
            "adx_req_trans":"{\"id\":\"123\",\"mobile\": {"
                            "\"pure_mode\": 1, \"carrier_id\":\"carrier_id_test\","
                            "\"total_device_memory_mb\": 11111, \"device_memory_size\": 888,"
                            "\"screen_element_density\": 3.5, \"isp_id\": 1}}"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_operator", "1")
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")


        confdict= {"DYNC_seperate_roiq_model": "1",
                   "DYNC_parse_sdk_fields_to_asplog": "1",
                   "DYNC_add_adx_trans": "1" }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11, "title":"title1"},
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2, "bid":2000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 22, "title":"title2"},
                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 33, "title":"title3"},
                {"idea_id":4444, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":1, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 44, "title":"title4"},
                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":5, "bid":3000, \
                 "ad_type":5, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3,
                 "media_category": 44, "title":"title5"}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 
        self.t.feedas.restart()
        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))


        checkDbLogExprLogic("get contents_level1[cntnts_l1_test]")()
        checkDbLogExprLogic("get contents_level2[cntnts_l2_test]")()
        checkDbLogExprLogic("get user_info_fav_book[fav_book_test]")()
        checkDbLogExprLogic("get carrier_id raw [carrier_id_test]")()
        checkDbLogExprLogic("get left_memory_size raw [888]")()
        reverse_checkDbLogExprLogic("get left_memory_size ori")()
        checkDbLogExprLogic("get device_memory_size raw [11111]")()
        reverse_checkDbLogExprLogic("get device_memory_size ori")()
        checkDbLogExprLogic("get screen_density raw [3.500000]")()
        reverse_checkDbLogExprLogic("get screen_density ori")()
        checkDbLogExprLogic("get_bes_operator isp_id [1]")()


    def test_bes_trade_game_profile(self):
        """
        test_bes_trade_game_profile_xbox
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        #wosid=1 ios, wosid=2, android; 
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei) 

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_game_profile_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")


        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "game_query_profile": "六一解封", \
                    "game_title_profile": "卸载叮咚", \
                    "gt_game_profile": "退出团购", \
                    "game_tag_profile": "厨房封锅", \
                    "mtj_title_profile": "外卖上门", \
                    "entity_profile": "奶茶难抢", \
                    "tieba_profile": "核酸排队", \
                    "game_attention": "欢度端午"
                }
        }


        xboxInfo = [xboxData1]
        mapperdata.setBesTradeGameProfile_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11},
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2, "bid":2000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 22},
                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 33},
                {"idea_id":4444, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":1, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 44},
                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":5, "bid":3000, \
                 "ad_type":5, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3,
                 "media_category": 44}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        checkDbLogExprLogic("bes_trade_game_profile add device_id key is : imei_123")()
        checkDbLogExprLogic("bes trade game profile result, game_query_profile[六一解封], " \
            "game_title_profile[卸载叮咚],game_gt_profile[退出团购], " \
            "game_tag_profile[厨房封锅], game_mtj_title_profile[外卖上门]," \
            "game_entity_profile[奶茶难抢], game_tieba_profile[核酸排队], " \
            "game_attention[欢度端午]")()

        checkDbLogExprLogic("get_bes_game_query_profile [六一解封]")()
        checkDbLogExprLogic("get_bes_game_title_profile [卸载叮咚]")()
        checkDbLogExprLogic("get_bes_game_gt_profile [退出团购]")()
        checkDbLogExprLogic("get_bes_game_tag_profile [厨房封锅]")()
        checkDbLogExprLogic("get_bes_game_mtj_title_profile [外卖上门]")()
        checkDbLogExprLogic("get_bes_game_entity_profile [奶茶难抢]")()
        checkDbLogExprLogic("get_bes_game_tieba_profile [核酸排队]")()
        checkDbLogExprLogic("get_bes_game_attention [欢度端午]")()


    def test_lpsdktime_predictor(self):
        """
        test_lpsdktime_predictor
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        #wosid=1 ios, wosid=2, android; 
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei) 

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
                "status":"0",
                "result_status":"0",
                "result":{
                    "cmatch_lptime_profile": "672:1", \
                    "mt_id_lptime_profile": "16513:1", \
                    "rank_lptime_profile": "2:1", \
                    "word_lptime_profile": "厨房封锅:1", \
                    "winfoid_lptime_profile": "1234556:22", \
                    "userid_lptime_profile": "111111:2", \
                    "brand_lptime_profile": "核酸排队:2", \
                    "company_lptime_profile": "百度公司:1",\
                    "trans_type_lptime_profile": "3:11", \
                    "query_lptime_profile": "卸载叮咚:12", \
                    "title_lptime_profile": "退出团购:2", \
                    "bidword_lptime_profile": "厨房封锅:3", \
                    "trade1_lptime_profile": "电商:1", \
                    "trade2_lptime_profile": "淘宝:2", \
                    "unitid_lptime_profile": "123:10", \
                    "atid_lptime_profile": "2:3", \
                    "wnettype_lptime_profile": "4:10", \
                    "mining_type_lptime_profile": "41:10", \
                    "feed_csid_lptime_profile": "-", \
                    "video_id_lptime_profile": "-", \
                    "program_adv_flag_lptime_profile": "-", \
                    "feed_virtual_mt_ids_lptime_profile": "-", \
                    "feed_ad_entity_tag_lptime_profile": "小红书:10", \
                    "at_flag_lptime_profile": "2:111", \
                    "adv_nst_info_lptime_profile": "-"
                }
        }


        xboxInfo = [xboxData1]
        mapperdata.setBesLpSdkTimeProfile_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11},
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2, "bid":2000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 22},
                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 33},
                {"idea_id":4444, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":1, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 44},
                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":5, "bid":3000, \
                 "ad_type":5, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3,
                 "media_category": 44}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        checkDbLogExprLogic("bes_lp_sdktime_profile key is : [imei_123]")()
        checkDbLogExprLogic("xbox bes_lp_sdktime_profile add key_size[1]")()


        exp_str = "bes trade lptime profile result, bes_lptime_cmatch_profile[672:1], bes_lptime_mtid_profile[16513:1]," \
                "bes_lptime_userid_profile[111111:2], bes_lptime_company_profile[百度公司:1], bes_lptime_brand_profile[核酸排队:2]," \
                "bes_lptime_transtype_profile[3:11], bes_lptime_title_profile[退出团购:2], bes_lptime_wnettype_profile[4:10], bes_lptime_atflag_profile[2:111]"


        checkDbLogExprLogic(exp_str)()

        checkDbLogExprLogic("get_bes_lptime_cmatch_profile [672:1]")()
        checkDbLogExprLogic("get_bes_lptime_mtid_profile [16513:1]")()
        checkDbLogExprLogic("get_bes_lptime_userid_profile [111111:2]")()
        checkDbLogExprLogic("get_bes_lptime_company_profile [百度公司:1]")()
        checkDbLogExprLogic("get_bes_lptime_brand_profile [核酸排队:2]")()
        checkDbLogExprLogic("get_bes_lptime_transtype_profile [3:11]")()
        checkDbLogExprLogic("get_bes_lptime_title_profile [退出团购:2]")()
        checkDbLogExprLogic("get_bes_lptime_wnettype_profile [4:10]")()
        checkDbLogExprLogic("get_bes_lptime_atflag_profile [2:111]")()


    def test_bes_cuidbook(self):
        """
        test_bes_cuidbook
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        #wosid=1 ios, wosid=2, android; 
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei) 

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_seperate_roiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_cuidbook", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_game_category", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_cuidbook_xbox", "1")
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")


        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "game_pay_name": "王者荣耀#雷霆战机", \
                    "game_pay_name_count": "2", \
                    "game_pay_name_value": "100", \
                    "game_pay_category": "策略游戏#战斗游戏", \
                    "game_clk_name": "英雄联盟", \
                    "game_clk_name_count": "40", \
                    "game_clk_category": "战斗游戏", \
                    "game_activate_name": "欢乐斗地主",\
                    "game_activate_name_count": "40", \
                    "game_activate_category": "休闲游戏", \
                    "game_query_name": "象棋", \
                    "game_query_name_count": "10", \
                    "game_query_category": "益智游戏#休闲游戏", \
                    "game_applist_name_install_longdays": "象棋#大乐斗", \
                    "game_applist_name_install_longdays_count": "123", \
                    "game_applist_category_install_longdays": "战斗游戏#策略游戏#多人游戏", \
                    "game_ry_fh_game_label_weight_longdays": "4:10"
                }
        }

        xboxInfo = [xboxData1]
        mapperdata.setBesCuidbook_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":4004, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11},
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":4005, "bid":2000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 22},
                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 33},
                {"idea_id":4444, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":1, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 44},
                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":5, "bid":3000, \
                 "ad_type":5, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3,
                 "media_category": 44}
        ]

        game_category_dict = GameCategoryDict()
        game_category_dict.append(
            **{"user_id": "4004", "game_category": "仙侠游戏"})
        game_category_dict.append(
            **{"user_id": "4005", "game_category": "其他游戏"})
        game_category_dict.append(
            **{"user_id": "4008", "game_category": "传奇游戏"})
        self.t.feedas.setReloadFile(GameCategoryDict, game_category_dict)

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.feedas.restart()
        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        checkDbLogExprLogic("bes_cuidbook key is : [A377367517B4C7570DE8A5B1EB191DD2]")()
        checkDbLogExprLogic("xbox bes_cuidbook add key_size[1]")()

        exp_str = "bes cuidbook result, bes_game_pay_name[王者荣耀#雷霆战机], bes_game_pay_name_count[2], "\
                  "bes_game_pay_name_value[100], bes_game_pay_category[策略游戏#战斗游戏], bes_game_clk_name[英雄联盟], "\
                  "bes_game_clk_name_count[40], bes_game_clk_category[战斗游戏], bes_game_activate_name[欢乐斗地主], "\
                  "bes_game_activate_name_count[40], bes_game_activate_category[休闲游戏], "\
                  "bes_game_query_name[象棋], bes_game_query_name_count[10], "\
                  "bes_game_query_category[益智游戏#休闲游戏], bes_game_applist_name_install_longdays[象棋#大乐斗], "\
                  "bes_game_applist_name_install_longdays_count[123], "\
                  "bes_game_applist_category_install_longdays[战斗游戏#策略游戏#多人游戏], "\
                  "bes_game_ry_fh_game_label_weight_longdays[4:10]"

        checkDbLogExprLogic(exp_str)()

        checkDbLogExprLogic("bes_game_pay_name[王者荣耀#雷霆战机]")()
        checkDbLogExprLogic("bes_game_pay_name_count[2]")()
        checkDbLogExprLogic("bes_game_pay_name_value[100]")()
        checkDbLogExprLogic("bes_game_pay_category[策略游戏#战斗游戏]")()
        checkDbLogExprLogic("bes_game_clk_name[英雄联盟]")()
        checkDbLogExprLogic("bes_game_clk_name_count[40]")()
        checkDbLogExprLogic("bes_game_clk_category[战斗游戏]")()
        checkDbLogExprLogic("bes_game_activate_name[欢乐斗地主]")()
        checkDbLogExprLogic("bes_game_activate_name_count[40]")()
        checkDbLogExprLogic("bes_game_activate_category[休闲游戏]")()
        checkDbLogExprLogic("bes_game_query_name[象棋]")()
        checkDbLogExprLogic("bes_game_query_name_count[10]")()
        checkDbLogExprLogic("bes_game_query_category[益智游戏#休闲游戏]")()
        checkDbLogExprLogic("bes_game_applist_name_install_longdays[象棋#大乐斗]")()
        checkDbLogExprLogic("bes_game_applist_name_install_longdays_count[123]")()
        checkDbLogExprLogic("bes_game_applist_category_install_longdays[战斗游戏#策略游戏#多人游戏]")()
        checkDbLogExprLogic("bes_game_ry_fh_game_label_weight_longdays[4:10]")()

        checkDbLogExprLogic("seek_game_category_dict: user_id[4004], game_category[仙侠游戏]")()
        checkDbLogExprLogic("seek_game_category_dict: user_id[4005], game_category[其他游戏]")()

        checkDbLogExprLogic("get_game_pay_name [王者荣耀#雷霆战机]")()
        checkDbLogExprLogic("get_game_pay_name_count [2]")()
        checkDbLogExprLogic("get_game_pay_name_value [100]")()
        checkDbLogExprLogic("get_game_pay_category [策略游戏#战斗游戏]")()
        checkDbLogExprLogic("get_game_clk_name [英雄联盟]")()
        checkDbLogExprLogic("get_game_clk_name_count [40]")()
        checkDbLogExprLogic("get_game_clk_category [战斗游戏]")()
        checkDbLogExprLogic("get_game_activate_name [欢乐斗地主]")()
        checkDbLogExprLogic("get_game_activate_name_count [40]")()
        checkDbLogExprLogic("get_game_activate_category [休闲游戏]")()
        checkDbLogExprLogic("get_game_query_name [象棋]")()
        checkDbLogExprLogic("get_game_query_name_count [10]")()
        checkDbLogExprLogic("get_game_query_category [益智游戏#休闲游戏]")()
        checkDbLogExprLogic("get_game_applist_name_install_longdays [象棋#大乐斗]")()
        checkDbLogExprLogic("get_game_applist_name_install_longdays_count [123]")()
        checkDbLogExprLogic("get_game_applist_category_install_longdays [战斗游戏#策略游戏#多人游戏]")()
        checkDbLogExprLogic("get_game_ry_fh_game_label_weight_longdays [4:10]")()
        checkDbLogExprLogic("get_game_category [仙侠游戏]")()
        checkDbLogExprLogic("get_game_category [其他游戏]")()


    def test_bes_at_cuidbook(self):
        """
        test_bes_cuidbook all trade
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        #wosid=1 ios, wosid=2, android; 
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei) 

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_seperate_roiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_at_cuidbook", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_qimao_competitor_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ad_entity", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_dxd_query_etc_log", "1")
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")

        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "pay_name": "王者荣耀#雷霆战机", \
                    "pay_name_count": "2", \
                    "pay_category": "策略游戏#战斗游戏", \
                    "pay_name_value": "100", \
                    "clk_name": "王者荣耀#雷霆战机55", \
                    "clk_name_count": "100", \
                    "clk_category": "策略游戏", \
                    "active_name": "王者荣耀#雷霆战机66", \
                    "active_name_count": "80", \
                    "active_category": "策略游戏", \
                    "query_name": "啥游戏", \
                    "query_name_count": "4", \
                    "query_name_category": "战斗#策略", \
                    "game_applist_name_install_longdays": "消消乐", \
                    "game_applist_name_install_longdays_count": "7", \
                    "game_applist_category_install_longdays": "战斗", \
                    "game_model_result_mohuan": "0", \
                    "game_model_result_xianxia": "1", \
                    "game_model_result_buyu": "2", \
                    "game_model_result_celv": "3", \
                    "game_model_result_chuanqi": "4", \
                    "game_ry_fh_game_label_weight_longdays": "0:123", \
                    "game_ry1q2q_pay_level_longdays": "战斗", \
                    "game_gdt_result_pay_label_months": "1", \
                    "game_gdt_result_pay_class_months": "欢乐游戏#棋牌游戏", \
                    "game_name_app_stay_times": "消消乐", \
                    "game_name_app_stay_times_count": "10", \
                    "game_cate_app_stay_times": "策略", \
                    "game_name_app_start_up": "养了个样", \
                    "game_name_app_start_up_count": "5", \
                    "game_cate_app_start_up": "娱乐", \
                    "game_sdk_total_profile": "A:B", \
                    "game_sdk_cmatch_profile": "A:C", \
                    "game_sdk_trade_profile": "A:D", \
                    "game_sdk_brand_profile": "A:E", \
                    "game_sdk_apppkg_profile": "A:F", \
                    "game_sdk_gamename_profile": "A:G", \
                    "game_sdk_gametag_profile": "A:L", \
                    "commerce_pay_name": "京东", \
                    "commerce_pay_name_count": "111", \
                    "commerce_pay_category": "电商", \
                    "commerce_collect_name": "拼多多", \
                    "commerce_collect_name_count": "112", \
                    "commerce_collect_category": "生活", \
                    "commerce_add_name": "淘宝", \
                    "commerce_add_name_count": "113", \
                    "commerce_add_category": "家具", \
                    "novel_diaoqi_category": "逃跑1", \
                    "novel_diaoqi_category_count": "10", \
                    "novel_fans_category": "逃跑2", \
                    "novel_fans_category_count": "逃跑3", \
                    "novel_read_name": "逃跑4", \
                    "novel_read_name_count": "5", \
                    "novel_read_category": "逃跑6", \
                    "ad_entity_category": "-", \
                    "qimao_fea0": "q1", \
                    "qimao_fea1": "q2", \
                    "qimao_fea2": "q3", \
                    "qimao_fea3": "q4", \
                    "commerce_pay_name": "京东1#京东2", \
                    "commerce_pay_name_count": "477", \
                    "commerce_pay_category": "生活用品", \
                    "commerce_collect_name": "淘宝", \
                    "commerce_collect_name_count": "774", \
                    "commerce_collect_category": "用品生活", \
                    "commerce_add_name": "汪汪汪", \
                    "commerce_add_name_count": "888", \
                    "commerce_add_category": "中国红"
                }
        }

        xboxData2 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ad_entity_category": "逃跑7"
                }
        }

        xboxInfo = [xboxData1]
        mapperdata.setBesAtCuidbook_MapperData(len(xboxInfo), xboxInfo)
        xboxInfo2 = [xboxData2]
        mapperdata.setBesAdEntity_MapperData(len(xboxInfo2), xboxInfo2)
        self.t.xboxstub.setMapper(mapperdata)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":4004, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.feedas.restart()
        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        checkDbLogExprLogic("bes_at_cuidbook key is : [A377367517B4C7570DE8A5B1EB191DD2]")()
        checkDbLogExprLogic("xbox bes_at_cuidbook add key_size[1]")()

        exp_str = "bes all trade cuidbook result, pay_name[王者荣耀#雷霆战机], "\
                    "pay_category[策略游戏#战斗游戏], "\
                    "clk_name[王者荣耀#雷霆战机55], "\
                    "clk_name_count[100], "\
                    "clk_category[策略游戏], "\
                    "active_name[王者荣耀#雷霆战机66], "\
                    "active_name_count[80], "\
                    "active_category[策略游戏], "\
                    "query_name[啥游戏], "\
                    "query_name_count[4], "\
                    "query_name_category[战斗#策略], "\
                    "game_applist_name_install_longdays[消消乐], "\
                    "game_applist_category_install_longdays[战斗], "\
                    "game_ry_fh_game_label_weight_longdays[0:123], "\
                    "game_gdt_result_pay_label_months[1], "\
                    "game_gdt_result_pay_class_months[欢乐游戏#棋牌游戏], "\
                    "game_name_app_stay_times[消消乐], "\
                    "game_name_app_stay_times_count[10], "\
                    "game_cate_app_stay_times[策略], " \
                    "game_name_app_start_up[养了个样], "\
                    "game_name_app_start_up_count[5], "\
                    "game_cate_app_start_up[娱乐], "\
                    "game_sdk_total_profile[A:B], "\
                    "game_sdk_cmatch_profile[A:C], "\
                    "game_sdk_trade_profile[A:D], "\
                    "game_sdk_brand_profile[A:E], "\
                    "game_sdk_apppkg_profile[A:F], "\
                    "game_sdk_gamename_profile[A:G], "\
                    "game_sdk_gametag_profile[A:L], "\
                    "qimao_fea0[q1], "\
                    "qimao_fea1[q2], "\
                    "qimao_fea2[q3], "\
                    "qimao_fea3[q4], "\
                    "commerce_pay_name[京东1#京东2], "\
                    "commerce_pay_name_count[477], "\
                    "commerce_pay_category[生活用品], "\
                    "commerce_collect_name[淘宝], "\
                    "commerce_collect_name_count[774], "\
                    "commerce_collect_category[用品生活], "\
                    "commerce_add_name[汪汪汪], "\
                    "commerce_add_name_count[888], "\
                    "commerce_add_category[中国红]"

        # xbox check
        checkDbLogExprLogic(exp_str)()
        checkDbLogExprLogic("pay_name[王者荣耀#雷霆战机]")()
        checkDbLogExprLogic("pay_category[策略游戏#战斗游戏]")()
        checkDbLogExprLogic("clk_name[王者荣耀#雷霆战机55]")()
        checkDbLogExprLogic("clk_name_count[100]")()
        checkDbLogExprLogic("clk_category[策略游戏]")()
        checkDbLogExprLogic("active_name[王者荣耀#雷霆战机66]")()
        checkDbLogExprLogic("active_name_count[80]")()
        checkDbLogExprLogic("active_category[策略游戏]")()
        checkDbLogExprLogic("query_name[啥游戏]")()
        checkDbLogExprLogic("query_name_count[4]")()
        checkDbLogExprLogic("query_name_category[战斗#策略]")()
        checkDbLogExprLogic("game_applist_name_install_longdays[消消乐]")()
        checkDbLogExprLogic("game_applist_category_install_longdays[战斗]")()
        checkDbLogExprLogic("game_ry_fh_game_label_weight_longdays[0:123]")()
        checkDbLogExprLogic("game_gdt_result_pay_label_months[1]")()
        checkDbLogExprLogic("game_gdt_result_pay_class_months[欢乐游戏#棋牌游戏]")()
        checkDbLogExprLogic("game_name_app_stay_times[消消乐]")()
        checkDbLogExprLogic("game_name_app_stay_times_count[10]")()
        checkDbLogExprLogic("game_cate_app_stay_times[策略]")()
        checkDbLogExprLogic("game_name_app_start_up[养了个样]")()
        checkDbLogExprLogic("game_name_app_start_up_count[5]")()
        checkDbLogExprLogic("game_cate_app_start_up[娱乐]")()
        checkDbLogExprLogic("game_sdk_total_profile[A:B]")()
        checkDbLogExprLogic("game_sdk_cmatch_profile[A:C]")()
        checkDbLogExprLogic("game_sdk_trade_profile[A:D]")()
        checkDbLogExprLogic("game_sdk_brand_profile[A:E]")()
        checkDbLogExprLogic("game_sdk_apppkg_profile[A:F]")()
        checkDbLogExprLogic("game_sdk_gamename_profile[A:G]")()
        checkDbLogExprLogic("game_sdk_gametag_profile[A:L]")()
        checkDbLogExprLogic("qimao_fea0[q1]")()
        checkDbLogExprLogic("qimao_fea1[q2]")()
        checkDbLogExprLogic("qimao_fea2[q3]")()
        checkDbLogExprLogic("qimao_fea3[q4]")()
        checkDbLogExprLogic("commerce_pay_name[京东1#京东2]")()
        checkDbLogExprLogic("commerce_pay_name_count[477]")()
        checkDbLogExprLogic("commerce_pay_category[生活用品]")()
        checkDbLogExprLogic("commerce_collect_name[淘宝]")()
        checkDbLogExprLogic("commerce_collect_name_count[774]")()
        checkDbLogExprLogic("commerce_collect_category[用品生活]")()
        checkDbLogExprLogic("commerce_add_name[汪汪汪]")()
        checkDbLogExprLogic("commerce_add_name_count[888]")()
        checkDbLogExprLogic("commerce_add_category[中国红]")()

        # # 观星check
        checkDbLogExprLogic("get_game_pay_name [王者荣耀#雷霆战机]")()
        checkDbLogExprLogic("get_game_pay_category [策略游戏#战斗游戏]")()
        checkDbLogExprLogic("get_game_clk_name [王者荣耀#雷霆战机55]")()
        checkDbLogExprLogic("get_game_clk_name_count [100]")()
        checkDbLogExprLogic("get_game_clk_category [策略游戏]")()
        checkDbLogExprLogic("get_game_activate_name [王者荣耀#雷霆战机66]")()
        checkDbLogExprLogic("get_game_activate_name_count [80]")()
        checkDbLogExprLogic("get_game_activate_category [策略游戏]")()
        checkDbLogExprLogic("get_game_query_name [啥游戏]")()
        checkDbLogExprLogic("get_game_query_name_count [4]")()
        checkDbLogExprLogic("get_game_query_category [战斗#策略]")()
        checkDbLogExprLogic("get_game_applist_name_install_longdays [消消乐]")()
        checkDbLogExprLogic("get_game_applist_category_install_longdays [战斗]")()
        checkDbLogExprLogic("get_game_ry_fh_game_label_weight_longdays [0:123]")()
        checkDbLogExprLogic("get_game_gdt_result_pay_label_months [1]")()
        checkDbLogExprLogic("get_game_gdt_result_pay_class_months [欢乐游戏#棋牌游戏]")()
        checkDbLogExprLogic("get_game_name_app_stay_times [消消乐]")()
        checkDbLogExprLogic("get_game_name_app_stay_times_count [10]")()
        checkDbLogExprLogic("get_game_cate_app_stay_times [策略]")()
        checkDbLogExprLogic("get_game_name_app_start_up [养了个样]")()
        checkDbLogExprLogic("get_game_name_app_start_up_count [5]")()
        checkDbLogExprLogic("get_game_cate_app_start_up [娱乐]")()
        checkDbLogExprLogic("get_ad_entity_category []")()
        checkDbLogExprLogic("get_commerce_pay_name [京东1#京东2]")()
        checkDbLogExprLogic("get_commerce_pay_name_count [477]")()
        checkDbLogExprLogic("get_commerce_pay_category [生活用品]")()
        checkDbLogExprLogic("get_commerce_collect_name [淘宝]")()
        checkDbLogExprLogic("get_commerce_collect_name_count [774]")()
        checkDbLogExprLogic("get_commerce_collect_category [用品生活]")()
        checkDbLogExprLogic("get_commerce_add_name [汪汪汪]")()
        checkDbLogExprLogic("get_commerce_add_name_count [888]")()
        checkDbLogExprLogic("get_commerce_add_category [中国红]")()
        checkDbLogExprLogic("get_qimao_competitor_adcpm [q1]")()
        checkDbLogExprLogic("get_qimao_competitor_count [q2]")()
        checkDbLogExprLogic("get_qimao_competitor_brand_list [q3]")()
        checkDbLogExprLogic("get_qimao_competitor_term_list [q4]")()
        exp_str = "bes_cuidbook set asplog: [王者荣耀#雷霆战机||策略游戏#战斗游戏||2||"\
                "王者荣耀#雷霆战机55||策略游戏||100||王者荣耀#雷霆战机66||策略游戏||80||"\
                "啥游戏||战斗#策略||4||消消乐||0:123||1]"
        checkDbLogExprLogic(exp_str)()

    def test_bes_shop_tower(self):
        """
        test_bes_cuidbook all trade
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"d09479c2\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        #wosid=1 ios, wosid=2, android; 
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei) 

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_seperate_roiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besdeeproiq_flow_tower_tag", "1")
        
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")

        # confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        update = [
                {"idea_id":1115, "unit_id":111, "plan_id":11, "user_id":4004, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11, "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000}}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.feedas.restart()
        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        checkDbLogExprLogic("get_deep_level_transtype_flow_tag=[shop], app_sid=[d09479c2]")()


    def test_bes_excite_tower(self):
        """
        test_bes_cuidbook all trade
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"--\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        #wosid=1 ios, wosid=2, android; 
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei) 

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_seperate_roiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besdeeproiq_flow_tower_tag", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_excite_cmatchs", "908,794,973,1354,545")
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":4004, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.feedas.restart()
        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        checkDbLogExprLogic("get_deep_level_transtype_flow_tag=[545]")()
    
    def TestIsEarningOnline(self):
        """
        TestIsEarningOnline
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        #wosid=1 ios, wosid=2, android; 
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei) 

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
                "status":"0",
                "result_status":"0",
                "result":{
                    "cmatch_lptime_profile": "672:1", \
                    "mt_id_lptime_profile": "16513:1", \
                    "rank_lptime_profile": "2:1", \
                    "word_lptime_profile": "厨房封锅:1", \
                    "winfoid_lptime_profile": "1234556:22", \
                    "userid_lptime_profile": "111111:2", \
                    "brand_lptime_profile": "核酸排队:2", \
                    "company_lptime_profile": "百度公司:1",\
                    "trans_type_lptime_profile": "3:11", \
                    "query_lptime_profile": "卸载叮咚:12", \
                    "title_lptime_profile": "退出团购:2", \
                    "bidword_lptime_profile": "厨房封锅:3", \
                    "trade1_lptime_profile": "电商:1", \
                    "trade2_lptime_profile": "淘宝:2", \
                    "unitid_lptime_profile": "123:10", \
                    "atid_lptime_profile": "2:3", \
                    "wnettype_lptime_profile": "4:10", \
                    "mining_type_lptime_profile": "41:10", \
                    "feed_csid_lptime_profile": "-", \
                    "video_id_lptime_profile": "-", \
                    "program_adv_flag_lptime_profile": "-", \
                    "feed_virtual_mt_ids_lptime_profile": "-", \
                    "feed_ad_entity_tag_lptime_profile": "小红书:10", \
                    "at_flag_lptime_profile": "2:111", \
                    "adv_nst_info_lptime_profile": "-"
                }
        }


        xboxInfo = [xboxData1]
        mapperdata.setBesLpSdkTimeProfile_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        appsid_pay_categorize = AppsidPayCategorizeDict()
        appsid_pay_categorize.append(**{"app_sid": "test_appsid", "medium_category": 1, \
                "sub_medium_category": 1, "is_earning_online": 0})
        self.t.feedas.setReloadFile(AppsidPayCategorizeDict, appsid_pay_categorize)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_appsid_pay_categorize", "1")

        self.t.feedas.restart()

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11},
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2, "bid":2000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 22},
                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 33},
                {"idea_id":4444, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":1, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 44},
                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":5, "bid":3000, \
                 "ad_type":5, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3,
                 "media_category": 44}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        exp_str = "achieve appsid medium_category[cate1], sub_medium_category[cate2], is_earning_online[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get_appsid_sub_medium_category : cate2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get_appsid_is_earning_online : 0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_media_info set asplog: [cate1||cate2||0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))




    def test_dxd_fea(self):
        """
        test_dxd_fea
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_dxd_query_etc_log", "1")
        #wosid=1 ios, wosid=2, android; 
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei) 

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_seperate_roiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_dxd_prod_fea", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_duxiaodian_order_optimize", "1")
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_qimao_competitor_feature", "1")
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ad_entity", "1")
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")

        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "pay_name": "王者荣耀#雷霆战机", \
                    "pay_name_count": "2", \
                    "pay_category": "策略游戏#战斗游戏", \
                    "pay_name_value": "100", \
                    "clk_name": "王者荣耀#雷霆战机55", \
                    "clk_name_count": "100", \
                    "clk_category": "策略游戏", \
                    "active_name": "王者荣耀#雷霆战机66", \
                    "active_name_count": "80", \
                    "active_category": "策略游戏", \
                    "query_name": "啥游戏", \
                    "query_name_count": "4", \
                    "query_name_category": "战斗#策略", \
                    "game_applist_name_install_longdays": "消消乐", \
                    "game_applist_name_install_longdays_count": "7", \
                    "game_applist_category_install_longdays": "战斗", \
                    "game_model_result_mohuan": "0", \
                    "game_model_result_xianxia": "1", \
                    "game_model_result_buyu": "2", \
                    "game_model_result_celv": "3", \
                    "game_model_result_chuanqi": "4", \
                    "game_ry_fh_game_label_weight_longdays": "0:123", \
                    "game_ry1q2q_pay_level_longdays": "战斗", \
                    "game_gdt_result_pay_label_months": "1", \
                    "game_gdt_result_pay_class_months": "欢乐游戏#棋牌游戏", \
                    "game_name_app_stay_times": "消消乐", \
                    "game_name_app_stay_times_count": "10", \
                    "game_cate_app_stay_times": "策略", \
                    "game_name_app_start_up": "养了个样", \
                    "game_name_app_start_up_count": "5", \
                    "game_cate_app_start_up": "娱乐", \
                    "game_sdk_total_profile": "A:B", \
                    "game_sdk_cmatch_profile": "A:C", \
                    "game_sdk_trade_profile": "A:D", \
                    "game_sdk_brand_profile": "A:E", \
                    "game_sdk_apppkg_profile": "A:F", \
                    "game_sdk_gamename_profile": "A:G", \
                    "game_sdk_gametag_profile": "A:L", \
                    "commerce_pay_name": "京东", \
                    "commerce_pay_name_count": "111", \
                    "commerce_pay_category": "电商", \
                    "commerce_collect_name": "拼多多", \
                    "commerce_collect_name_count": "112", \
                    "commerce_collect_category": "生活", \
                    "commerce_add_name": "淘宝", \
                    "commerce_add_name_count": "113", \
                    "commerce_add_category": "家具", \
                    "novel_diaoqi_category": "逃跑1", \
                    "novel_diaoqi_category_count": "10", \
                    "novel_fans_category": "逃跑2", \
                    "novel_fans_category_count": "逃跑3", \
                    "novel_read_name": "逃跑4", \
                    "novel_read_name_count": "5", \
                    "novel_read_category": "逃跑6", \
                    "ad_entity_category": "-", \
                    "qimao_fea0": "q1", \
                    "qimao_fea1": "q2", \
                    "qimao_fea2": "q3", \
                    "qimao_fea3": "q4", \
                    "commerce_pay_name": "京东1#京东2", \
                    "commerce_pay_name_count": "477", \
                    "commerce_pay_category": "生活用品", \
                    "commerce_collect_name": "淘宝", \
                    "commerce_collect_name_count": "774", \
                    "commerce_collect_category": "用品生活", \
                    "commerce_add_name": "汪汪汪", \
                    "commerce_add_name_count": "888", \
                    "commerce_add_category": "中国红",\
                    "dxd_catelist": "文学,1234,bcd"
                }
        }

        xboxData2 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ad_entity_category": "逃跑7",
                    "dxd_prod_cate1": "文学/简单/abc",
                    "dxd_prod_cate2": "bcd/啥时",
                    "dxd_prod_name": "黑色长尾夹",
                    "dxd_prod_price": "10.2",
                    "dxd_has_discounts": "False",
                    "shop_name": "123",
                    "seller_name": "234",
                    "prod_brand": "345"
                }
        }

        xboxInfo = [xboxData1]
        mapperdata.setBesAtCuidbook_MapperData(len(xboxInfo), xboxInfo)
        xboxInfo2 = [xboxData2]
        mapperdata.setBesAdEntity_MapperData(len(xboxInfo2), xboxInfo2)
        self.t.xboxstub.setMapper(mapperdata)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":4004, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 90,
                 "media_category": 11, "general_trans_info":{'style_optimizaiton_result':1, "product_ids": "1234567tt"}}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.feedas.restart()
        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        checkDbLogExprLogic("bes_dxd key is : [imei_123]")
        checkDbLogExprLogic("AdDxdProd add xbox key succ. [dxd_product_id_1234567tt]")
        checkDbLogExprLogic("get_dxd_catelist [文学,1234,bcd]")()
        checkDbLogExprLogic("get_dxd_prod_cate1 [文学/简单/abc]")()
        checkDbLogExprLogic("get_dxd_prod_cate2 [bcd/啥时]")()
        checkDbLogExprLogic("get_dxd_prod_name [黑色长尾夹]")()
        checkDbLogExprLogic("get_dxd_prod_price [10.2]")()
        checkDbLogExprLogic("get_dxd_has_discounts [False]")()
        checkDbLogExprLogic("dxd match cate:[文学\001bcd]")()
        checkDbLogExprLogic("get_seller_name [123]")()
        checkDbLogExprLogic("get_shop_name [234]")()
        checkDbLogExprLogic("get_prod_brand [345]")()
        checkDbLogExprLogic("bes_dxd_catelist set asplog: [文学,1234,bcd]")()

    def test_entity_fea(self):
        """
        test_dxd_fea
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2;ua:1080_2158_android_13.21.0.11_480"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        #wosid=1 ios, wosid=2, android; 
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei) 

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_seperate_roiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ad_entity_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_dxd_query_etc_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_dev_entity_shop_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ocr_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ocr_fea", "1")
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_qimao_competitor_feature", "1")
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ad_entity", "1")
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")

        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ad_entity_category": "逃跑7",
                    "dxd_prod_cate1": "文学/简单/abc",
                    "dxd_prod_cate2": "bcd/啥时",
                    "dxd_prod_name": "黑色长尾夹",
                    "dxd_prod_price": "10.2",
                    "dxd_has_discounts": "False",
                    "ads_entity": "马赛 中国",
                    "ads_cate": "汽车 水果",
                    "image_entity": "1",
                    "image_category_2rd": "2",
                    "image_category_3rd": "3",
                    "ocr_filter_text": "4",
                    "ocr_raw_text": "5",
                }
        }

        xboxData3 = {"status": "0", "result_status": "0", "result": {"profile":
            ["total^C1-0^Acmatch^C700:1-0^Aideaid^C171731010016:1-0^A\
dev_entity_cate^C汽车 水果 其他"]}}
        xboxData2 = {"status": "0", "result_status": "0", "result": {"profile":
            ["total^C2-0^Acmatch^C700:1-0^Aideaid^C171731010016:1-0^A\
dev_entity^C马赛 中国 234"]}}
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData2, xboxData3]
        mapperdata.setFeedbesXbox_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        xboxInfo2 = [xboxData1]
        mapperdata.setBesAdEntity_MapperData(len(xboxInfo2), xboxInfo2)
        self.t.xboxstub.setMapper(mapperdata)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":4004, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 90,
                 "media_category": 11, "general_trans_info":{'style_optimizaiton_result':1, "product_ids": "1234567tt"}}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.feedas.restart()
        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        checkDbLogExprLogic("get_ads_entity [马赛 中国]")
        checkDbLogExprLogic("get_ads_cate [汽车 水果]")
        checkDbLogExprLogic("get_dev_entity_cate_profile [汽车 水果 其他]")
        checkDbLogExprLogic("get_dev_entity_profile [马赛 中国 234]")
        checkDbLogExprLogic("get_isin_entity [1]")
        checkDbLogExprLogic("get_common_entity [马赛 中国]")()
        checkDbLogExprLogic("get_isin_entity_cate [1]")()
        checkDbLogExprLogic("get_common_entity_cate [汽车 水果]")()
        checkDbLogExprLogic("get_mobile_brand [skyhon]")()
        checkDbLogExprLogic("get_os_version_new [android_13.21.0.11_480]")()
        checkDbLogExprLogic("AdEntityCategory add xbox key succ. [entity_1111]")()
        checkDbLogExprLogic("AdEntityResult, ads_entity[马赛 中国], ads_cate[汽车 水果]")()
        checkDbLogExprLogic("dev_entity_profile set asplog: [马赛 中国 234]")
        checkDbLogExprLogic("dev_entity_cate set asplog: [汽车 水果 其他]")
        exp_str = "succ parse, image_entity:[1],image_category_2rd:[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "get_image_entity [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_image_category_2rd [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_image_category_3rd [3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_ocr_filter_text [4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "get_ocr_raw_text [5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #checkDbLogExprLogic("set bes_ocr_asplog: [1||2||3||4||5]")
        # exp_str = "set bes_ocr_asplog: [1||2||3||4||5]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        xboxData4 = {"status": "0", "result_status": "0", "result": {"profile":
            ["total^C2-0^Acmatch^C700:1-0^Aideaid^C171731010016:1-0"]}}
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData4]
        mapperdata.setFeedbesXbox_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        checkDbLogExprLogic("get_isin_entity_cate [-], by default")()
        checkDbLogExprLogic("get_isin_entity [-], by default")

    def test_bes_history_query(self):
        """
        test_bes_history_query
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"9EE5CDEAA29D10B31F940C434A447B9D", "type":8, "crypto":3, "source":1},' # baidu_id
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        #wosid=1 ios, wosid=2, android; 
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei) 

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_seperate_roiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_history_query", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_dxd_query_etc_log", "1")
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")

        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "history_query": "鲜花",
                    "history_query_applist": "12345678"
                }
        }

        xboxInfo = [xboxData1]
        mapperdata.setBesAtCuidbook_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":4004, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.feedas.restart()
        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        checkDbLogExprLogic("bes_history_query key is : [8a1234cc-abcd-efgh-b913-cc33dd77c5d5]")()
        checkDbLogExprLogic("xbox bes_history_query add key_size[1]")()

        # xbox check
        checkDbLogExprLogic("bes_history_query result, history query: [鲜花], applist: [12345678]")()

        # # 观星check
        checkDbLogExprLogic("get_history_query [鲜花]")()
        checkDbLogExprLogic("get_history_query_applist [12345678]")()
        checkDbLogExprLogic("get_isin_hisotry_query [1]")()
        checkDbLogExprLogic("bes_history_query set asplog: [鲜花||12345678]")()

    def TestSkipPredictTrochi(self):
        """
        TestIsEarningOnline
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1251,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "trochi_index": 1251,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        #wosid=1 ios, wosid=2, android; 
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei) 

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_game_profile_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_lp_sdktime_profile", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_trochi_index", "1")

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")


        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "cmatch_lptime_profile": "672:1", \
                    "mt_id_lptime_profile": "16513:1", \
                    "rank_lptime_profile": "2:1", \
                    "word_lptime_profile": "厨房封锅:1", \
                    "winfoid_lptime_profile": "1234556:22", \
                    "userid_lptime_profile": "111111:2", \
                    "brand_lptime_profile": "核酸排队:2", \
                    "company_lptime_profile": "百度公司:1",\
                    "trans_type_lptime_profile": "3:11", \
                    "query_lptime_profile": "卸载叮咚:12", \
                    "title_lptime_profile": "退出团购:2", \
                    "bidword_lptime_profile": "厨房封锅:3", \
                    "trade1_lptime_profile": "电商:1", \
                    "trade2_lptime_profile": "淘宝:2", \
                    "unitid_lptime_profile": "123:10", \
                    "atid_lptime_profile": "2:3", \
                    "wnettype_lptime_profile": "4:10", \
                    "mining_type_lptime_profile": "41:10", \
                    "feed_csid_lptime_profile": "-", \
                    "video_id_lptime_profile": "-", \
                    "program_adv_flag_lptime_profile": "-", \
                    "feed_virtual_mt_ids_lptime_profile": "-", \
                    "feed_ad_entity_tag_lptime_profile": "小红书:10", \
                    "at_flag_lptime_profile": "2:111", \
                    "adv_nst_info_lptime_profile": "-"
                }
        }


        xboxInfo = [xboxData1]
        mapperdata.setBesLpSdkTimeProfile_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        appsid_pay_categorize = AppsidPayCategorizeDict()
        appsid_pay_categorize.append(**{"app_sid": "test_appsid", "medium_category": 1, \
                "sub_medium_category": 1, "is_earning_online": 0})
        self.t.feedas.setReloadFile(AppsidPayCategorizeDict, appsid_pay_categorize)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_appsid_pay_categorize", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_trochi_framework", "1")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]. \
                    models[model_name=feedbesroihq].predict_condition", "appstore_condition")
        self.t.feedas.setGflag("besas_trochi_framework")

        self.t.feedas.restart()

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11},
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2, "bid":2000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 22},
                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 33},
                {"idea_id":4444, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":1, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 44},
                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":5, "bid":3000, \
                 "ad_type":5, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3,
                 "media_category": 44}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.tester.sendReq()

    def test_bes_recall_trade_model(self):
        """
        test_bes_recall_trade_model
        """
        confdict = {
            "src_num": 1,
            "src_id_0": 1249,
            "req_num_0": 3,
            "flow_type": 1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"dc_cuid\",\"value\":\"cuid_123\"},"
                "{\"key\":\"os_id\",\"value\":\"2\"},"
                "{\"key\":\"wosid\",\"value\":\"2\"},"
                "{\"key\":\"device_id\",\"value\":\"imei_123\"},"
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
            "req_print":"wuid:wiaui_1309841333_7833;wosid:2;wosver:windows;wbwsid:800;"\
                    "wpt:2;cuid:cuid_A377367517B4C7570DE8A5B1EB191DD2"
        }
        #wosid=1 ios, wosid=2, android;
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_game_profile_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")

        self.t.feedas.ModifyConfByCfmod("global_params", "recall_trade_model_srcids", "1288,1301,1249,1250,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_recall_trade_model_vec_xbox_tag", "A")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_recall_trade_model_scene_vec_from_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_recall_trade_model_vec_from_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_adplus_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besannq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_device_id_ori_type", "1")

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")


        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "model_vector": [
                    {"q_name": "trade_cl", "vector": [random.uniform(0, 1) for i in range(128)], "qtype": "1"}, \
                    {"q_name": "trade_ff", "vector": [random.uniform(0, 1) for i in range(128)], "qtype": "1"}, \
                    {"q_name": "trade_ds", "vector": [random.uniform(0, 1) for i in range(128)], "qtype": "1"}, \
                    {"q_name": "trade_cl", "vector": [random.uniform(0, 1) for i in range(128)], "qtype": "0"}, \
                    {"q_name": "trade_ff", "vector": [random.uniform(0, 1) for i in range(128)], "qtype": "0"}, \
                    {"q_name": "trade_ds", "vector": [random.uniform(0, 1) for i in range(128)], "qtype": "0"}
                    ]
                }
        }



        xboxInfo = [xboxData1, xboxData1, xboxData1, xboxData1]
        mapperdata.setBesRecallModelVector_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11},
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2, "bid":2000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 22},
                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 33},
                {"idea_id":4444, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":1, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 44},
                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":5, "bid":3000, \
                 "ad_type":5, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3,
                 "media_category": 44}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.tester.sendReq()

    def test_bes_recall_u2i_mega_model(self):
        """
        test_bes_recall_u2i_mega_model
        """
        request = Request1251()
        self.t.feedas.setConfsValue("imas_tester", **request.get())
        #wosid=1 ios, wosid=2, android;
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_game_profile_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_recall_u2i_mega_model_vec_xbox_tag", "mega")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_recall_u2i_mega_model_scene_vec_from_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_recall_u2i_mega_model_vec_from_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_recall_u2i_mega_model_cluster", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_u2i_mega_user_vec_size_to_notice", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_adplus_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besannq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_device_id_ori_type", "1")

        mapperdata = FeedAsXboxStubData()
        random.seed(0)
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "model_vector": [
                    {"q_name": "mega_annq", "vector": [random.uniform(0, 1) for i in range(128)], "qtype": "1"}, \
                    # {"q_name": "mega_annq", "vector": [random.uniform(0, 1) for i in range(128)], "qtype": "0"}, \
                    ]
                }
        }

        xboxData2 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "model_vector": [
                    {"q_name": "mega_annq", "vector": [random.uniform(0, 1) for i in range(128)], "qtype": "1"}, \
                    # {"q_name": "mega_annq", "vector": [random.uniform(0, 1) for i in range(128)], "qtype": "0"}, \
                    ]
                }
        }

        xboxData3 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "model_vector": [
                    # {"q_name": "mega_annq", "vector": [random.uniform(0, 1) for i in range(128)], "qtype": "0"}, \
                    {"q_name": "mega_annq", "vector": [random.uniform(1, 2) for i in range(128)], "qtype": "0"}, \
                    ]
                }
        }

        xboxData4 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "model_vector": [
                    # {"q_name": "mega_annq", "vector": [random.uniform(0, 1) for i in range(128)], "qtype": "0"}, \
                    {"q_name": "mega_annq", "vector": [random.uniform(1, 2) for i in range(128)], "qtype": "0"}, \
                    ]
                }
        }
        xboxData5 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "model_vector": [
                    # {"q_name": "mega_annq", "vector": [random.uniform(0, 1) for i in range(128)], "qtype": "0"}, \
                    {"q_name": "mega_annq", "vector": [random.uniform(1, 2) for i in range(128)], "qtype": "0"}, \
                    ]
                }
        }

        xboxInfo = [xboxData1, xboxData2, xboxData2, xboxData2, xboxData3, xboxData4, xboxData5]
        mapperdata.setBesRecallModelVector_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11},
                {"idea_id":2222, "unit_id":222, "plan_id":22, "user_id":2, "bid":2000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 22},
                {"idea_id":3333, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 33},
                {"idea_id":4444, "unit_id":333, "plan_id":33, "user_id":3, "bid":3000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":1, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 44},
                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":5, "bid":3000, \
                 "ad_type":5, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 3,
                 "media_category": 44}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.tester.sendReq()

        exp_str =  "mega_scenevec_uservec=3|4"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "bes_recall_u2i_mega_model_vec_xbox_tag[___mega]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "BesRecallU2iMegaModelRequest key oaid is : 8a1234cc-abcd-efgh-b913-cc33dd77c5d5___mega."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "BesRecallU2iMegaModelRequest key imei is : 898013050989898___mega."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "BesRecallU2iMegaModelRequest key cuid is : A377367517B4C7570DE8A5B1EB191DD2___mega."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "BesRecallU2iMegaModelRequest add cmatch_tu_apkname_cluster is : ctc:672_test_tu_kuaishou.com___mega"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "model_name=[mega_annq], model idx[0], weight=[0.844422]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "model_name=[mega_annq], model idx[0], weight=[0.123895]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "res vector[0], scene:[1.749135]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "user vector size[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "user_and_scene qname[u2i_mega_model_uservec_scene] user_and_scene_vec[0]=2.593557, "
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "size of u2i mega model user vector for adplus in bes_ann_res is [128]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_sdpa_fea(self):
        """
        test_dxd_fea
        """
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "bes_level":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
                "{\"key\":\"dev_tp\",\"value\":\"skyhon-x5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2;ua:1080_2158_android_13.21.0.11_480"
        }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        #wosid=1 ios, wosid=2, android; 
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei) 

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_seperate_roiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ad_entity_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_dxd_query_etc_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_dev_entity_shop_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ocr_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ocr_fea", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sdpa_union_feature_info_fix", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sdpa_union_feature_info_asplog_fix", 1)
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_qimao_competitor_feature", "1")
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ad_entity", "1")
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")

        info_dict = SdpaUnionFeatureInfoDict()
        info_dict.append(**{"product_id": "1234", "product_name": "1", "product_category": "2",
                               "product_orig_tags": "3", "product_content_tags": "4",
                               "product_seller_tags": "5", "product_price_hot_tags": "6"})
        self.t.feedas.setReloadFile(SdpaUnionFeatureInfoDict, info_dict)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":4004, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 90, \
                 "product_list": [36339381029, 1234, 0 ], \
                 "media_category": 11, "general_trans_info":{'style_optimizaiton_result':1, \
                 "product_ids": "1234567tt", "dxd_product_id": "1234"}}
        ]

        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.feedas.restart()
        self.t.tester.sendReq()

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string True
            """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        def reverse_checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """
            show log, x: string False
            """
            return lambda:AssertFalse(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        exp_str = "get_sdpa_product_name[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
