#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yangziqiang
@copyright: Baidu Inc
@date: 2017.07.03
"""
from lib.feedasmodule.feedas_import import *
import time

class TestWildcardUrlReplaceCase(FeedAsCase):
    """
    adv_wildcard_url_replace
    """
    OWNER = "yangziqiang"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":100})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set ocpc_api_dict stub
        ocpc_api_data = ocpc_api_dict()
        ocpc_api_data.append(**{"unit_id":123})
        ocpc_api_data.append(**{"unit_id":456})
        self.t.feedas.setReloadFile(ocpc_api_dict, ocpc_api_data)

        confdict = {
            
        }
        self.t.feedas.setConfsValue("switches", **confdict)

    def test_android_device_id_type1(self):
        """测试device_type = 1"""

        confdict = {
            "DYNC_fix_deviceid_to_imei":1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "bes_level":4,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"imei_test_123\"},"
                "{\"key\":\"device_id_type\",\"value\":\"1\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;"
                "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;"
                "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":1, "plan_id":123, "unit_id":456, "idea_id":789, "winfo_id":1, "bid": 300,
                "title":"网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~", 
                "desc":"aaa", "show_url":"", "mt_id": 4011, 
        }]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set ocpc_api_dict stub
        ocpc_api_data = ocpc_api_dict()
        ocpc_api_data.append(**{"unit_id":123})
        self.t.feedas.setReloadFile(ocpc_api_dict, ocpc_api_data)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv userid[1] unitid[456] not hit ocpc api callback"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "os_id=2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq_data.device_id =imei_test_123 from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq_data.device_id_type =1 from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "device_id_type = 1 use deviceid [imei_test_123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_android_device_id_type2(self):
        """测试device_type = 2"""

        confdict = {
            "DYNC_fix_deviceid_to_imei":1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"imei_test_123\"},"
                "{\"key\":\"device_id_type\",\"value\":\"2\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;"
                "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;"
                "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":1, "plan_id":123, "unit_id":456, "idea_id":789, "winfo_id":1, "bid": 300,
            "title":"网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~", 
                "desc":"aaa", "show_url":"", "mt_id": 4011
        }]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set ocpc_api_dict stub
        ocpc_api_data = ocpc_api_dict()
        ocpc_api_data.append(**{"unit_id":123})
        self.t.feedas.setReloadFile(ocpc_api_dict, ocpc_api_data)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv userid[1] unitid[456] not hit ocpc api callback"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "os_id=2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq_data.device_id =imei_test_123 from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq_data.device_id_type =2 from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq_data.imei is null"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_targeturl_add_bundle_id(self):
        """test_targeturl_add_bundle_id"""
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "adx_req_trans":"{\"id\":\"123\", \"mobile\":{\"app_identifier\":\"com.baidu.mobads.demo.main\"}}",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"imei_test_123\"}," 
                "{\"key\":\"app_pkg_name\",\"value\":\"com.baidu.mobads.demo.main\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:2;\
ua:ua_test_123;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
                    "DYNC_feedproxy_switch":"1",
                    "DYNC_get_enetity_id_from_proxy":"1",
                    "DYNC_url_wildcard_add_bundle_id":"1",
                    "DYNC_add_adx_trans":"1",
                    "DYNC_bundle_id_use_plaintext":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        confdict = {"search_id": "3851838982008814"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # set feedbs stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"user_id":1, "plan_id":123, "unit_id":456, "idea_id":789, "winfo_id":1,
        "bid": 300, "cmatch":545, "rank":1, "trans_form":7, "entity_id":888,
        "title":"网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~", 
        "desc":"aaa", 
        "target_url":"", 
        "show_url":"",
        "mt_id": 16511, 
        "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
        'pictures':[{'image':\
        'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
        {'image':\
        'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
        {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
        'brand':'网易游戏',\
        'target_url':\
'http://www.monitor.com/?idfa={{IDFA}}&imei={{IMEI}}&os={{OS}}&ip={{IP}}&ts={{TS}}&pid={{PLAN_ID}}\
&uid={{UNIT_ID}}&aid={{IDEA_ID}}&ua={{UA}}&akey=123456&external_flow_type={{EXTERNAL_FLOW_TYPE}}&\
click_id={{CLICK_ID}}&callback_url={{CALLBACK_URL}}&sign={{SIGN}}',\
'url': 'www.baidu.com?bundle_id={{BUNDLE_ID}}', 'app_url':'http://www.app.com/1','url_type':2,\
'app_version':6.6,'doc_id':'123456','apk_name':'阴阳师1.0.apk','app_name':'阴阳师'}"
                }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        url_wildcard_bundle_id_white_dict = UrlWildcardBundleIdWhiteDict()
        url_wildcard_bundle_id_white_dict.append(**{"customer_id":888})
        self.t.feedas.setReloadFile(UrlWildcardBundleIdWhiteDict, url_wildcard_bundle_id_white_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "fill url map bundle_id[25a9abfdd28cc667d1bdc549e9ef9fbb]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "app_sid[] not in black dict use plaintext[com.baidu.mobads.demo.main]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_monitor_url_add_rta_bid_type(self):
        """test_monitor_url_add_rta_bid_type"""
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "adx_req_trans":"{\"id\":\"123\", \"mobile\":{\"app_identifier\":\"com.baidu.mobads.demo.main\"}}",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"imei_test_123\"}," 
                "{\"key\":\"app_pkg_name\",\"value\":\"com.baidu.mobads.demo.main\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:2;\
ua:ua_test_123;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
                    "DYNC_feedproxy_switch":"1",
                    "DYNC_get_enetity_id_from_proxy":"1",
                    "DYNC_url_wildcard_add_bundle_id":"1",
                    "DYNC_add_adx_trans":"1",
                    "DYNC_bundle_id_use_plaintext":"1",
                    "DYNC_bes_add_rta_bid_type":"1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        confdict = {"search_id": "3851838982008814"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # set feedbs stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"user_id":1, "plan_id":123, "unit_id":456, "idea_id":789, "winfo_id":1,
        "bid": 300, "cmatch":545, "rank":1, "trans_form":7, "entity_id":888,
        "title":"网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~", 
        "desc":"aaa", 
        "target_url":"", 
        "show_url":"",
        "mt_id": 16511, 
        "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
        'pictures':[{'image':\
        'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
        {'image':\
        'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
        {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
        'brand':'网易游戏',\
        'target_url':\
'http://www.monitor.com/?idfa={{IDFA}}&imei={{IMEI}}&os={{OS}}&ip={{IP}}&ts={{TS}}&pid={{PLAN_ID}}\
&uid={{UNIT_ID}}&aid={{IDEA_ID}}&ua={{UA}}&akey=123456&external_flow_type={{EXTERNAL_FLOW_TYPE}}&\
click_id={{CLICK_ID}}&callback_url={{CALLBACK_URL}}&sign={{SIGN}}',\
'url': 'www.baidu.com?bundle_id={{BUNDLE_ID}}', 'app_url':'http://www.app.com/1','url_type':2,\
'app_version':6.6,'doc_id':'123456','apk_name':'阴阳师1.0.apk','app_name':'阴阳师'}"
                }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        url_wildcard_bundle_id_white_dict = UrlWildcardBundleIdWhiteDict()
        url_wildcard_bundle_id_white_dict.append(**{"customer_id":888})
        self.t.feedas.setReloadFile(UrlWildcardBundleIdWhiteDict, url_wildcard_bundle_id_white_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "fill url map rta_bid_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))