#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhoujie17  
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
    OWNER = "zhoujie17"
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

    def test_user_action(self):
        """
        test_user_action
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v3", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v3_log", "1")

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")

        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "user_action_data": [],
                    "k_appsid_visit_count": "2",
                    "k_appsid_visit_days": "douyin:10\001weixin:1",
                    "k_appsid_visit_days_last_week": "weixin:1\001douyin:2",
                    "k_appsid_visit_hours": "weixin:12\001douyin:20",
                    "k_appsid_visit_hours_last_week": "weixin:18\001douyin:12",
                    "k_appsid_visit_hours_by_weekday": ["weixin:1,2,3,4,5,6,7", "douyin:0,0,0,1,0,0,1"],
                    "k_appsid_visit_gap_first_days": "weixin:18\001douyin:12",
                    "k_appsid_visit_gap_last_days": "weixin:15\001douyin:30",
                    "k_novel_visit_days": "2",
                    "k_novel_visit_hours": "11",
                    "k_shop_visit_days": "4",
                    "k_shop_visit_gap_last_days": "14",
                    "k_shop_visit_top_freq_hour": "15"
                }
        }

        xboxInfo = [xboxData1]
        mapperdata.setBesUserAction_MapperData(len(xboxInfo), xboxInfo)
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

        exp_str = "bes_user_action set asplog: [2||douyin:10\u0001weixin:1||"\
                  "weixin:1\u0001douyin:2||weixin:12\u0001douyin:20||"\
                  "weixin:18\u0001douyin:12||weixin:1,2,3,4,5,6,7"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "douyin:0,0,0,1,0,0,1||weixin:18\u0001douyin:12||"\
                  "weixin:15\u0001douyin:30||2||11||4||14||15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "before_parse_user_action, appsid:[test_appsid]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user_action recv_size:[0], succ_parse_size:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_is_shop:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get_k_appsid_visit_count:[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_days:[douyin:10\u0001weixin:1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_days_last_week:[weixin:1\u0001douyin:2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_hours:[weixin:12\u0001douyin:20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_hours_last_week:[weixin:18\u0001douyin:12]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_cur_weekday"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_d1_hours_by_weekday raw:[douyin:0,0,0,1,0,0,1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_d1_hours_by_weekday raw:[weixin:1,2,3,4,5,6,7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_a1_hours_by_weekday raw:[douyin:0,0,0,1,0,0,1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_a1_hours_by_weekday raw:[weixin:1,2,3,4,5,6,7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_0_hours_by_weekday raw:[douyin:0,0,0,1,0,0,1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_0_hours_by_weekday raw:[weixin:1,2,3,4,5,6,7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get_k_appsid_visit_gap_last_days:[weixin:15\u0001douyin:30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_gap_first_days:[weixin:18\u0001douyin:12]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_novel_visit_days:[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_novel_visit_hours:[11]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_shop_visit_days:[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_shop_visit_gap_last_days:[14]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_shop_visit_top_freq_hour:[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_user_action_new_device(self):
        """test_user_action_new_device"""
        self.t.feedas.setGflag("enable_feed_user_xbox_center", "yes")
        self.t.feedas.setGflag("enable_feeduserq")
        self.t.feedas.setGflag("use_user_embedding")
        self.t.feedas.setGflag("bda_test")
        confdict = {
                 "DYNC_ums_srcids":"1",
                 "DYNC_add_user_xbox_center": "1",
                 "DYNC_enable_user_understand_signal_xbox":"1",
                 "DYNC_enable_new_device_to_adplus":"1",
                 "DYNC_enable_new_device_revise_with_gtapplist":"1",
                 "DYNC_enable_new_device_revise_with_query":"1",
                 "DYNC_add_adplus_trans_info":"1",
                 "DYNC_enable_besannq": "1",
                 "DYNC_add_bes_related_field": "1",
                "DYNC_url_willcard_original_oaid": 1,
                "DYNC_url_wildcard_oaid": 1,
                "DYNC_enable_uas": 1,
                "DYNC_uas_bes_oaid": 1,
                "DYNC_enable_wangzhuan_feature": 1,
                "DYNC_enable_feedbesroihq": "1",
                "DYNC_enable_bes_device_id_info": 1,
                "DYNC_enable_clique_graph_use_new_devid": 1,
                "DYNC_enable_clique_graph_use_similar_users": 1,
                "DYNC_enable_device_id_ori_type": 1,
                "DYNC_enable_clique_graph_queryq": 1,

                "DYNC_enable_bes_assistq_simulation":"1",
                "DYNC_simulation_pblog":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("global_params", "new_device_signal_max_interval_days", 7)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besannq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besscvrannq].enabled", 1) 
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
        self.t.tester.setQuery('cgquery')

        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_tag", "")
        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_srcids", "1288,1301,1501")
        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_tag", "")
        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_key_list", 
            "{imei},{imei_md5},{oaid},{oaid_md5},{mob_cuid},{idfa},{idfa_md5},{cuid},{caid},{caid_md5}")
        self.t.feedas.ModifyConfByCfmod("global_params", "new_device_signal_max_interval_days", 7)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v3", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v3_log", "1")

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
                "{\"key\":\"device_id\",\"value\":\"idfa_123\"},"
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

        mapperdata = FeedAsXboxStubData()
        xboxInfo = []
        for xid in range(0, 5):
            xboxData = {
                "status":"0",
                "result_status":"1",
                "result": {}
            }
            xboxInfo.append(xboxData)
        mapperdata.setUserUnderstandSignal_MapperData(len(xboxInfo), xboxInfo)

        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{"user_action_data": [], "k_appsid_visit_hours_by_weekday": []}
        }

        xboxInfo = [xboxData1]
        mapperdata.setBesUserAction_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                     "dxd_catelist": ""
                }
        }

        xboxInfo = [xboxData1]
        mapperdata.setBesAtCuidbook_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes_user_action set asplog:"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "before_parse_user_action, appsid:[1251_appsid]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user_action recv_size:[0], succ_parse_size:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get_k_appsid_visit_count:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_days:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_days_last_week:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_hours:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_hours_last_week:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_gap_last_days:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_appsid_visit_gap_first_days:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_novel_visit_days:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_novel_visit_hours:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_shop_visit_days:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_shop_visit_gap_last_days:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_k_shop_visit_top_freq_hour:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get_is_shop:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_user_action_v2(self):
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v2_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v2", "1")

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
         
        exp_str = "add bes_user_action key succ:[v2_8a1234cc-abcd-efgh-b913-cc33dd77c5d6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_user_action_exp set asplog: [1||de0d6b74:1\u00017fsdfk:2"\
                  "||de0d6b74:1\u00017fsdfk:2||de0d6b74:1\u00017fsdfk:2"\
                  "||de0d6b74:3,5,1,0,0,0,2||de0d6b74:1\u00017fsdfk:2"\
                  "||de0d6b74:11\u00017fsdfk:15||9||8||0,0,1,0,0,1,1||0,0,1,0,0,1,1"\
                  "||16||5||3||1||30||10||leisure:0,0,1,0,0,0,1sports:0,0,1,1,0,0,1||4||12||4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 

        exp_str = "succ_parse, appsid_visit_count:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "in dict, key is"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get_appsid_visit_count:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_days_last_week_new:[de0d6b74:1\u00017fsdfk:2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_hours_last_week_new:[de0d6b74:1\u00017fsdfk:2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_top_freq_visit_hour_new:[de0d6b74:1\u00017fsdfk:2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_gap_first_days:[de0d6b74:1\u00017fsdfk:2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_gap_last_days:[de0d6b74:11\u00017fsdfk:15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_novel_visit_days_last_week:[9]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_novel_visit_hours_last_week:[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_novel_visit_seq_last_week_by_time:[0,0,1,0,0,1,1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_novel_visit_gap_first_days:[16]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_video_visit_hours_last_week:[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_online_earning_visit_hours_last_week:[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_shop_visit_days:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_shop_visit_hours:[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_shop_visit_hours_last_week:[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_other_top_freq_visit_hour:[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_other_visit_gap_first_days:[12]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_trade_visit_count:[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_user_action_v2_new_device(self):
        """test_user_action_v2_new_device"""
        self.t.feedas.setGflag("enable_feed_user_xbox_center", "yes")
        self.t.feedas.setGflag("enable_feeduserq")
        self.t.feedas.setGflag("use_user_embedding")
        self.t.feedas.setGflag("bda_test")
        confdict = {
                 "DYNC_ums_srcids":"1",
                 "DYNC_add_user_xbox_center": "1",
                 "DYNC_enable_user_understand_signal_xbox":"1",
                 "DYNC_enable_new_device_to_adplus":"1",
                 "DYNC_enable_new_device_revise_with_gtapplist":"1",
                 "DYNC_enable_new_device_revise_with_query":"1",
                 "DYNC_add_adplus_trans_info":"1",
                 "DYNC_enable_besannq": "1",
                 "DYNC_add_bes_related_field": "1",
                "DYNC_url_willcard_original_oaid": 1,
                "DYNC_url_wildcard_oaid": 1,
                "DYNC_enable_uas": 1,
                "DYNC_uas_bes_oaid": 1,
                "DYNC_enable_wangzhuan_feature": 1,
                "DYNC_enable_feedbesroihq": "1",
                "DYNC_enable_bes_device_id_info": 1,
                "DYNC_enable_clique_graph_use_new_devid": 1,
                "DYNC_enable_clique_graph_use_similar_users": 1,
                "DYNC_enable_device_id_ori_type": 1,
                "DYNC_enable_clique_graph_queryq": 1,

                "DYNC_enable_bes_assistq_simulation":"1",
                "DYNC_simulation_pblog":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("global_params", "new_device_signal_max_interval_days", 7)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besannq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besscvrannq].enabled", 1) 
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
        self.t.tester.setQuery('cgquery')

        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_tag", "")
        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_srcids", "1288,1301,1501")
        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_tag", "")
        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_key_list", 
            "{imei},{imei_md5},{oaid},{oaid_md5},{mob_cuid},{idfa},{idfa_md5},{cuid},{caid},{caid_md5}")
        self.t.feedas.ModifyConfByCfmod("global_params", "new_device_signal_max_interval_days", 7)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v2_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v2", "1")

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
                "{\"key\":\"device_id\",\"value\":\"idfa_123\"},"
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

        mapperdata = FeedAsXboxStubData()
        xboxInfo = []
        for xid in range(0, 5):
            xboxData = {
                "status":"0",
                "result_status":"1",
                "result": {}
            }
            xboxInfo.append(xboxData)
        mapperdata.setUserUnderstandSignal_MapperData(len(xboxInfo), xboxInfo)


        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{"appsid_visit_count":"1",
                            "appsid_visit_days_last_week":"de0d6b74:1\0017fsdfk:2",
                            "appsid_visit_hours_last_week":"de0d6b74:1\0017fsdfk:2",
                            "appsid_top_freq_visit_hour":"de0d6b74:1\0017fsdfk:2",
                            "appsid_visit_hours_by_weekday":["de0d6b74:0,0,1,0,0,0,1"],
                            "appsid_visit_gap_first_days":"de0d6b74:1\0017fsdfk:2",
                            "appsid_visit_gap_last_days":"de0d6b74:11\0017fsdfk:15",
                            "novel_visit_days_last_week":"9",
                            "novel_visit_hours_last_week":"8",
                            "novel_visit_seq_last_week_by_time":"0,0,1,0,0,1,1",
                            "novel_visit_hours_by_weekday":["0,0,1,0,0,1,1"],
                            "novel_visit_gap_first_days":"16",
                            "video_visit_hours_last_week":"5",
                            "online_earning_visit_hours_last_week":"3",
                            "shop_visit_days":"1",
                            "shop_visit_hours":"30",
                            "shop_visit_hours_last_week":"10",
                            "other_visit_hours_by_weekday":["leisure:0,0,1,0,0,0,1", "sports:0,0,1,1,0,0,1"],
                            "other_top_freq_visit_hour":"4",
                            "other_visit_gap_first_days":"12",
                            "trade_visit_count":"0"}
        }

        xboxInfo = [xboxData1]
        mapperdata.setBesUserActionExp_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "in dict, key is"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_count:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_days_last_week_new:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_hours_last_week_new:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_top_freq_visit_hour_new:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_gap_first_days:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_appsid_visit_gap_last_days:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_novel_visit_days_last_week:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_novel_visit_hours_last_week:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_novel_visit_seq_last_week_by_time:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_video_visit_hours_last_week:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_online_earning_visit_hours_last_week:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_shop_visit_days:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_shop_visit_hours:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_shop_visit_hours_last_week:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_other_top_freq_visit_hour:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_other_visit_gap_first_days:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_trade_visit_count:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_pay_action(self):
        """
        test_pay_action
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v3", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v3_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_pay_action", "1")

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")

        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "user_action_data": [],
                    "k_appsid_visit_count": "2",
                    "k_appsid_visit_days": "douyin:10\001weixin:1",
                    "k_appsid_visit_days_last_week": "weixin:1\001douyin:2",
                    "k_appsid_visit_hours": "weixin:12\001douyin:20",
                    "k_appsid_visit_hours_last_week": "weixin:18\001douyin:12",
                    "k_appsid_visit_hours_by_weekday": ["weixin:1,2,3,4,5,6,7", "douyin:0,0,0,1,0,0,1"],
                    "k_appsid_visit_gap_first_days": "weixin:18\001douyin:12",
                    "k_appsid_visit_gap_last_days": "weixin:15\001douyin:30",
                    "k_novel_visit_days": "2",
                    "k_novel_visit_hours": "11",
                    "k_shop_visit_days": "4",
                    "k_shop_visit_gap_last_days": "14",
                    "k_shop_visit_top_freq_hour": "15",
                    "watch_video_gap_first_day": "15",
                    "watch_pay_video_gap_first_day": "20",
                    "watch_video_gap_last_day": "21",
                    "watch_pay_video_gap_last_day": "22",
                    "watch_length_lw": "100",
                    "watch_pay_length_lw": "50",
                    "watch_length_lm": "4",
                    "watch_pay_length_lm": "5",
                    "watch_free_pay_days_lw": "8",
                    "watch_video_id_lm": "1234:0.5\001123454:10",
                    "watch_video_id_lw": "2341:2\0012341234:2",
                    "watch_pay_video_days_lw": "122",
                    "watch_pay_video_days_lm": "123",
                    "gs_pay_userid_fea": "43574883:0_1_0",
                    "gs_pay_trade2_fea": "201804:0_1_0"
                }
        }

        xboxInfo = [xboxData1]
        mapperdata.setBesUserAction_MapperData(len(xboxInfo), xboxInfo)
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

        exp_str = "bes_pay_action set asplog: "\
                  "[15||20||21||22||100||50||4||5||8||"\
                  "1234:0.5\u0001123454:10||2341:2\u00012341234:2||"\
                  "122||123||43574883:0_1_0||201804:0_1_0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 


    def test_long_gs(self):
        """
        test_long_gs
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_long_gs", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_long_gs_feature", "1")

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")

        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                          "clk_session_cmatch": "test_cmatch_1234#0",
                          "clk_session_trade2": "test_trade2_1231#1",
                          "clk_session_entity": "test_entity_12321#2",
                          "clk_session_brand": "test_brand_12312#3",
                          "clk_session_cate2": "test_cate2_2312#4",
                          "clk_session_actor_seller": "test_actor_seller_3242#5",
                          "cv_session_cmatch": "test_cv_cmatch_13412#6",
                          "cv_session_trade2": "test_cv_trade2#7",
                          "cv_session_entity": "test_cv_entity#8",
                          "cv_session_brand": "test_cv_brand#9",
                          "cv_session_cate2": "test_cv_cate2#10",
                          "cv_session_actor_seller": "test_cv_actor_seller_12312#11",
                          "cv_session_cv_type": "test_cv_type_23412#12"
                }
        }

        xboxInfo = [xboxData1]
        mapperdata.setBesLongGs_MapperData(len(xboxInfo), xboxInfo)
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

        exp_str = "bes_long_gs result, clk_session_cmatch:[test_cmatch_1234#0], "\
                  "clk_session_trade2:[test_trade2_1231#1], clk_session_entity:[test_entity_12321#2], "\
                  "clk_session_brand:[test_brand_12312#3], clk_session_cate2:[test_cate2_2312#4], "\
                  "clk_session_actor_seller:[test_actor_seller_3242#5], "\
                  "cv_session_cmatch:[test_cv_cmatch_13412#6], cv_session_trade2:[test_cv_trade2#7], "\
                  "cv_session_entity:[test_cv_entity#8], cv_session_brand:[test_cv_brand#9], "\
                  "cv_session_cate2:[test_cv_cate2#10], cv_session_actor_seller:"\
                  "[test_cv_actor_seller_12312#11], cv_session_cv_type:[test_cv_type_23412#12]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 

        exp_str = "get_clk_session_cmatch:[test_cmatch_1234#0]" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_long_gs_xbox:[bes-long-gs] register succ"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 


    def test_long_gs2(self):
        """
        test_long_gs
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_long_gs", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_long_gs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_model_fea_tu_for_pair", 1)

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1249].product_type",
                "5")

        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                          "clk_session_cmatch": "test_cmatch_1234#0",
                          "clk_session_trade2": "test_trade2_1231#1",
                          "clk_session_entity": "test_entity_12321#2",
                          "clk_session_brand": "test_brand_12312#3",
                          "clk_session_cate2": "test_cate2_2312#4",
                          "clk_session_actor_seller": "test_actor_seller_3242#5",
                          "cv_session_cmatch": "test_cv_cmatch_13412#6",
                          "cv_session_trade2": "test_cv_trade2#7",
                          "cv_session_entity": "test_cv_entity#8",
                          "cv_session_brand": "test_cv_brand#9",
                          "cv_session_cate2": "test_cv_cate2#10",
                          "cv_session_actor_seller": "test_cv_actor_seller_12312#11",
                          "cv_session_cv_type": "test_cv_type_23412#12"
                }
        }

        xboxInfo = [xboxData1]
        mapperdata.setBesLongGs_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        update = [
                {"idea_id":1111, "unit_id":111, "plan_id":11, "user_id":4004, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11},
                {"idea_id":1112, "unit_id":112, "plan_id":12, "user_id":4005, "bid":1000, \
                 "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                 "media_category": 11}
        ]
        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        ratio_dict = TuUseridToNewtuDict()
        ratio_dict.append(**{"tu":"test_tu", "userid":4004, "mapping_tu":"tu_333", "mapping_appsid":"appsid_333"})
        self.t.feedas.setReloadFile(TuUseridToNewtuDict, ratio_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = ["get_tu_appsid_for_pair bes tu map tu[test_tu] userid[4004] to [tu_333]",
            "get_tu_appsid_for_pair bes tu map tu[test_tu] userid[4004] to appsid[appsid_333]",
            "get_tu_appsid_for_pair get tu:[test_tu] map failed",
            "get_tu_appsid_for_pair get tu[test_tu] map failed"]
        for exp in exp_str:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp))

