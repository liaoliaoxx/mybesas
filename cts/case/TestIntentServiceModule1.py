#!/usr/bin/env python
# -*- coding: gbk -*-
from lib.feedasmodule.feedas_import import *
import time

class TestIntentServiceModuleCase(FeedAsCase):
    """
    test intentservice module
    """
    OWNER = "menjunyi"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            #"baidu_id":"CCF834FCDDE1C485F1226960A243D4EC",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"location_type\",\"value\":\"0\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}"
                    "]}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"
            }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                "DYNC_enable_intentservice":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        # tuappsid whitelist
        tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        tuappsid_whitelist_dict.append(**{"cmatch":700, "tu":"[\ttu1\ttu2\t]", "appsid": "[\tappdis1\tappsid2\t]"})
        self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)

    def testUc2Intentservice_ad_entity(self):
        """test testUc2Intentservice """
        confdict = {
           "DYNC_enable_uc2intentserivce": "1",
           "DYNC_enable_freq_sess_intentserivce": "1",
           "DYNC_enable_show_sess_intentserivce":"1",
           "DYNC_enable_agg_sess_intentserivce":"1",
           "DYNC_enable_entity_intentserivce":"1",
           "DYNC_enable_bes_tag_intentserivce":"1",
           "DYNC_jump_usercenter":"1",
           "DYNC_add_ad_entity_to_session":"1",
           "DYNC_uc_agg_session_info": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1092].product_type",
                "5") 
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
                        "wbwsver:IE_explorer;wosver:windows;wbwsid:800;"
                        "wpt:2;cuid:CDD45B163D32D97FB59F48B9B9819E8565CD828B1FCIHJGCNKR"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        within_24h_show_time = int(time.time() - 24 * 60 * 60 + 100)
        within_24h_click_time = int(time.time() - 24 * 60 * 60 + 200)
        intentservice_data = {
        "behavior_response": {
            "ad_expose_list":[
            {"cmatch":545, "advs":[{"is_expose":True, "eshow_time":within_24h_show_time, 
                "is_click":True, "click_time":within_24h_click_time, 
                "trade1_meg":5430, "feed_ad_interest_tag":"5640", "entity":"ktv"}]},
            {"cmatch":585, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]},
            {"cmatch":588, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]}
            ]},
        "user_tag_response":{"union_user_tags":[{"id":111}, {"id":333}]},
        "intent_response":{
            "feed_short_ad_entity_list":[
                {"entity":"1_e802", "type":2, "click":1, "show":2,
                    "conv":3, "click_timestamp":within_24h_click_time, "show_timestamp":within_24h_show_time}
                ]
        }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = r'add ad_entity to agg_session_info [ktv]' # [5640]
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    
    def testUc2Intentservice_meg_trade_interest(self):
        """test testUc2Intentservice """
        confdict = {
           "DYNC_enable_uc2intentserivce": "1",
           "DYNC_enable_freq_sess_intentserivce": "1",
           "DYNC_enable_show_sess_intentserivce":"1",
           "DYNC_enable_agg_sess_intentserivce":"1",
           "DYNC_enable_entity_intentserivce":"1",
           "DYNC_enable_bes_tag_intentserivce":"1",
           "DYNC_jump_usercenter":"1",
           "DYNC_add_interest_meg_trade_to_session":"1",
           "DYNC_uc_agg_session_info": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1092].product_type",
                "5") 
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
                        "wbwsver:IE_explorer;wosver:windows;wbwsid:800;"
                        "wpt:2;cuid:CDD45B163D32D97FB59F48B9B9819E8565CD828B1FCIHJGCNKR"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        within_24h_show_time = int(time.time() - 24 * 60 * 60 + 100)
        within_24h_click_time = int(time.time() - 24 * 60 * 60 + 200)
        intentservice_data = {
        "behavior_response": {
            "ad_expose_list":[
            {"cmatch":545, "advs":[{"is_expose":True, "eshow_time":within_24h_show_time, 
                "is_click":True, "click_time":within_24h_click_time, 
                "trade1_meg":5430, "feed_ad_interest_tag":"5640"}]},
            {"cmatch":585, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]},
            {"cmatch":588, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]}
            ]},
        "user_tag_response":{"union_user_tags":[{"id":111}, {"id":333}]},
        "intent_response":{
            "feed_short_ad_entity_list":[
                {"entity":"1_e802", "type":2, "click":1, "show":2,
                    "conv":3, "click_timestamp":within_24h_click_time, "show_timestamp":within_24h_show_time}
                ]
        }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = r'add trade1_meg to agg_session_info [5430]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = r'add feed_ad_interest_tag to agg_session_info [5640]' # [5640]
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testUc2Intentservice_bes(self):
        """test testUc2Intentservice """
        confdict = {
           "DYNC_enable_uc2intentserivce": "1",
           "DYNC_enable_freq_sess_intentserivce": "1",
           "DYNC_enable_show_sess_intentserivce":"1",
           "DYNC_enable_agg_sess_intentserivce":"1",
           "DYNC_enable_entity_intentserivce":"1",
           "DYNC_enable_bes_tag_intentserivce":"1",
           "DYNC_jump_usercenter":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1092].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1092].usercenter_cmd",
                "2")
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
                        "wbwsver:IE_explorer;wosver:windows;wbwsid:800;"
                        "wpt:2;cuid:CDD45B163D32D97FB59F48B9B9819E8565CD828B1FCIHJGCNKR"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
        "behavior_response": {
            "ad_expose_list":[
            {"cmatch":545, "advs":[{"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423}]},
            {"cmatch":585, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]},
            {"cmatch":588, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]}
            ]},
        "user_tag_response":{"union_user_tags":[{"id":111}, {"id":333}]},
        "intent_response":{
            "feed_short_ad_entity_list":[
                {"entity":"1_e802", "type":2, "click":1, "show":2,
                    "conv":3, "click_timestamp":32324, "show_timestamp":6454}
                ]
        }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = r'behavior_request { request_behavior_types: FEED_AD_EXPOSE request_behavior_types: FEED_AD_EXPOSE_LQ'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testDmpLocationReplaceToIntentLocation1(self):

        """测试dmp location replace to intent location success"""
        confdict = {
                    "DYNC_add_new_intent":"1",
                    "DYNC_add_did":"1",
                    "DYNC_add_intent_location":"1",
                    "DYNC_clear_unused_field":"1",
                    "DYNC_add_pa_interest":"1",
                    "DYNC_intent_user_locations":"1",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
        "location_response": {"status": "STATUS_OK", "realtime_loc": {"pid": 1, "cid": 23, "did": 111, \
            "place_id": 12, "place_type": 1}},
        "dmp_response": {
        "is_ready_for_bda": True,
        "user_query": [{
            "basic": {
                "id": 12967183076336401909,
                "text": "耳朵响",
                "timestamp": 1580816014,
                "weight": 179,
                "source": [65536],
                "ei_id": 12967183076336401909
            },
            "ei_properties": [{
                "key_id": 340862546,
                "value_id": 1396148739546722951,
                "weight": 15
            }, {
                "key_id": 0,
                "value_id": 4191653734323794554,
                "weight": 14
            }, {
                "key_id": 0,
                "value_id": 13258874559071450403,
                "weight": 47
            }]
        }],
        "user_location": [{
            "lbs_type": "CURRENT",
            "basic": {
                "id": 0,
                "text": "水岸华庭"
            },
            "property": {
                "mct_lat_lng": {
                    "lng": 4997138.0,
                    "lat": 13675204.0
                },
                "interest_weight": 0,
                "confidence": 0.0,
                "province": 1,
                "city": 151,
                "district": 1000,
                "region": [101, 102],
                "lbs_times": [{
                    "timestamp": 1581946923
                }]
            }
        }, {
            "lbs_type": "CURRENT",
            "basic": {
                "id": 0
            },
            "property": {
                "mct_lat_lng": {
                    "lng": 4997138.0,
                    "lat": 13675204.0
                },
                "interest_weight": 0,
                "confidence": 0.0,
                "province": 21,
                "city": 151,
                "district": 2000,
                "region": [103, 104],
                "lbs_times": [{
                    "timestamp": 1581946923
                }]
            }
        }],
        "user_basic_tag": [{
            "type": 1,
            "tags": [{
                "basic": {
                    "id": 5207
                }
            }]
        }, {
            "type": 2,
            "tags": [{
                "basic": {
                    "id": 5103
                }
            }]
        }, {
            "type": 3,
            "tags": [{
                "basic": {
                    "id": 571
                }
            }]
        }],
        "user_business_tag": [{
            "type": "LOOKALIKE",
            "tags": [{
                "basic": {
                    "id": 123133836,
                    "timestamp": 1581946923
                }
            }, {
                "basic": {
                    "id": 125032463,
                    "timestamp": 1581895440,
                    "weight": 50
                },
                "property": {
                    "has_good": False
                }
            }, {
                "basic": {
                    "id": 125032464,
                    "timestamp": 1581895440,
                    "weight": 50
                },
                "property": {
                    "has_good": False
                }
            }]
        }],
        "user_app": [{
            "basic": {
                "id": 11411106028070926334,
                "text": "爱奇艺"
            },
            "categories": [91200301],
            "app_feature_type": "APP_UNINSTLL",
            "app_package": "com.qiyi.video"
        }]
        }}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "intent loc info:intent_placeid[12], intent_place_type[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after replace_dmp_location_to_intent_service, current location:mct_lat_lng {"
        "lng: 4997138"
        "lat: 13675204"
        "}"
        "interest_weight: 0"
        "confidence: 0"
        "province: 1"
        "city: 151"
        "district: 222"
        "region: 12"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "province not match, return"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans intent user_locations[status: STATUS_OK realtime_loc "\
                "{ pid: 1 cid: 23 did: 111 place_id: 12 place_type: BUSINESS }]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testUcAndIntentservice(self):
        """test testUc2Intentservice """
        confdict = {
           "DYNC_enable_uc2intentserivce": "1",
           "DYNC_enable_freq_sess_intentserivce": "1",
           "DYNC_enable_show_sess_intentserivce":"1",
           "DYNC_enable_agg_sess_intentserivce":"1",
           "DYNC_enable_entity_intentserivce":"0",
           "DYNC_enable_bes_tag_intentserivce":"1",
           "DYNC_jump_usercenter":"0",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1092].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("modules", "phase[4].module[4].identifier", "IntentServiceProcessModule")
        self.t.feedas.ModifyConfByCfmod("modules", "phase[4].module[10].identifier", "UserCenterProcessModule")
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
                        "wbwsver:IE_explorer;wosver:windows;wbwsid:800;"
                        "wpt:2;cuid:CDD45B163D32D97FB59F48B9B9819E8565CD828B1FCIHJGCNKR"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
        "behavior_response": {
            "ad_expose_list":[
            {"cmatch":545, "advs":[{"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423}]},
            {"cmatch":585, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]},
            {"cmatch":588, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]}
            ]},
        "user_tag_response":{"union_user_tags":[{"id":111}, {"id":333}]},
        "intent_response":{
            "feed_short_ad_entity_list":[
                {"entity":"1_e802", "type":2, "click":1, "show":2,
                    "conv":3, "click_timestamp":32324, "show_timestamp":6454}
                ]
        }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        AssertTrue(self.t.checker.checkWfLogfromStr("intentservice _parse_res_done true"))

    def testDislikeDataFlowIntentService(self):
        """
        testDislikeDataFlowIntentService
        """
        confdict = {
           "DYNC_enable_uc2intentserivce": "1",
           "DYNC_enable_freq_sess_intentserivce": "1",
           "DYNC_enable_show_sess_intentserivce":"1",
           "DYNC_enable_agg_sess_intentserivce":"1",
           "DYNC_enable_entity_intentserivce":"0",
           "DYNC_enable_bes_tag_intentserivce":"1",
           "DYNC_jump_usercenter":"0",
           "DYNC_ignore_video_dislike": "1",
            "DYNC_using_dislike_same_entity": "1",
            "DYNC_using_dislike_clk_count": "1",
            "DYNC_using_user_dislike_trade1_filter": "1",
            "DYNC_user_dislike_idea_for_entity": "1",
            "DYNC_enable_dislike_dataflow_from_intentservice": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1092].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "realtime_ad_cmatch_whitelist", "669,687,675,689,545,719")
        self.t.feedas.ModifyConfByCfmod("modules", "phase[4].module[4].identifier", "IntentServiceProcessModule")
        self.t.feedas.ModifyConfByCfmod("modules", "phase[4].module[10].identifier", "UserCenterProcessModule")
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
                        "wbwsver:IE_explorer;wosver:windows;wbwsid:800;"
                        "wpt:2;cuid:CDD45B163D32D97FB59F48B9B9819E8565CD828B1FCIHJGCNKR"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        show_time = int(time.time()) - 50
        eshow_time = int(time.time()) - 10
        intentservice_data = {
        "behavior_response": {
            "ad_expose_list":[
            {"cmatch":545, "advs":[{"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423}]},
            {"cmatch":585, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]},
            {"cmatch":588, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]}
            ],
            "ad_dislike_list":[
            {"cmatch":545, "advs":[{"is_expose":True, "dislike_time": eshow_time, "is_click":True, "click_time":3423,
                "is_dislike": True, "userid": 11, "ideaid": 11, "brand": 11},
                    {"is_expose":True, "dislike": eshow_time, "is_click":True, "click_time":3423,
                                    "is_dislike": True, "userid": 22, "ideaid": 22, "brand": 22},
                    {"is_expose":True, "dislike": eshow_time, "is_click":True, "click_time":3423,
                                    "is_dislike": False, "userid": 33, "ideaid": 33, "brand": 33},
                                    ]},
            {"cmatch":585, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]},
            {"cmatch":588, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]}
            ]},
            "user_tag_response":{"union_user_tags":[{"id":111}, {"id":333}]},
            "intent_response":{
                "feed_short_ad_entity_list":[
                    {"entity":"1_e802", "type":2, "click":1, "show":2,
                        "conv":3, "click_timestamp":32324, "show_timestamp":6454}
                    ]
            }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        AssertTrue(self.t.checker.checkWfLogfromStr("start parse intentservice dislike data"))
        AssertTrue(self.t.checker.checkWfLogfromStr("process insert userid[11]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("ad[33] is not dislike adv"))
        AssertTrue(self.t.checker.checkWfLogfromStr("process insert userid[22]"))

    def testDislikeNovel(self):
        """
        testDislikeNovel
        """
        confdict = {
           "DYNC_enable_uc2intentserivce": "1",
           "DYNC_enable_freq_sess_intentserivce": "1",
           "DYNC_enable_show_sess_intentserivce":"1",
           "DYNC_enable_agg_sess_intentserivce":"1",
           "DYNC_enable_entity_intentserivce":"0",
           "DYNC_enable_bes_tag_intentserivce":"1",
           "DYNC_jump_usercenter":"0",
           "DYNC_ignore_video_dislike": "1",
            "DYNC_using_dislike_same_entity": "1",
            "DYNC_using_dislike_clk_count": "1",
            "DYNC_using_user_dislike_trade1_filter": "1",
            "DYNC_user_dislike_idea_for_entity": "1",
            "DYNC_enable_dislike_dataflow_from_intentservice": "1",
            "DYNC_enable_uc2intentserivce":"1",
            "DYNC_enable_entity_intentserivce":"1",
            "DYNC_enable_intentservice":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1092].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("freq_control", "src_conf[src_id=1092].entity_explore_min_num", 1)
        self.t.feedas.ModifyConfByCfmod("freq_control", "src_conf[src_id=1092].entity_explore_base_num", 6)
        self.t.feedas.ModifyConfByCfmod("freq_control", "src_conf[src_id=1092].entity_explore_max_times", 40)
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params", "novel_ue_independent_srcids", "1092")

        self.t.feedas.ModifyConfByCfmod("global_params",
            "realtime_ad_cmatch_whitelist", "669,687,675,689,545,719")
        self.t.feedas.ModifyConfByCfmod("modules", "phase[4].module[4].identifier", "IntentServiceProcessModule")
        self.t.feedas.ModifyConfByCfmod("modules", "phase[4].module[10].identifier", "UserCenterProcessModule")
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
                        "wbwsver:IE_explorer;wosver:windows;wbwsid:800;"
                        "wpt:2;cuid:CDD45B163D32D97FB59F48B9B9819E8565CD828B1FCIHJGCNKR"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        show_time = int(time.time()) - 50
        eshow_time = int(time.time()) - 10
        intentservice_data = {
        "behavior_response": {
            "ad_expose_list":[
            {"cmatch":545, "advs":[{"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423}]},
            {"cmatch":585, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]},
            {"cmatch":588, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]}
            ],
            "ad_dislike_list":[
            {"cmatch":545, "advs":[{"is_expose":True, "dislike_time": eshow_time, "is_click":True, "click_time":3423,
                "is_dislike": True, "userid": 11, "ideaid": 11, "brand": 11},
                    {"is_expose":True, "dislike": eshow_time, "is_click":True, "click_time":3423,
                                    "is_dislike": True, "userid": 22, "ideaid": 22, "brand": 22},
                    {"is_expose":True, "dislike": eshow_time, "is_click":True, "click_time":3423,
                                    "is_dislike": False, "userid": 33, "ideaid": 33, "brand": 33},
                                    ]},
            {"cmatch":585, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]},
            {"cmatch":588, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]}
            ]},
            "user_tag_response":{"union_user_tags":[{"id":111}, {"id":333}]},
            "intent_response":{
                "feed_short_ad_entity_list":[
                    {"entity":"1_e802", "type":2, "click":1, "show":2,
                        "conv":3, "click_timestamp":32324, "show_timestamp":6454}
                    ]
            }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        AssertTrue(self.t.checker.checkWfLogfromStr("start parse intentservice dislike data"))
        AssertTrue(self.t.checker.checkWfLogfromStr("process insert userid[11]"))
        AssertTrue(self.t.checker.checkWfLogfromStr("ad[33] is not dislike adv"))
        AssertTrue(self.t.checker.checkWfLogfromStr("process insert userid[22]"))

    def testUc2Intentservice_unitid(self):
        """test testUc2Intentservice """
        confdict = {
           "DYNC_enable_uc2intentserivce": "1",
           "DYNC_enable_freq_sess_intentserivce": "1",
           "DYNC_enable_show_sess_intentserivce":"1",
           "DYNC_enable_agg_sess_intentserivce":"1",
           "DYNC_enable_entity_intentserivce":"1",
           "DYNC_enable_bes_tag_intentserivce":"1",
           "DYNC_jump_usercenter":"1",
           "DYNC_debug_uc_ctx":"1",
           "DYNC_exp_notice_test":"1",
           "DYNC_add_unitid_to_session":"1",
           "DYNC_uc_agg_session_info": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1092].product_type",
                "5") 
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
                        "wbwsver:IE_explorer;wosver:windows;wbwsid:800;"
                        "wpt:2;cuid:CDD45B163D32D97FB59F48B9B9819E8565CD828B1FCIHJGCNKR"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        within_24h_show_time = int(time.time() - 24 * 60 * 60 + 100)
        within_24h_click_time = int(time.time() - 24 * 60 * 60 + 200)
        intentservice_data = {
        "behavior_response": {
            "ad_expose_list":[
            {"cmatch":545, "advs":[{"is_expose":True, "eshow_time":within_24h_show_time, 
                "is_click":True, "click_time":within_24h_click_time, 
                "trade1_meg":5430, "feed_ad_interest_tag":"5640", "unitid":111}]},
            {"cmatch":585, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]},
            {"cmatch":588, "advs":[
                    {"is_expose":True, "eshow_time":4423, "is_click":True, "click_time":3423, "is_show":True}]}
            ]},
        "user_tag_response":{"union_user_tags":[{"id":111}, {"id":333}]},
        "intent_response":{
            "feed_short_ad_entity_list":[
                {"entity":"1_e802", "type":2, "click":1, "show":2,
                    "conv":3, "click_timestamp":within_24h_click_time, "show_timestamp":within_24h_show_time}
                ]
        }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'add unitid to agg_session_info [111]' 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

