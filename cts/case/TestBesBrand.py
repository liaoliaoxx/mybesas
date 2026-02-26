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
from lib.feedasmodule.feedas_import import *

class TestUserAction(FeedAsCase):
    """
    TestBesUserAction
    """
    OWNER = "lvzhihao"
    RESTART = False
    quick = ['ALL']
    slow = []
    ignorelist = []

    def setUp(self):
        """common config"""
        confdict = {
            "src_num":1, 
            "src_id_0":1249,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"}," \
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
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"
                "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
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



    def test_bes_mobile_brand(self):
        """
        test_user_action_v2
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
                "{\"key\":\"dev_tp\",\"value\":\"OPPO-V2245A\"}"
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v2_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v2", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_mobile_profile_log", "1")

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")
        mapperdata = FeedAsXboxStubData()
        user_action_data = {"appsid_visit_count":"1",
                            "appsid_visit_days_last_week":"de0d6b74:1\0017fsdfk:2",
                            "appsid_visit_hours_last_week":"de0d6b74:1\0017fsdfk:2",
                            "appsid_top_freq_visit_hour":"de0d6b74:1\0017fsdfk:2",
                            "appsid_visit_hours_by_weekday":["de0d6b74:3,5,1,0,0,0,2"],
                            "appsid_visit_gap_first_days":"de0d6b74:1\0017fsdfk:2",
                            "appsid_visit_gap_last_days":"de0d6b74:11\0017fsdfk:15",
                            "novel_visit_days_last_week":"9",
                            "novel_visit_hours_last_week":"8",
                            "novel_visit_seq_last_week_by_time":"0,0,1,0,0,1,1",
                            "novel_visit_hours_by_weekday":"0,0,1,0,0,1,1",
                            "novel_visit_gap_first_days":"16",
                            "video_visit_hours_last_week":"5",
                            "online_earning_visit_hours_last_week":"3",
                            "shop_visit_days":"1",
                            "shop_visit_hours":"30",
                            "shop_visit_hours_last_week":"10",
                            "other_visit_hours_by_weekday":["leisure:0,0,1,0,0,0,1", "sports:0,0,1,1,0,0,1"],
                            "other_top_freq_visit_hour":"4",
                            "other_visit_gap_first_days":"12",
                            "trade_visit_count":"4"}

        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result": user_action_data
        }

        xboxInfo = [xboxData1]
        mapperdata.setBesUserActionExp_MapperData(len(xboxInfo), xboxInfo)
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
         

        # exp_str = "bes_user_action_exp set asplog: [1||de0d6b74:1\u00017fsdfk:2"\
        #           "||de0d6b74:1\u00017fsdfk:2||de0d6b74:1\u00017fsdfk:2"\
        #           "||de0d6b74:3,5,1,0,0,0,2||de0d6b74:1\u00017fsdfk:2"\
        #           "||de0d6b74:11\u00017fsdfk:15||9||8||0,0,1,0,0,1,1||0,0,1,0,0,1,1"\
        #           "||16||5||3||1||30||10||leisure:0,0,1,0,0,0,1sports:0,0,1,1,0,0,1||4||12||4]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 

        exp_str = "bes_mobile_profile set asplog: [7||7||7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "achieve bes_mobile_brand[OPPO-V2245A], dev_sale_price[7], dev_cur_price[7], dev_month_gap[7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 

        



    