#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: zhijun
@copyright: Baidu Inc
@date: 2022.07.01
"""
from lib.feedasmodule.feedas_import import *
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
import time
import random

class TestBesDeviceIdInfo(FeedAsCase):
    """
    XboxCenter module
    """
    OWNER = "zhijun"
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
        
        confdict = {
                 "DYNC_ums_srcids":"1",
                 "DYNC_add_user_xbox_center": "1",
                 
                 "DYNC_add_adplus_trans_info":"1",
                 "DYNC_enable_besannq": "1",
                 "DYNC_add_bes_related_field": "1",


                "DYNC_url_willcard_original_oaid": 1,
                "DYNC_url_wildcard_oaid": 1,
                "DYNC_enable_uas": 1,
                "DYNC_uas_bes_oaid": 1,
                "DYNC_enable_bes_device_id_info": 1,
                "DYNC_enable_clique_graph_use_new_devid": 1,
                "DYNC_enable_clique_graph_use_similar_users": 1,
                "DYNC_enable_device_id_ori_type": 1,
                "DYNC_enable_clique_graph_queryq": 1,
                "DYNC_enable_device_v2_cover_v1": 1,
                "DYNC_enable_idfa_v2": 1,
                "DYNC_enable_parse_bes_noval_title":"1",
                "DYNC_enable_parse_bes_noval_category":"1",
                "DYNC_bes_device_pv_trigger":"1",
                "DYNC_user_search_info": "1",
                "DYNC_enable_user_understand_signal_xbox": "1",
                "DYNC_bes_media_info":"1",
                "DYNC_add_bes_field":"1",
                "DYNC_monitor_url_add_media_id": "1",
                "DYNC_notice_add_tu_appsid_fix": "1",
                "DYNC_enable_repair_video_tag": "1",
                "DYNC_enable_feedbesroihq": "1",
                "DYNC_enable_fix_forum_feas": "1",
                "DYNC_bes_smart_bid_fix": "1",
                "DYNC_bes_media_info": "1",
                "DYNC_bes_page_attention":"1",
                "DYNC_add_bes_related_field":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_user_vec_srcids", "1288,1301,1501")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_user_vec_xbox_tag", "")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_userkey_random_size", "16")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_user_vec_xbox_key_list", 
            "{imei},{imei_md5},{oaid},{oaid_md5},{mob_cuid},{idfa},{idfa_md5},[oaid_first]," \
            "{ctm},{cmtu},{scene},{scene_clk},{scene_conv},{scene_deepconv},{cuid},{caid},{caid_md5}")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_shangdian_queryq_tu_list", 
            "b796c8553e,6141075,19e08f6c9")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besannq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besscvrannq].enabled", 1) 
        #self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
        self.t.tester.setQuery('cgquery')

        # self.xboxDataList = []
        # for xid in range(0, 20):
        #     random.seed(xid)
        #     xboxData = {
        #         "status":"0",
        #         "result_status":"0",
        #         "result": {"user_vector": [random.uniform(0, 1) for i in range(128)],
        #                     "similar_users":["similar_%d" % i for i in range(xid)], 
        #                     "user_tags":[i + 10000 * (xid + 1) for i in range(xid + 1)], 
        #                     "user_labels":["label_%d" % i for i in range(xid + 2)], 
        #                     "user_profiles":[i + 100000 * (xid + i) for i in range(xid + 3)]
        #                 }
        #     }
        #     self.xboxDataList.append(xboxData)
        # print [(idx, xboxData["result"]["user_vector"][0]) for idx, xboxData in enumerate(self.xboxDataList)]

    def test_noval_info(self):
        """ test_noval_info """
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "flow_type": 1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"b4447_idfa_v2", "type":5, "crypto":1, "source":1},'  # idfa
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
            "req_print":"wuid:wiaui_1309841333_7833;wosid:1;wosver:windows;wbwsid:800;"\
                    "wpt:2;cuid:cuid_test"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "add noval_title[arti_title] from feedas"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add noval_second_cate[arti_label] from feedas" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "add noval_first_cate[arti_category] from feedas"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))        

        exp_str = "HierarchyTriggerSignals [noval_title_signal], size[1] add into adplus"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "HierarchyTriggerSignals [noval_second_cate_signal], size[1] add into adplus"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "HierarchyTriggerSignals [noval_first_cate_signal], size[1] add into adplus"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
