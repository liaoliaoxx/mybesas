#! /usr/bin/env python:
# -*- coding: gbk -*-

"""
@author: liupeisen
@copyright: Baidu Inc
@date: 2020.10.20
"""
from lib.feedasmodule.feedas_import import *
import time

class TestGetuiJsonFeature(FeedAsCase):
    """ TestGetuiForBesAnn """

    OWNER = "wangwenjing05"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key": "encoded_ua_new", "value": "ua_new"},' \
                '{"key": "boot_sec_time", "value": "1660435307"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu_id"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"","value":"1288_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "bes_level":6,
            "req_num_0":4,
            "user_ip":"127.1.1.1",
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"9EE5CDEAA29D10B31F940C434A447B9D", "type":8, "crypto":3, "source":1},' # baidu_id
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_notice_add_tu_appsid_fix": "1",
            "DYNC_asp_bes_level":"1",
            "DYNC_adjust_ratio_mingtou_dangxuan":"0",
            "DYNC_bes_mingtou_adjust_ratio":"1",
            "DYNC_enable_bes_ctrq_adjust":"1",
            "DYNC_enable_feedbesroihq": "1",
            "DYNC_feedproxy_switch": "1",
            "DYNC_stra_arch_merge_dnnbesq": "1",
            "DYNC_add_new_intent":"1",
            "DYNC_enable_getui_add_active_from_intent":"1",
            "DYNC_enable_intentservice":"1",
            "DYNC_enable_set_bes_gtactive_to_log":"1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[" + \
            "plugin_name=interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[" \
                    "plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("bes_level_strategy",
            "bes_level_stra_desc[strategy_tag=2].ignore_downstream_params.ignore_feeddnnbesq", 0)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)

        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1288")

        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "1")

        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.restart()

    def testGetuiFeature(self):
        """
        testGetuiFeature, valid active app info
        json field unenable, related feature set default
        """
        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0},
                            {"name": "consume_behavior", "id": 0},]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "signal", "weight": 2, "category": "financial_planning"},
                             {"name": "truth", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186],
                            "user_vec": {"val": [0.115790, 0.745778, 0.501154]},
                            "items": [
                                {"appid": 11579007277652786164, "idf": 0.5,
                                    "act_days": [0, 0, 0, 0, 0], "notact_days": [3, 7, 15, 30, 90],
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 7457780299815119501, "idf": 0.3,
                                    "act_days": [1, 3, 8, 15, 60], "notact_days": [3, 7, 15, 30, 90],
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 5011545345930147186, "idf": 0.8,
                                    "act_days": [2, 2, 2, 2, 2], "notact_days": [3, 7, 15, 30, 90],
                                    "unknown_days": [3, 7, 15, 30, 60]}
                            ]
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        # getui_applist_category dict
        getui_applist_category_dict = GetuiApplistCategoryDict()
        getui_applist_category_dict.append(**{"appid":11579007277652786164, "category":"social"})
        getui_applist_category_dict.append(**{"appid":7457780299815119501, "category":"social"})
        getui_applist_category_dict.append(**{"appid":5011545345930147186, "category":"social"})
        self.t.feedas.setReloadFile(GetuiApplistCategoryDict, getui_applist_category_dict)

        # getui_applist_tradename dict
        getui_applist_tradename_dict = GetuiApplistTradenameDict()
        getui_applist_tradename_dict.append(**{"appid":11579007277652786164, "trade1":"阅读", "trade2":"小说阅读"})
        getui_applist_tradename_dict.append(**{"appid":7457780299815119501, "trade1":"中学教育", "trade2":"初中教育"})
        getui_applist_tradename_dict.append(**{"appid":5011545345930147186, "trade1":"义务教育", "trade2":"K12"})
        self.t.feedas.setReloadFile(GetuiApplistTradenameDict, getui_applist_tradename_dict)


        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":1, "unit_id": 11, "idea_id": 1, "ad_lib_src": 1},
                  {"user_id":2, "unit_id": 22, "idea_id": 2, "ad_lib_src": 2},
                  {"user_id":3, "unit_id": 33, "idea_id": 3, "ad_lib_src": 3}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "intent_ctx[interest] size[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add feature interest_activelevel value [signal:2truth:1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feature:getui interest[2],install_applist[3],active_applist[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature gt_active_applist value [7457780299815119501:1-3-8-15-605011545345930147186:2-2-2-2-2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "getui category[social] active appid[11579007277652786164]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "getui category[social] appid[11579007277652786164] active 0 days"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "getui category[social] active appid[7457780299815119501]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "getui category[social] active appid[5011545345930147186]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature social_active_pattern value [3-5-10-17-62]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature game_active_pattern value [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature finance_active_pattern value [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature education_active_pattern value [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv url_from_json exception then set default"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv videoid_from_json exception then set default"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv adappid_from_json_apkname exception then set default"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "getui trade1[中学教育] installed appid[7457780299815119501] hit target trade[教育]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "getui trade1[义务教育] installed appid[5011545345930147186] hit target trade[教育]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature education_installed_applist value [7457780299815119501,5011545345930147186]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "getui trade1[阅读] installed appid[11579007277652786164] hit target trade[阅读]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature reading_installed_applist value [11579007277652786164]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature finance_installed_applist value [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "installed appid[7457780299815119501] trade1 [中学教育]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "installed appid[7457780299815119501] trade2 [初中教育]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature installed_gttradelist_trade1 value [阅读,中学教育,义务教育]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature installed_gttradelist_trade2 value [小说阅读,初中教育,K12]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print set bes active_applist"\
                "[7457780299815119501:1-3-8-15-60\0035011545345930147186:2-2-2-2-2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print set bes active_applist_category[3-5-10-17-62\003-\003-\003-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testJsonFeature(self):
        """
        testGetuiFeature
        testGetuiFeature, no  active app info, related feature set default
        json field enable, related feature valid
        """
        getui_apkname_appid_dict = GetuiApknameAppidDict()
        getui_apkname_appid_dict.append(**{"apkname":"ss.baidu.com", "appid":74520101010})
        getui_apkname_appid_dict.append(**{"apkname":"ss.pomelo.com", "appid":74520666666})
        getui_apkname_appid_dict.append(**{"apkname":"ss.autumn.com", "appid":74520888888})
        self.t.feedas.setReloadFile(GetuiApknameAppidDict, getui_apkname_appid_dict)

        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
        }

    def testJsonFeature(self):
        """
        testGetuiFeature
        testGetuiFeature, no  active app info, related feature set default
        json field enable, related feature valid
        """
        getui_apkname_appid_dict = GetuiApknameAppidDict()
        getui_apkname_appid_dict.append(**{"apkname":"ss.baidu.com", "appid":74520101010})
        getui_apkname_appid_dict.append(**{"apkname":"ss.pomelo.com", "appid":74520666666})
        getui_apkname_appid_dict.append(**{"apkname":"ss.autumn.com", "appid":74520888888})
        self.t.feedas.setReloadFile(GetuiApknameAppidDict, getui_apkname_appid_dict)

        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_extract_url_apk_videoid_from_json", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_huawei_index_fea", 1)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0},
                            {"name": "consume_behavior", "id": 0},]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "signal", "weight": 2, "category": "financial_planning"},
                             {"name": "truth", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186],
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11, "plan_id": 12, "unit_id": 13, "winfo_id": 14, "idea_id": 15, "bid": 300,
                "title":"baichuan title", "desc":"baichuan ads desc",
                "target_url":"https://www.baidu.com",
                "show_url":"www.baidu.com",
                "mt_id": 3, "mt_json": "{'title':'test_title', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'apk_name':'ss.baidu.com', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 21, "plan_id": 22, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"} \
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "intent_ctx[interest] size[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add feature interest_activelevel value [signal:2truth:1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feature:getui interest[2],install_applist[0],active_applist[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature gt_active_applist value [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature social_active_pattern value [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature game_active_pattern value [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature finance_active_pattern value [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature education_active_pattern value [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[23] ideaid[25] feature "\
                "url_from_json[http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[13] ideaid[15] feature "\
                "url_from_json[http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[13] ideaid[15] feature videoid_from_json[66666]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[23] ideaid[25] feature videoid_from_json[57589]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[13] ideaid[15] feature adappid_from_json_apkname[74520101010]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[23] ideaid[25] feature adappid_from_json_apkname[74520666666]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[13] ideaid[15] feature apk_name_from_json[ss.baidu.com]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[23] ideaid[25] feature apk_name_from_json[ss.pomelo.com]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testJsonFeatureNonebes(self):
        """
        testJsonFeature
        json field enable, but not bes flow, related feature unvalid
        """
        getui_apkname_appid_dict = GetuiApknameAppidDict()
        getui_apkname_appid_dict.append(**{"apkname":"ss.baidu.com", "appid":74520101010})
        getui_apkname_appid_dict.append(**{"apkname":"ss.pomelo.com", "appid":74520666666})
        getui_apkname_appid_dict.append(**{"apkname":"ss.autumn.com", "appid":74520888888})
        self.t.feedas.setReloadFile(GetuiApknameAppidDict, getui_apkname_appid_dict)

        confdict = {
            "src_id_0":1092
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_extract_url_apk_videoid_from_json", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_add_ad_app_id_to_asp_log", 1)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0},
                            {"name": "consume_behavior", "id": 0},]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "signal", "weight": 2, "category": "financial_planning"},
                             {"name": "truth", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186],
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11, "plan_id": 12, "unit_id": 13, "winfo_id": 14, "idea_id": 15, "bid": 300,
                "title":"baichuan title", "desc":"baichuan ads desc",
                "target_url":"https://www.baidu.com",
                "show_url":"www.baidu.com",
                "mt_id": 3, "mt_json": "{'title':'test_title', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'apk_name':'ss.baidu.com', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 21, "plan_id": 22, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"} \
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "get adv unitid[23] ideaid[25] feature "\
                "url_from_json[http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[13] ideaid[15] feature "\
                "url_from_json[http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[13] ideaid[15] feature videoid_from_json[66666]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[23] ideaid[25] feature videoid_from_json[57589]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[13] ideaid[15] feature adappid_from_json_apkname[74520101010]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[23] ideaid[25] feature adappid_from_json_apkname[74520666666]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set_ad_app_id is [74520101010]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set_ad_app_id is [74520666666]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

    def testTargetUrlRaw(self):
        """
        testTargetUrlRaw
        adv target_url is encoded,target_url_raw is decoded
        """
        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11, "plan_id": 12, "unit_id": 13, "winfo_id": 14, "idea_id": 15, "bid": 300,
                "title":"baichuan title", "desc":"baichuan ads desc",
                "show_url":"www.baidu.com",
                "target_url":"https://www.baidu.com",
                "mt_id": 3, "mt_json": "{'title':'test_title', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'apk_name':'ss.baidu.com', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 21, "plan_id": 22, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"} \
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv target url after ctrstat_encode:https%3A%2F%2Fwww%2Ebaidu%2Ecom"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "decode target_url success:[https://www.baidu.com]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testMediaPv(self):
        """
        testMediaPv
        """
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"crowd_tags","value":"4#58|6#10|10#1"},' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu_id"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"","value":"1288_appsid"}]}]}'
        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
            "general_trans_data":general_trans_data
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        #"DYNC_get_media_pv":"1"
        confdict = {
            "DYNC_parse_crowd_tags":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11, "plan_id": 12, "unit_id": 13, "winfo_id": 14, "idea_id": 15, "bid": 300,
                "title":"baichuan title", "desc":"baichuan ads desc",
                "show_url":"www.baidu.com",
                "target_url":"https://www.baidu.com",
                "mt_id": 3, "mt_json": "{'title':'test_title', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'apk_name':'ss.baidu.com', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 21, "plan_id": 22, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"} \
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "get_media_pv tag[6], value[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testMediaPvNotValid(self):
        """
        testMediaPv crowd_tags empty
        """
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"crowd_tags","value":"4#58|8#10|10#1"},' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu_id"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"","value":"1288_appsid"}]}]}'
        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
            "general_trans_data":general_trans_data
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        #"DYNC_get_media_pv":"1"
        confdict = {
            "DYNC_parse_crowd_tags":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11, "plan_id": 12, "unit_id": 13, "winfo_id": 14, "idea_id": 15, "bid": 300,
                "title":"baichuan title", "desc":"baichuan ads desc",
                "show_url":"www.baidu.com",
                "target_url":"https://www.baidu.com",
                "mt_id": 3, "mt_json": "{'title':'test_title', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'apk_name':'ss.baidu.com', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 21, "plan_id": 22, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"} \
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "get_media_pv tag fail, set value[-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testCachetypeFeature(self):
        """ test cache"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu_id"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"","value":"1288_appsid"}]}]}'
        confdict = {
                "DYNC_component_mt": 1,
                "DYNC_bes_random_truncate": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_add_bes_cache_by_tu": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_cache_tu_assemble": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.InsertConfByCfmod("strategy_plugin",
            "[gid_conf[gid=1].stra_desc[name=truncate].plugin_desc[plugin_name="
                    "default_show_control].plugin_params]", '')
        self.t.feedas.InsertConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=truncate].plugin_desc[plugin_name="
                    "default_show_control].plugin_params.random_truncate_coefficient", 3.0)
        tuMappingDict = TuMappingDict()
        tuMappingDict.append(**{"tu": "6141074", "mapping_tu": "123456"})
        self.t.feedas.setReloadFile(TuMappingDict, tuMappingDict)
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)
        update = {"cache_adv_list": [{"ideaid": 1,
            "matchtype": 0, "winfoid": 2, "bucket": 1, "orig_ctrq": 1, "orig_roiq": 2}]}
        redisStubData.setData("idfa_test_123_123456", update)
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1, "bid":4200, "ad_type":188, "plan_id": 1, "unit_id": 1, "mining_type": 60},
                {"idea_id":222, "bid":900, "ad_type":188, "plan_id": 2, "unit_id": 2, "mining_type": 60},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 3, "unit_id": 3, "mining_type": 60},
                {"idea_id":444, "bid":900, "ad_type":188, "plan_id": 4, "unit_id": 4, "mining_type": 60},
                {"idea_id":555, "bid":900, "ad_type":188, "plan_id": 5, "unit_id": 5, "mining_type": 60},
                {"idea_id":666, "bid":900, "ad_type":188, "plan_id": 6, "unit_id": 6, "mining_type": 60},
                {"idea_id":777, "bid":900, "ad_type":188, "plan_id": 7, "unit_id": 7, "mining_type": 60},
                {"idea_id":888, "bid":900, "ad_type":188, "plan_id": 8, "unit_id": 8, "mining_type": 60},
                {"idea_id":999, "bid":900, "ad_type":188, "plan_id": 9, "unit_id": 9, "mining_type": 60},
                {"idea_id":1000, "bid":900, "ad_type":188, "plan_id": 10, "unit_id": 10, "mining_type": 60},
                {"idea_id":231, "bid":900, "ad_type":188, "plan_id": 11, "unit_id": 11, "mining_type": 60},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 12, "unit_id": 11, "mining_type": 60}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "get cache_type default value"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testJsonFeature2(self):
        """
        testGetuiFeature
        testGetuiFeature, no  active app info, related feature set default
        json field enable, related feature valid
        """
        getui_apkname_appid_dict = GetuiApknameAppidDict()
        getui_apkname_appid_dict.append(**{"apkname":"ss.baidu.com", "appid":74520101010})
        getui_apkname_appid_dict.append(**{"apkname":"ss.pomelo.com", "appid":74520666666})
        getui_apkname_appid_dict.append(**{"apkname":"ss.autumn.com", "appid":74520888888})
        self.t.feedas.setReloadFile(GetuiApknameAppidDict, getui_apkname_appid_dict)

        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_extract_url_apk_videoid_from_json", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_get_videoinfo_from_json", 1)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0},
                            {"name": "consume_behavior", "id": 0},]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "signal", "weight": 2, "category": "financial_planning"},
                             {"name": "truth", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186],
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11, "plan_id": 12, "unit_id": 13, "winfo_id": 14, "idea_id": 15, "bid": 300,
                "title":"baichuan title", "desc":"baichuan ads desc",
                "target_url":"https://www.baidu.com",
                "show_url":"www.baidu.com",
                "mt_id": 3, "mt_json": "{'title':'test_title', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'apk_name':'ss.baidu.com', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'video_url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}], \
                        'item':[{'url':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 21, "plan_id": 22, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"} \
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "intent_ctx[interest] size[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add feature interest_activelevel value [signal:2truth:1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feature:getui interest[2],install_applist[0],active_applist[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature gt_active_applist value [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature social_active_pattern value [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature game_active_pattern value [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature finance_active_pattern value [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature education_active_pattern value [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[23] ideaid[25] feature "\
                "url_from_json[http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[13] ideaid[15] feature "\
                "url_from_json[http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[13] ideaid[15] feature videoid_from_json[66666]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[23] ideaid[25] feature videoid_from_json[57589]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[13] ideaid[15] feature adappid_from_json_apkname[74520101010]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[23] ideaid[25] feature adappid_from_json_apkname[74520666666]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # test video_url & item_url
        exp_str = "get adv unitid[13] ideaid[15] feature item_url_from_json"\
                "[http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[23] ideaid[25] feature item_url_from_json[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get adv unitid[13] ideaid[15] feature video_url_from_json"\
                "[http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv unitid[23] ideaid[25] feature video_url_from_json[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_deeplink_domain_to_apk_name_dict_before_predictor(self):
        """test_bes_deeplink_domain_to_apk_name_dict_before_predictor"""
        getui_apkname_appid_dict = GetuiApknameAppidDict()
        getui_apkname_appid_dict.append(**{"apkname":"ss.baidu.com", "appid":74520101010})
        getui_apkname_appid_dict.append(**{"apkname":"ss.pomelo.com", "appid":74520666666})
        getui_apkname_appid_dict.append(**{"apkname":"ss.autumn.com", "appid":74520888888})
        self.t.feedas.setReloadFile(GetuiApknameAppidDict, getui_apkname_appid_dict)

        bes_deeplink_domain_to_apk_name_dict = BesDeeplinkDomainToApkNameDict()
        bes_deeplink_domain_to_apk_name_dict.append(**{"domain":"baiduboxapp://", "apk_name":"baiduboxapp_apk_name"})
        self.t.feedas.setReloadFile(BesDeeplinkDomainToApkNameDict, bes_deeplink_domain_to_apk_name_dict)


        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_extract_url_apk_videoid_from_json", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeplink_adv_fill_apk_name_before_predictor", "1")

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0},
                            {"name": "consume_behavior", "id": 0},]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "signal", "weight": 2, "category": "financial_planning"},
                             {"name": "truth", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186],
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11, "plan_id": 12, "unit_id": 13, "winfo_id": 14, "idea_id": 15, "bid": 300,
                "title":"baichuan title", "desc":"baichuan ads desc",
                "target_url":"https://www.baidu.com",
                "show_url":"www.baidu.com",
                "mt_id": 3, "mt_json": "{'title':'test_title', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'na_url':'baiduboxapp://asdasdnada', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 21, "plan_id": 22, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'na_url':'baiduboxapp://asdasdnada', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"} \
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "besas: bes deeplink adv fill apk_name through na_url[baiduboxapp://asdasdnada]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: substr domain[baiduboxapp://] success"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: bes deeplink domain[baiduboxapp://],find apk_name[baiduboxapp_apk_name]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_userid_to_apk_name_dict_before_predictor(self):
        """test_bes_deeplink_domain_to_apk_name_dict_before_predictor"""
        getui_apkname_appid_dict = GetuiApknameAppidDict()
        getui_apkname_appid_dict.append(**{"apkname":"ss.baidu.com", "appid":74520101010})
        getui_apkname_appid_dict.append(**{"apkname":"ss.pomelo.com", "appid":74520666666})
        getui_apkname_appid_dict.append(**{"apkname":"ss.autumn.com", "appid":74520888888})
        self.t.feedas.setReloadFile(GetuiApknameAppidDict, getui_apkname_appid_dict)

        bes_deeplink_domain_to_apk_name_dict = BesDeeplinkDomainToApkNameDict()
        bes_deeplink_domain_to_apk_name_dict.append(**{"domain":"123456", "apk_name":"bilibili_apk_name"})
        bes_deeplink_domain_to_apk_name_dict.append(**{"domain":"987654", "apk_name":"jd_apk_name"})
        self.t.feedas.setReloadFile(BesDeeplinkDomainToApkNameDict, bes_deeplink_domain_to_apk_name_dict)


        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_extract_url_apk_videoid_from_json", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeplink_adv_fill_apk_name_before_predictor", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_xiutan_fill_apk_name_before_predictor", "1")

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0},
                            {"name": "consume_behavior", "id": 0},]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "signal", "weight": 2, "category": "financial_planning"},
                             {"name": "truth", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186],
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11, "plan_id": 12, "unit_id": 13, "winfo_id": 14, "user_id": 123456,
                "idea_id": 15, "bid": 300,
                "title":"baichuan title", "desc":"baichuan ads desc",
                "target_url":"https://www.baidu.com",
                "show_url":"www.baidu.com",
                "mt_id": 3, "mt_json": "{'title':'test_title', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'na_url':'baiduboxapp://asdasdnada', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 21, "plan_id": 22, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'na_url':'baiduboxapp://asdasdnada', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"} \
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "besas: find domain[baiduboxapp://] failed"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: bes userid[123456],find apk_name[bilibili_apk_name]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_video_mmdict_and_tag_dict_before_predictor(self):
        """test_bes_video_mmdict_and_tag_dict_before_predictor"""
        video_mmdict_dict = VideoMmdictDict()

        video_mmdict_dict.append(**{"id": "http://fc-video.cdn.bcebos.com/18cd76f86574e177343ea9882669f0a7.mp4",\
        "s_mmdict": "s_1_7469,s_2_5085,s_3_8112,s_4_1512", "m_mmdict":\
        "m_0_306,m_1_306_72,m_2_306_183,m_3_306_204,m_4_306_127",\
        "l_mmdict": "l_0_916,l_1_916_184,l_2_916_22,l_3_916_97,l_4_916_192"})

        video_mmdict_dict.append(**{"id": "test_title", "s_mmdict": "s_1_7469,s_2_5085,s_3_8112,s_4_1512",\
        "m_mmdict": "m_0_306,m_1_306_72,m_2_306_183,m_3_306_204,m_4_306_127", "l_mmdict":\
        "l_0_916,l_1_916_184,l_2_916_22,l_3_916_97,l_4_916_192"})

        self.t.feedas.setReloadFile(VideoMmdictDict, video_mmdict_dict)
        video_tag_dict = VideoTagDict()
        video_tag_dict.append(**{'video_url':'http://fc-video.cdn.bcebos.com/18cd76f86574e177343ea9882669f0a7.mp4',\
        'vid_price_advantage': 'vid_price_advantage_val', 'vid_ending': 'vid_ending_val', 'vid_brightness':\
        'vid_brightness_val', 'vid_gender': 'vid_gender_val', 'vid_introduction_method': 'vid_introduction_method_val',\
        'vid_sell_point': 'vid_sell_point_val', 'vid_format': 'vid_format_val', 'vid_marketing': 'vid_marketing_val',\
        'vid_age': 'vid_age_val'})
        self.t.feedas.setReloadFile(VideoTagDict, video_tag_dict)

       # getui_apkname_appid_dict = GetuiApknameAppidDict()
       # getui_apkname_appid_dict.append(**{"apkname":"ss.baidu.com", "appid":74520101010})
       # getui_apkname_appid_dict.append(**{"apkname":"ss.pomelo.com", "appid":74520666666})
       # getui_apkname_appid_dict.append(**{"apkname":"ss.autumn.com", "appid":74520888888})
       # self.t.feedas.setReloadFile(GetuiApknameAppidDict, getui_apkname_appid_dict)

       # bes_deeplink_domain_to_apk_name_dict = BesDeeplinkDomainToApkNameDict()
       # bes_deeplink_domain_to_apk_name_dict.append(**{"domain":"baiduboxapp://", "apk_name":"baiduboxapp_apk_name"})
       # self.t.feedas.setReloadFile(BesDeeplinkDomainToApkNameDict, bes_deeplink_domain_to_apk_name_dict)

        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_extract_url_apk_videoid_from_json", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_get_videoinfo_from_json", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeplink_adv_fill_apk_name_before_predictor", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_get_title_video_mmdict_from_dict", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_get_video_tag_from_dict", 1)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0},
                            {"name": "consume_behavior", "id": 0},]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "signal", "weight": 2, "category": "financial_planning"},
                             {"name": "truth", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186],
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11, "plan_id": 12, "unit_id": 13, "winfo_id": 14, "idea_id": 15, "bid": 300,
                "title":"test_title", "desc":"baichuan ads desc",
                "target_url":"https://www.baidu.com",
                "show_url":"www.baidu.com",
                "mt_id": 3, "mt_json": "{'title':'test_title', 'video_url':'http://fc-video.cdn.bcebos.com/18cd76f86574e177343ea9882669f0a7.mp4', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'na_url':'baiduboxapp://asdasdnada', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 21, "plan_id": 22, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'na_url':'baiduboxapp://asdasdnada', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"} \
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "get mmdict by video_url, video_url[http://fc-video.cdn.bcebos.com/"\
            "18cd76f86574e177343ea9882669f0a7.mp4]" \
            " video_s_mmdict[s_1_7469,s_2_5085,s_3_8112,s_4_1512] video_m_mmdict[m_0_306,m_1_306_72,m_2_306_183,m_3_306_204," \
            "m_4_306_127] video_l_mmdict[l_0_916,l_1_916_184,l_2_916_22,l_3_916_97,l_4_916_192]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get mmdict by title, title[test_title] title_s_mmdict[s_1_7469,s_2_5085,s_3_8112,s_4_1512]"\
        " title_m_mmdict[m_0_306,m_1_306_72,m_2_306_183,m_3_306_204,m_4_306_127] title_l_mmdict[l_0_916,l_1_916_184,"\
        "l_2_916_22,l_3_916_97,l_4_916_192]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get tag by video_url, video_url[test_title] vid_brightness[vid_brightness_val]"\
        " vid_gender[vid_gender_val] vid_age[vid_age_val] vid_format[vid_format_val] vid_price_advantage[vid_price_advantage_val]"\
        " vid_sell_point[vid_sell_point_val] vid_introduction_method[vid_introduction_method_val] vid_ending[vid_ending_val]"\
        " vid_marketing[vid_marketing_val]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAdCvIdTypeFromMonitorUrl(self):
        """
        testGetuiFeature
        testGetuiFeature, no  active app info, related feature set default
        json field enable, related feature valid
        """
        mt_group = "[{'mt':'16515','size_group':[{'width':'1140','height':'640'}, \
                {'width':'960','height':'640'}]}, \
                {'mt':'3177','size_group':[{'width':'960','height':'640'},\
                {'width':'600','height':'500'}]}, \
                {'mt':'3176','size_group':[{'width':'300','height':'200'},\
                {'width':'200','height':'100'}]} ]"

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key": "encoded_ua_new", "value": "ua_new"},' \
                '{"key": "boot_sec_time", "value": "1660435307"},' \
                '{"key": "os_id", "value": "1"},' \
                '{"key": "os_id", "value": "1"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu_id"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"","value":"1288_appsid"}]},' \
                    '{"key":"mt_group","value":"%s"}]}' % (mt_group)
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "bes_level":6,
            "req_num_0":4,
            "user_ip":"127.1.1.1",
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"9EE5CDEAA29D10B31F940C434A447B9D", "type":8, "crypto":3, "source":1},' # baidu_id
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        bes_tu_mt_info_dict = BesTuMtInfoDict()
        bes_tu_mt_info_dict.append(**{"src_id":"1288", "tu": "*", "mt_size_info":
            "[\t3176\t0\t0\t16515\t0\t0\t]"})
        self.t.feedas.setReloadFile(BesTuMtInfoDict, bes_tu_mt_info_dict)

        mt_group_size_info_dict = MtGroupSizeInfo()
        mt_group_size_info_dict.append(**{"mt_id":"16515", "pic_info":"[\t1140\t640\t960\t640\t]"})
        mt_group_size_info_dict.append(**{"mt_id":"3177", "pic_info":"[\t600\t300\t960\t640\t]"})
        mt_group_size_info_dict.append(**{"mt_id":"3176", "pic_info":"[\t200\t100\t]"})
        self.t.feedas.setReloadFile(MtGroupSizeInfo, mt_group_size_info_dict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=adv_position_change_retro]."\
                "plugin_desc[plugin_name=process_position].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=filter].plugin_desc[plugin_name=thr_filter]."\
                        "plugin_params.match_type_params[match_type=1].ctr_thr", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=filter].plugin_desc[plugin_name=thr_filter]."\
                        "plugin_params.match_type_params[match_type=1].cpm_thr", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[2].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1288].stra_desc[name=truncate]."\
                    "plugin_desc[plugin_name=default_show_control].alive", "1")
        self.t.feedas.ModifyConfByCfmod("feed_src_info",
            "feed_src_conf[src_id=1288].as_truncate_num", 3)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_device_id_ori_type", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_get_ad_idtype_from_monitor_url", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_get_media_idtype", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_rta_ios_add_caid_aaid_bt_ut", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_configurable_wildcard_from_afd", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_adjust_mt_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_mt_mulit_size_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_dev_entity_shop_log", "1")

        self.t.feedas.ModifyConfByCfmod("global_params", "print_asq_ed_srcids", 1288)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0},
                            {"name": "consume_behavior", "id": 0},]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "signal", "weight": 2, "category": "financial_planning"},
                             {"name": "truth", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186],
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)


        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11, "plan_id": 12, "unit_id": 13, "winfo_id": 14, "idea_id": 15, "bid": 300,
                "title":"baichuan title", "desc":"baichuan ads desc",
                "target_url":"https://www.baidu.com",
                "show_url":"www.baidu.com",
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'apk_name':'ss.baidu.com', \
                        'monitor_url':'https://wcp.taobao.com/adstrack/track.json?channel=2200803434111&taskId=32768&app=1&action=2&idfa={{IDFA}}&imeiMd5={{IMEI_MD5}}&ip={{IP}}&ua={{UA}}&userid={{USER_ID}}&adid={{PLAN_ID}}&cid={{IDEA_ID}}&clickId={{CLICK_ID}}&callbackUrl={{CALLBACK_URL}}&advertiserId={{USER_ID}}&requestId={{CLICK_ID}}&oaid={{OAID}}&androidIdMd5={{ANDROID_ID_MD5}}&macMd5=__MAC__&mac1Md5={{MAC_MD5}}&timestamp={{TS}}&adAgent=tb_xinpuhulian&rtaId=__SID__&sign={{SIGN}}&groupId={{UNIT_ID}}&akey=NDEyNzMwNzY=', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 21, "plan_id": 22, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'monitor_url':'http://datapost.biliapi.com/api/baidu_feedback?platform=3&appid_bili=1&mac_md5={{MAC_MD5}}&imei_md5={{IMEI_MD5}}&imei_md5=__IMEI__&os={{OS}}&ip={{IP}}&ua={{UA}}&android_id={{ANDROID_ID}}&ts={{TS}}&userid={{USER_ID}}&pid={{PLAN_ID}}&uid={{UNIT_ID}}&aid={{IDEA_ID}}&click_id={{CLICK_ID}}&callback_url={{CALLBACK_URL}}&sign={{SIGN}}&oaid=__OAID__&media_id={{MEDIA_ID}}&rta_exp={{RTA_EXP}}&rta_expid={{RTA_EXPID}}&rta_trace_id=__SID__&akey=NDI4NDgxNTc=', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 31, "plan_id": 32, "unit_id": 33, "winfo_id": 34, "idea_id": 35, "atp_id":36, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'monitor_url':'http://datapost.biliapi.com/api/baidu_feedback?platform=3&appid_bili=1&mac_md5={{MAC_MD5}}&imei_md5={{IMEI_MD5}}&os={{OS}}&ip={{IP}}&ua={{UA}}&android_id={{ANDROID_ID}}&ts={{TS}}&userid={{USER_ID}}&pid={{PLAN_ID}}&uid={{UNIT_ID}}&aid={{IDEA_ID}}&click_id={{CLICK_ID}}&callback_url={{CALLBACK_URL}}&sign={{SIGN}}&oaid=__OAID__&media_id={{MEDIA_ID}}&rta_exp={{RTA_EXP}}&rta_expid={{RTA_EXPID}}&rta_trace_id=__SID__&akey=NDI4NDgxNTc=', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"} \
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "type[imei] is_valid[0], is_md5_valid[0], id_source[-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "type[oaid] is_valid[1], is_md5_valid[1], id_source[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "type[imei2] is_valid[0], is_md5_valid[1], id_source[-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "type[cuid] is_valid[1], is_md5_valid[1], id_source[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "type_info traverse key[bt], value1[0], value2[-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "type_info traverse key[ut], value1[0], value2[-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "type_info traverse key[ua], value1[1], value2[-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "type_info traverse key[ip], value1[1], value2[-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "type_info_map[imei2] is_valid[0], id_source[-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "type_info_map[imei2_md5] is_valid[1], id_source[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "imei_md5 invalid and use imei2_md5, after replace type[imei_md5] is_valid[1], id_source[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "idtype [bt] in thread data type_info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "idtype [ut] in thread data type_info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "media_idtype_info[oaid:1:2imei:0:-1idfa:0:-1caid:0:-1cuid:1:1oaid_md5:1:2"\
                "imei_md5:1:1idfa_md5:0:-1caid_md5:0:-1cuid_md5:1:1bt:0:-1ut:0:-1ua:1:-1ip:1:-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "media_valid_idtype_info[oaid:2cuid:1oaid_md5:2imei_md5:1cuid_md5:1ua:-1ip:-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[15], monitor_url_from_json[https://wcp.taobao.com/adstrack/track.json?channel="\
                "2200803434111&taskId=32768&app=1&action=2&idfa={{IDFA}}&imeiMd5={{IMEI_MD5}}&ip={{IP}}"\
                "&ua={{UA}}&userid={{USER_ID}}&adid={{PLAN_ID}}&cid={{IDEA_ID}}&clickId={{CLICK_ID}}&"\
                "callbackUrl={{CALLBACK_URL}}&advertiserId={{USER_ID}}&requestId={{CLICK_ID}}&oaid="\
                "{{OAID}}&androidIdMd5={{ANDROID_ID_MD5}}&macMd5=__MAC__&mac1Md5={{MAC_MD5}}&timestamp="\
                "{{TS}}&adAgent=tb_xinpuhulian&rtaId=__SID__&sign={{SIGN}}&groupId={{UNIT_ID}}&akey=NDEyNzMwNzY=]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[25], monitor_url_from_json[http://datapost.biliapi.com/api/baidu_feedback?platform=3&"\
                "appid_bili=1&mac_md5={{MAC_MD5}}&imei_md5={{IMEI_MD5}}&imei_md5=__IMEI__&os={{OS}}&ip={{IP}}&ua={{UA}}&android_id="\
                "{{ANDROID_ID}}&ts={{TS}}&userid={{USER_ID}}&pid={{PLAN_ID}}&uid={{UNIT_ID}}&aid={{IDEA_ID}}&"\
                "click_id={{CLICK_ID}}&callback_url={{CALLBACK_URL}}&sign={{SIGN}}&oaid=__OAID__&media_id="\
                "{{MEDIA_ID}}&rta_exp={{RTA_EXP}}&rta_expid={{RTA_EXPID}}&rta_trace_id=__SID__&akey=NDI4NDgxNTc=]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "wildcard_idtype_map element [__IMEI__] in monitor url, "\
                "so insert idtype [imei_md5] into ad_req_idtype_set"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "wildcard_idtype_map element [{IMEI_MD5}] in monitor url, "\
                "so insert idtype [imei_md5] into ad_req_idtype_set"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "wildcard_idtype_map element [{IP}] in monitor url, "\
                "so insert idtype [ip] into ad_req_idtype_set"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "wildcard_idtype_map element [{UA}] in monitor url, "\
                "so insert idtype [ua] into ad_req_idtype_set"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_req_idtype_set traverse, idtype [idfa] in set"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_req_idtype_set traverse, idtype [imei_md5] in set"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad[25], all_idtype_info[oaid:1:2:1imei:0:-1:0idfa:0:-1:0"\
                "caid:0:-1:0cuid:1:1:0oaid_md5:1:2:0imei_md5:1:1:1idfa_md5:"\
                "0:-1:0caid_md5:0:-1:0cuid_md5:1:1:0bt:0:-1:0ut:0:-1:0ua:"\
                "1:-1:1ip:1:-1:1], ad_media_matched_idtype_info[oaid:1:2imei_md5:"\
                "1:1ua:1:-1ip:1:-1], ad_media_matched_valid_idtype_info[oaid:"\
                "2imei_md5:1ua:-1ip:-1], ad_idtype_num[4], ad_media_matched_idtype_num[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad[15], all_idtype_info[oaid:1:2:1imei:0:-1:0idfa:0:-1:1"\
                "caid:0:-1:0cuid:1:1:0oaid_md5:1:2:0imei_md5:1:1:1idfa_md5:"\
                "0:-1:0caid_md5:0:-1:0cuid_md5:1:1:0bt:0:-1:0ut:0:-1:0ua:"\
                "1:-1:1ip:1:-1:1], ad_media_matched_idtype_info[oaid:1:2idfa:0:"\
                "-1imei_md5:1:1ua:1:-1ip:1:-1], ad_media_matched_valid_idtype_info"\
                "[oaid:2imei_md5:1ua:-1ip:-1], ad_idtype_num[5], ad_media_matched_idtype_num[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get media_idtype_info[oaid:1:2imei:0:-1idfa:0:-1"\
                "caid:0:-1cuid:1:1oaid_md5:1:2imei_md5:1:1idfa_md5"\
                ":0:-1caid_md5:0:-1cuid_md5:1:1bt:0:-1ut:0:-1ua:1:-1ip:1:-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get media_valid_idtype_info[oaid:2cuid:1oaid_md5:2"\
                "imei_md5:1cuid_md5:1ua:-1ip:-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get all_idtype_info[oaid:1:2:1imei:0:-1:0idfa:0:-1:1"\
                "caid:0:-1:0cuid:1:1:0oaid_md5:1:2:0imei_md5:1:1:1idfa_md5:"\
                "0:-1:0caid_md5:0:-1:0cuid_md5:1:1:0bt:0:-1:0ut:0:-1:0ua:"\
                "1:-1:1ip:1:-1:1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get ad_media_matched_idtype_info[oaid:1:2imei_md5:"\
                "1:1ua:1:-1ip:1:-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get ad_media_matched_valid_idtype_info[oaid:"\
                "2imei_md5:1ua:-1ip:-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get ad_idtype_num[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get ad_media_matched_idtype_num[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set_media_idtype_asplog succeed. media_idtype_feas[oaid:1:2imei:0:-1idfa:0:-1"\
                   "caid:0:-1cuid:1:1oaid_md5:1:2imei_md5:1:1idfa_md5:0:-1caid_md5:0:-1"\
                   "cuid_md5:1:1bt:0:-1ut:0:-1ua:1:-1ip:1:-1||oaid:2cuid:1oaid_md5:2"\
                   "imei_md5:1cuid_md5:1ua:-1ip:-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[15], set ad_idtype_feas[oaid:1:2:1imei:0:-1:0idfa:0:-1:1"\
                "caid:0:-1:0cuid:1:1:0oaid_md5:1:2:0imei_md5:1:1:1idfa_md5:"\
                "0:-1:0caid_md5:0:-1:0cuid_md5:1:1:0bt:0:-1:0ut:0:-1:0ua:"\
                "1:-1:1ip:1:-1:1||oaid:1:2idfa:0:"\
                "-1imei_md5:1:1ua:1:-1ip:1:-1||"\
                "oaid:2imei_md5:1ua:-1ip:-1||5||4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[25], set ad_idtype_feas[oaid:1:2:1imei:0:-1:0idfa:0:-1:0"\
                "caid:0:-1:0cuid:1:1:0oaid_md5:1:2:0imei_md5:1:1:1idfa_md5:"\
                "0:-1:0caid_md5:0:-1:0cuid_md5:1:1:0bt:0:-1:0ut:0:-1:0ua:"\
                "1:-1:1ip:1:-1:1||oaid:1:2imei_md5:"\
                "1:1ua:1:-1ip:1:-1||oaid:"\
                "2imei_md5:1ua:-1ip:-1||4||4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_bes_device_id_v2_type [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testStyleFeatures(self):
        """
        testStyleFeatures
        """
        mt_group = "[{'mt':'16515','size_group':[{'width':'1140','height':'640'}, \
                {'width':'960','height':'640'}]}, \
                {'mt':'3177','size_group':[{'width':'960','height':'640'},\
                {'width':'600','height':'500'}]}, \
                {'mt':'3176','size_group':[{'width':'300','height':'200'},\
                {'width':'200','height':'100'}]} ]"

        style_candidates = '{"template_candidates" : [{"template_id":"test_temp_id2","child_template_groups":[{"child_template_group_id":"c_t_g1", "child_template_candidates":[{"child_template_id":"c_t_id1","slot_candidates":[{"slot_id":"s_id1","plugin_candidates":[{"plugin_id":"p_id1","plugin_param_candidates":[{"name":"name1","val":["7","8","9"]}]}]},{"slot_id":"s_id2","plugin_candidates":[{"plugin_id":"p_id2","plugin_param_candidates":[{"name":"name1","val":["4","5","6"]}]}]}]}]},{"child_template_group_id":"c_t_g2","child_template_candidates":[{"child_template_id":"c_t_id2","slot_candidates":[{"slot_id":"s_id1","plugin_candidates":[{"plugin_id":"p_id1","plugin_param_candidates":[{"name":"name1","val":["7","8","9"]}]}]}]},{"child_template_id":"c_t_id3","slot_candidates":[{"slot_id":"s_id1","plugin_candidates":[{"plugin_id":"p_id1","plugin_param_candidates":[{"name":"name1","val":["7","8","9"]}]}]}]}]}],"template_type":2, "slot_candidates":[{"slot_id":"test_slot_id1", "plugin_candidates":[{"plugin_id": "test_plugin_id1", "plugin_param_candidates":[{"name":"param_name1", "val":["0.1","0.2","0.3"]}]}]},{"slot_id":"test_slot_id2", "plugin_candidates":[{"plugin_id": "test_plugin_id3", "plugin_param_candidates":[{"name":"param_name3", "val":["0.1","0.2","0.3"]}]}]}]}]}'

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key": "encoded_ua_new", "value": "ua_new"},' \
                '{"key": "boot_sec_time", "value": "1660435307"},' \
                '{"key": "os_id", "value": "1"},' \
                '{"key": "os_id", "value": "1"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu_id"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"","value":"1288_appsid"}]},' \
                    '{"key":"mt_group","value":"%s"}]}' % (mt_group)
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "bes_level":6,
            "req_num_0":4,
            "user_ip":"127.1.1.1",
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"9EE5CDEAA29D10B31F940C434A447B9D", "type":8, "crypto":3, "source":1},' # baidu_id
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":general_trans_data,
            "style_candidates":style_candidates,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        bes_tu_mt_info_dict = BesTuMtInfoDict()
        bes_tu_mt_info_dict.append(**{"src_id":"1288", "tu": "*", "mt_size_info":
            "[\t3176\t0\t0\t16515\t0\t0\t]"})
        self.t.feedas.setReloadFile(BesTuMtInfoDict, bes_tu_mt_info_dict)

        mt_group_size_info_dict = MtGroupSizeInfo()
        mt_group_size_info_dict.append(**{"mt_id":"16515", "pic_info":"[\t1140\t640\t960\t640\t]"})
        mt_group_size_info_dict.append(**{"mt_id":"3177", "pic_info":"[\t600\t300\t960\t640\t]"})
        mt_group_size_info_dict.append(**{"mt_id":"3176", "pic_info":"[\t200\t100\t]"})
        self.t.feedas.setReloadFile(MtGroupSizeInfo, mt_group_size_info_dict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=adv_position_change_retro]."\
                "plugin_desc[plugin_name=process_position].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=filter].plugin_desc[plugin_name=thr_filter]."\
                        "plugin_params.match_type_params[match_type=1].ctr_thr", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=filter].plugin_desc[plugin_name=thr_filter]."\
                        "plugin_params.match_type_params[match_type=1].cpm_thr", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[2].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1288].stra_desc[name=truncate]."\
                    "plugin_desc[plugin_name=default_show_control].alive", "1")
        self.t.feedas.ModifyConfByCfmod("feed_src_info",
            "feed_src_conf[src_id=1288].as_truncate_num", 3)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_device_id_ori_type", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_get_ad_idtype_from_monitor_url", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_get_media_idtype", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_rta_ios_add_caid_aaid_bt_ut", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_configurable_wildcard_from_afd", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_adjust_mt_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_mt_mulit_size_info", 1)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_style_candidates", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_req_style_optimization_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_style_optimization_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_style_optimizaiton_support_rewardvideo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_style_optimizaiton_support_rewardvideo_feasign", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "enable_style_optimzation_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "enable_style_optimizaiton_support_rewardvideo", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "enable_style_optimizaiton_support_rewardvideo_feasign", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_use_bs_style_optimize_result", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_style_optimzation_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ctrq_use_style_optimization_schemas", "1")

        self.t.feedas.ModifyConfByCfmod("global_params", "print_asq_ed_srcids", 1288)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0},
                            {"name": "consume_behavior", "id": 0},]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "signal", "weight": 2, "category": "financial_planning"},
                             {"name": "truth", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186],
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)


        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11, "plan_id": 12, "unit_id": 13, "winfo_id": 14, "idea_id": 15, "bid": 300,
                "title":"baichuan title", "desc":"baichuan ads desc",
                "target_url":"https://www.baidu.com",
                "show_url":"www.baidu.com",
                "general_trans_info":{'style_optimizaiton_result':1}, \
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'apk_name':'ss.baidu.com', \
                        'monitor_url':'https://wcp.taobao.com/adstrack/track.json?channel=2200803434111&taskId=32768&app=1&action=2&idfa={{IDFA}}&imeiMd5={{IMEI_MD5}}&ip={{IP}}&ua={{UA}}&userid={{USER_ID}}&adid={{PLAN_ID}}&cid={{IDEA_ID}}&clickId={{CLICK_ID}}&callbackUrl={{CALLBACK_URL}}&advertiserId={{USER_ID}}&requestId={{CLICK_ID}}&oaid={{OAID}}&androidIdMd5={{ANDROID_ID_MD5}}&macMd5=__MAC__&mac1Md5={{MAC_MD5}}&timestamp={{TS}}&adAgent=tb_xinpuhulian&rtaId=__SID__&sign={{SIGN}}&groupId={{UNIT_ID}}&akey=NDEyNzMwNzY=', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 21, "plan_id": 22, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "general_trans_info":{'style_optimizaiton_result':0}, \
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'monitor_url':'http://datapost.biliapi.com/api/baidu_feedback?platform=3&appid_bili=1&mac_md5={{MAC_MD5}}&imei_md5={{IMEI_MD5}}&os={{OS}}&ip={{IP}}&ua={{UA}}&android_id={{ANDROID_ID}}&ts={{TS}}&userid={{USER_ID}}&pid={{PLAN_ID}}&uid={{UNIT_ID}}&aid={{IDEA_ID}}&click_id={{CLICK_ID}}&callback_url={{CALLBACK_URL}}&sign={{SIGN}}&oaid=__OAID__&media_id={{MEDIA_ID}}&rta_exp={{RTA_EXP}}&rta_expid={{RTA_EXPID}}&rta_trace_id=__SID__&akey=NDI4NDgxNTc=', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 31, "plan_id": 32, "unit_id": 33, "winfo_id": 34, "idea_id": 35, "atp_id":36, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "general_trans_info":{'style_optimizaiton_result':1}, \
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'monitor_url':'http://datapost.biliapi.com/api/baidu_feedback?platform=3&appid_bili=1&mac_md5={{MAC_MD5}}&imei_md5={{IMEI_MD5}}&os={{OS}}&ip={{IP}}&ua={{UA}}&android_id={{ANDROID_ID}}&ts={{TS}}&userid={{USER_ID}}&pid={{PLAN_ID}}&uid={{UNIT_ID}}&aid={{IDEA_ID}}&click_id={{CLICK_ID}}&callback_url={{CALLBACK_URL}}&sign={{SIGN}}&oaid=__OAID__&media_id={{MEDIA_ID}}&rta_exp={{RTA_EXP}}&rta_expid={{RTA_EXPID}}&rta_trace_id=__SID__&akey=NDI4NDgxNTc=', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"} \
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "get adv ideaid[15] feature style_template_id [test_temp_id2,c_t_g1:c_t_id1,c_t_g2:c_t_id3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv ideaid[15] feature style_slot_id [s_id1,s_id2,s_id1,test_slot_id1,test_slot_id2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get adv ideaid[15] feature style_plugin_id [p_id1,p_id2,p_id1,test_plugin_id1,test_plugin_id3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set adv ideaid[15] feature default"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testGetuiFeature3(self):
        """
        testGetuiFeature, valid active app info
        json field unenable, related feature set default
        """
        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0},
                            {"name": "consume_behavior", "id": 0},]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "signal", "weight": 2, "category": "financial_planning"},
                             {"name": "truth", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186],
                            "user_vec": {"val": [0.115790, 0.745778, 0.501154]},
                            "items": [
                                {"appid": 11579007277652786164, "idf": 0.5,
                                    "act_days": [0, 0, 0, 0, 0], "notact_days": [3, 7, 15, 30, 90],
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 7457780299815119501, "idf": 0.3,
                                    "act_days": [1, 3, 8, 15, 61], "notact_days": [3, 7, 15, 30, 90],
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 5011545345930147186, "idf": 0.8,
                                    "act_days": [2, 2, 2, 2, 2], "notact_days": [3, 7, 15, 30, 90],
                                    "unknown_days": [3, 7, 15, 30, 60]}
                            ]
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":1, "unit_id": 11, "idea_id": 1, "ad_lib_src": 1},
                  {"user_id":2, "unit_id": 22, "idea_id": 2, "ad_lib_src": 2},
                  {"user_id":3, "unit_id": 33, "idea_id": 3, "ad_lib_src": 3}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_active_applist_by_day", "1")

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "day_index get feature gt_active_applist value [7457780299815119501]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testWildcardAdaptHonorOaid(self):
        """
        testStyleFeatures
        """
        mt_group = "[{'mt':'16515','size_group':[{'width':'1140','height':'640'}, \
                {'width':'960','height':'640'}]}, \
                {'mt':'3177','size_group':[{'width':'960','height':'640'},\
                {'width':'600','height':'500'}]}, \
                {'mt':'3176','size_group':[{'width':'300','height':'200'},\
                {'width':'200','height':'100'}]} ]"

        style_candidates = '{"template_candidates" : [{"template_id":"test_temp_id2","child_template_groups":[{"child_template_group_id":"c_t_g1", "child_template_candidates":[{"child_template_id":"c_t_id1","slot_candidates":[{"slot_id":"s_id1","plugin_candidates":[{"plugin_id":"p_id1","plugin_param_candidates":[{"name":"name1","val":["7","8","9"]}]}]},{"slot_id":"s_id2","plugin_candidates":[{"plugin_id":"p_id2","plugin_param_candidates":[{"name":"name1","val":["4","5","6"]}]}]}]}]},{"child_template_group_id":"c_t_g2","child_template_candidates":[{"child_template_id":"c_t_id2","slot_candidates":[{"slot_id":"s_id1","plugin_candidates":[{"plugin_id":"p_id1","plugin_param_candidates":[{"name":"name1","val":["7","8","9"]}]}]}]},{"child_template_id":"c_t_id3","slot_candidates":[{"slot_id":"s_id1","plugin_candidates":[{"plugin_id":"p_id1","plugin_param_candidates":[{"name":"name1","val":["7","8","9"]}]}]}]}]}],"template_type":2, "slot_candidates":[{"slot_id":"test_slot_id1", "plugin_candidates":[{"plugin_id": "test_plugin_id1", "plugin_param_candidates":[{"name":"param_name1", "val":["0.1","0.2","0.3"]}]}]},{"slot_id":"test_slot_id2", "plugin_candidates":[{"plugin_id": "test_plugin_id3", "plugin_param_candidates":[{"name":"param_name3", "val":["0.1","0.2","0.3"]}]}]}]}]}'

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key": "encoded_ua_new", "value": "ua_new"},' \
                '{"key": "boot_sec_time", "value": "1660435307"},' \
                '{"key": "os_id", "value": "1"},' \
                '{"key": "os_id", "value": "1"},' \
                '{"key": "idm_oaid", "value": "467b7fef-ebfe-4f77-fdc6-ddefcbdf6666"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu_id"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"","value":"1288_appsid"}]},' \
                    '{"key":"mt_group","value":"%s"}]}' % (mt_group)
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "bes_level":6,
            "req_num_0":4,
            "user_ip":"127.1.1.1",
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"9EE5CDEAA29D10B31F940C434A447B9D", "type":8, "crypto":3, "source":1},' # baidu_id
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":general_trans_data,
            "style_candidates":style_candidates,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        bes_tu_mt_info_dict = BesTuMtInfoDict()
        bes_tu_mt_info_dict.append(**{"src_id":"1288", "tu": "*", "mt_size_info":
            "[\t3176\t0\t0\t16515\t0\t0\t]"})
        self.t.feedas.setReloadFile(BesTuMtInfoDict, bes_tu_mt_info_dict)

        mt_group_size_info_dict = MtGroupSizeInfo()
        mt_group_size_info_dict.append(**{"mt_id":"16515", "pic_info":"[\t1140\t640\t960\t640\t]"})
        mt_group_size_info_dict.append(**{"mt_id":"3177", "pic_info":"[\t600\t300\t960\t640\t]"})
        mt_group_size_info_dict.append(**{"mt_id":"3176", "pic_info":"[\t200\t100\t]"})
        self.t.feedas.setReloadFile(MtGroupSizeInfo, mt_group_size_info_dict)

        bes_huawei_oaid_customer_whitelist_dict = BesHuaweiOaidCustomerWhitelistDict()
        bes_huawei_oaid_customer_whitelist_dict.append(**{"id": 11, "id_type": 2})
        self.t.feedas.setReloadFile(BesHuaweiOaidCustomerWhitelistDict, bes_huawei_oaid_customer_whitelist_dict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=adv_position_change_retro]."\
                "plugin_desc[plugin_name=process_position].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=filter].plugin_desc[plugin_name=thr_filter]."\
                        "plugin_params.match_type_params[match_type=1].ctr_thr", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=filter].plugin_desc[plugin_name=thr_filter]."\
                        "plugin_params.match_type_params[match_type=1].cpm_thr", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[2].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1288].stra_desc[name=truncate]."\
                    "plugin_desc[plugin_name=default_show_control].alive", "1")
        self.t.feedas.ModifyConfByCfmod("feed_src_info",
            "feed_src_conf[src_id=1288].as_truncate_num", 3)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_device_id_ori_type", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_get_ad_idtype_from_monitor_url", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_get_media_idtype", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_rta_ios_add_caid_aaid_bt_ut", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_configurable_wildcard_from_afd", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_adjust_mt_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_mt_mulit_size_info", 1)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_style_candidates", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_req_style_optimization_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_style_optimization_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_style_optimizaiton_support_rewardvideo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_style_optimizaiton_support_rewardvideo_feasign", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "enable_style_optimzation_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "enable_style_optimizaiton_support_rewardvideo", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "enable_style_optimizaiton_support_rewardvideo_feasign", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_use_bs_style_optimize_result", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_style_optimzation_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ctrq_use_style_optimization_schemas", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_url_wildcard_oaid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_adapt_honor_oaid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_adapt_honor_oaid_to_asp_log", "1")

        self.t.feedas.ModifyConfByCfmod("global_params", "print_asq_ed_srcids", 1288)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0},
                            {"name": "consume_behavior", "id": 0},]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "signal", "weight": 2, "category": "financial_planning"},
                             {"name": "truth", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186],
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)


        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11, "plan_id": 12, "unit_id": 13, "winfo_id": 14, "idea_id": 15, "bid": 300,
                "title":"baichuan title", "desc":"baichuan ads desc",
                "target_url":"https://www.baidu.com",
                "show_url":"www.baidu.com",
                "general_trans_info":{'style_optimizaiton_result':1}, \
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'apk_name':'ss.baidu.com', \
                        'monitor_url':'https://wcp.taobao.com/adstrack/track.json?channel=2200803434111&taskId=32768&app=1&action=2&idfa={{IDFA}}&imeiMd5={{IMEI_MD5}}&ip={{IP}}&ua={{UA}}&userid={{USER_ID}}&adid={{PLAN_ID}}&cid={{IDEA_ID}}&clickId={{CLICK_ID}}&callbackUrl={{CALLBACK_URL}}&advertiserId={{USER_ID}}&requestId={{CLICK_ID}}&oaid={{OAID}}&oaid_md5={{OAID_MD5}}&androidIdMd5={{ANDROID_ID_MD5}}&macMd5=__MAC__&mac1Md5={{MAC_MD5}}&timestamp={{TS}}&adAgent=tb_xinpuhulian&rtaId=__SID__&sign={{SIGN}}&groupId={{UNIT_ID}}&akey=NDEyNzMwNzY=', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 21, "plan_id": 22, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "general_trans_info":{'style_optimizaiton_result':0}, \
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'monitor_url':'http://datapost.biliapi.com/api/baidu_feedback?platform=3&appid_bili=1&mac_md5={{MAC_MD5}}&imei_md5={{IMEI_MD5}}&os={{OS}}&ip={{IP}}&ua={{UA}}&android_id={{ANDROID_ID}}&ts={{TS}}&userid={{USER_ID}}&pid={{PLAN_ID}}&uid={{UNIT_ID}}&aid={{IDEA_ID}}&click_id={{CLICK_ID}}&callback_url={{CALLBACK_URL}}&sign={{SIGN}}&oaid=__OAID__&media_id={{MEDIA_ID}}&rta_exp={{RTA_EXP}}&rta_expid={{RTA_EXPID}}&rta_trace_id=__SID__&akey=NDI4NDgxNTc=', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 31, "plan_id": 32, "unit_id": 33, "winfo_id": 34, "idea_id": 35, "atp_id":36, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "general_trans_info":{'style_optimizaiton_result':1}, \
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'monitor_url':'http://datapost.biliapi.com/api/baidu_feedback?platform=3&appid_bili=1&mac_md5={{MAC_MD5}}&imei_md5={{IMEI_MD5}}&os={{OS}}&ip={{IP}}&ua={{UA}}&android_id={{ANDROID_ID}}&ts={{TS}}&userid={{USER_ID}}&pid={{PLAN_ID}}&uid={{UNIT_ID}}&aid={{IDEA_ID}}&click_id={{CLICK_ID}}&callback_url={{CALLBACK_URL}}&sign={{SIGN}}&oaid=__OAID__&media_id={{MEDIA_ID}}&rta_exp={{RTA_EXP}}&rta_expid={{RTA_EXPID}}&rta_trace_id=__SID__&akey=NDI4NDgxNTc=', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"} \
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "oaid_r =[467b7fef-ebfe-4f77-fdc6-ddefcbdf6666] from general_trans_data, "\
                "oaid_r_md5 =[f294e0eb237999698590924941b6874c]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "configurable_wildcard wildcard[{{HUAWEI_OAID}}] map_key[idm_oaid] "\
                "value[467b7fef-ebfe-4f77-fdc6-ddefcbdf6666]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "hit wildcard_key[{{HUAWEI_OAID_MD5}}] wildcard_value[f294e0eb237999698590924941b6874c]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "configurable_wildcard wildcard[{{HUAWEI_OAID_MD5}}] "\
                "map_key[idm_oaid] value[f294e0eb237999698590924941b6874c]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "configurable_wildcard wildcard[__HUAWEI_OAID__] map_key[idm_oaid] "\
                "value[467b7fef-ebfe-4f77-fdc6-ddefcbdf6666]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "hit wildcard_key[__HUAWEI_OAID_MD5__] wildcard_value[f294e0eb237999698590924941b6874c]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "configurable_wildcard wildcard[__HUAWEI_OAID_MD5__] map_key[idm_oaid] "\
                "value[f294e0eb237999698590924941b6874c]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "hit huawei oaid whitelist, before adv[15] url_hw[https://wcp.taobao.com/adstrack/track.json?"\
                "channel=2200803434111&taskId=32768&app=1&action=2&idfa={{IDFA}}&imeiMd5={{IMEI_MD5}}&"\
                "ip={{IP}}&ua={{UA}}&userid={{USER_ID}}&adid={{PLAN_ID}}&cid={{IDEA_ID}}&clickId={{CLICK_ID}}&"\
                "callbackUrl={{CALLBACK_URL}}&advertiserId={{USER_ID}}&requestId={{CLICK_ID}}&oaid={{OAID}}&"\
                "oaid_md5={{OAID_MD5}}&androidIdMd5={{ANDROID_ID_MD5}}&macMd5=__MAC__&mac1Md5={{MAC_MD5}}&"\
                "timestamp={{TS}}&adAgent=tb_xinpuhulian&rtaId=__SID__&sign={{SIGN}}&groupId={{UNIT_ID}}&"\
                "akey=NDEyNzMwNzY=]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "hit huawei oaid whitelist, after adv[15] url_hw[https://wcp.taobao.com/adstrack/track.json?"\
                "channel=2200803434111&taskId=32768&app=1&action=2&idfa={{IDFA}}&imeiMd5={{IMEI_MD5}}&"\
                "ip={{IP}}&ua={{UA}}&userid={{USER_ID}}&adid={{PLAN_ID}}&cid={{IDEA_ID}}&clickId={{CLICK_ID}}&"\
                "callbackUrl={{CALLBACK_URL}}&advertiserId={{USER_ID}}&requestId={{CLICK_ID}}&oaid={{HUAWEI_OAID}}&"\
                "oaid_md5={{HUAWEI_OAID_MD5}}&androidIdMd5={{ANDROID_ID_MD5}}&macMd5=__MAC__&mac1Md5={{MAC_MD5}}&"\
                "timestamp={{TS}}&adAgent=tb_xinpuhulian&rtaId=__SID__&sign={{SIGN}}&groupId={{UNIT_ID}}&"\
                "akey=NDEyNzMwNzY=]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "replace url with [{{HUAWEI_OAID_MD5}}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "replace url with [{{HUAWEI_OAID}}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "im_ad_print honor_oaid[467b7fef-ebfe-4f77-fdc6-ddefcbdf6666]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "im_ad_print, is_hit_honor_oaid_whitelist[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
