#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: youtao
@copyright: Baidu Inc
@date: 2019.03.23
"""
from lib.feedasmodule.feedas_import import *
import time

class TestMediaIdToProxy(FeedAsCase):
    """
    Test send media_id to proxy
    """
    OWNER = "youtao"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                            "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                            "{\"key\":\"fenrun_1288\", \"value_list\":["
                            "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
			    "{\"key\":\"fc_mt_whitelist\", \"value_list\":["
			    "{\"key\":\"mt_whitelist_id_1\", \"value\":\"3177\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_3\", \"value\":\"3176\"}]},"
                            "{\"key\":\"pic_width\",\"value\":\"800\"},"
                            "{\"key\":\"pic_height\", \"value\":\"120\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info",
               "src_infos[src_id=1288].product_type",
               "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1288].gid",
                "43")

    def testMediaIdToProxyPriority(self):
        """test highest priority"""

        confdict = {"DYNC_monitor_url_add_media_id":"1",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feed dict stub
        tu_to_media_id_dict = TuMappingMediaId()
        tu_to_media_id_dict.append(**{"tu": "test_tu", "media_id": 1000})
        tu_to_media_id_dict.append(**{"tu": "1288_tu", "media_id": 1288})
        tu_to_media_id_dict.append(**{"tu": "*", "media_id": 0})
        self.t.feedas.setReloadFile(TuMappingMediaId, tu_to_media_id_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "DYNC_monitor_url_add_media_id is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu_to_media_id: tu[1288_tu] to media_id[1288]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set URL_WILDCARD_MEDIA_ID with aspreq_data.media_id[1288]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "common_info as_general_trans_info set media_id:[1288]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testMediaIdToProxyPriority_default(self):
        """test priority default"""
        
        confdict = {"DYNC_monitor_url_add_media_id":"1",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feed dict stub
        tu_to_media_id_dict = TuMappingMediaId()
        tu_to_media_id_dict.append(**{"tu": "test_tu", "media_id": 1000})
        tu_to_media_id_dict.append(**{"tu": "1288_tu_no", "media_id": 1288})
        tu_to_media_id_dict.append(**{"tu": "*", "media_id": 2019})
        self.t.feedas.setReloadFile(TuMappingMediaId, tu_to_media_id_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "DYNC_monitor_url_add_media_id is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu_to_media_id: default tu[*] to media_id[2019]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set URL_WILDCARD_MEDIA_ID with aspreq_data.media_id[2019]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "common_info as_general_trans_info set media_id:[2019]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

