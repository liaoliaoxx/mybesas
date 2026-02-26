#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: lvzhihao
@copyright: Baidu Inc
@date: 2023.08.13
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


    def test_dev_info(self):
        """test_dev_info"""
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
                "DYNC_enable_bes_entity_dev": 1, 
                "DYNC_enable_bes_mobile_profile_log": 1, 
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
                "{\"key\":\"dev_tp\",\"value\":\"OPPO-V2245A\"},"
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

        exp_str = "get_appsid_visit_count:[new]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_dev_sale_price: [7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "get_dev_cur_price: [7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "get_dev_month_gap: [7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 

    def test_input_sug(self):
        """test_dev_info"""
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
                "DYNC_enable_bes_assistq_simulation":"1",
                "DYNC_simulation_pblog":"1",
                "DYNC_enable_input_sug":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")

        self.t.tester.setQuery('cgquery')

        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_tag", "")
        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_srcids", "1288,1301,1501")
        self.t.feedas.ModifyConfByCfmod("global_params", "user_understand_signal_xbox_tag", "")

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
                "{\"key\":\"dev_tp\",\"value\":\"OPPO-V2245A\"},"
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"input_sug\", \"value\":\"sug111\"},"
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

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "input_sug add signals:[sug111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "HierarchyTriggerSignals [input_sug], size[1] add into adplus"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 

