#! /usr/bin/env python:
# -*- coding: gbk -*-

"""
@author: liupeisen
@copyright: Baidu Inc
@date: 2020.10.20
"""
from lib.feedasmodule.feedas_import import *
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
from lib.feedasmodule.feedas_import import TuMappingMediaId
import time

class TestGetuiJsonFeature(FeedAsCase):
    """ TestGetuiJsonFeature """

    OWNER = "wangwenjing05"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """�������õȿ�������д"""
        # ���ļ���������
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"asdfasdfasdfasdfa123"},' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"iad", "value":"3"},' \
                '{"key":"iadex","value":"7,2"},'\
                '{"key":"sdk_iadlist","value":"7,2"},'\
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
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "mob_cuid":"9EE5CDEAA29D10B31F940C434A447B9D",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9C",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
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
            "DYNC_parse_iadid_ex_for_besroiq_model":"1",
            "DYNC_add_iad_ex": "1",
            "DYNC_fix_iad_ex": "1",
            "DYNC_enable_get_besprofile_activeapp_isin_features":"1",
            "DYNC_add_user_xbox_center": "1",
            "DYNC_bes_profile_use_device_id": "1",
            "DYNC_bes_profile_feature": "1",
            "DYNC_bes_profile_xbox_list": "1",
            "DYNC_monitor_url_add_media_id":"1",
            "DYNC_bes_media_info":"1",
            "DYNC_parse_iad_ex_effective":"1"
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
        self.t.feedas.ModifyConfByCfmod("global_params",
                "bes_profile_xbox_key", 1)
        self.t.feedas.ModifyConfByCfmod("global_params",
                "bes_profile_srcids", "1288")
        self.t.feedas.restart()


    def testJsonFeature(self):
        """
        testGetuiFeature
        testGetuiFeature, no  active app info, related feature set default
        json field enable, related feature valid
        """
        getui_apkname_appid_dict = GetuiApknameAppidDict()
        getui_apkname_appid_dict.append(**{"apkname":"ss.baidu.com", "appid":1990772190031339860}) 
        getui_apkname_appid_dict.append(**{"apkname":"ss.pomelo.com", "appid":74520666666}) 
        getui_apkname_appid_dict.append(**{"apkname":"ss.autumn.com", "appid":74520888888}) 
        getui_apkname_appid_dict.append(**{"apkname":"com.jingdong.app.mall", "appid":111})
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besprofile_isin_features_fix", 1)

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
                            "appid": [11579007277652786164, 7457780299815119501, 74520666666],
                            "user_vec": {"val": [0.115790, 0.745778, 0.501154]},
                            "items": [
                                {"appid": 11579007277652786164, "idf": 0.5, 
                                    "act_days": [0, 0, 0, 0, 0], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 7457780299815119501, "idf": 0.3, 
                                    "act_days": [1, 3, 8, 15, 60], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 74520666666, "idf": 0.8, 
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
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 22, "plan_id": 23, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'com.jingdong.app.mall', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 22, "plan_id": 23, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'Amy.xxkg', \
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

        exp_str = "iad applist appid all size:[48], iad applist appid :[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fea-extract iad_applist_appid[111,222]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fea-extract cur_app_id[1990772190031339860] not in iad_applist_appid"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fea-extract cur_app_id[74520666666] not in iad_applist_appid_all"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fea-extract cur_app_id[111] is in iad_applist_appid"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adappid or iad_applist_appid is empty, fea-extract iad_applist_appid_isin default value"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fea-extract cur_app_id[1990772190031339860] not in gt_applist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fea-extract cur_app_id[74520666666] is in gt_applist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fea-extract cur_app_id[111] not in gt_applist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adappid or getui_applist is empty, fea-extract gt_applist_isin default value"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set iad_ex_effective[7,2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testActiveApplistIsinFeature(self):
        """
        testGetuiFeature
        testGetuiFeature, no  active app info, related feature set default
        json field enable, related feature valid
        """
        getui_apkname_appid_dict = GetuiApknameAppidDict()
        getui_apkname_appid_dict.append(**{"apkname":"ss.baidu.com", "appid":1990772190031339860}) 
        getui_apkname_appid_dict.append(**{"apkname":"ss.pomelo.com", "appid":74520666666}) 
        getui_apkname_appid_dict.append(**{"apkname":"ss.autumn.com", "appid":74520888888}) 
        getui_apkname_appid_dict.append(**{"apkname":"com.jingdong.app.mall", "appid":111})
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besprofile_isin_features_fix", 1)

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
                            "appid": [11579007277652786164, 7457780299815119501, 74520666666],
                            "user_vec": {"val": [0.115790, 0.745778, 0.501154]},
                            "items": [
                                {"appid": 11579007277652786164, "idf": 0.5, 
                                    "act_days": [0, 0, 0, 0, 0], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 7457780299815119501, "idf": 0.3, 
                                    "act_days": [1, 3, 8, 15, 60], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 74520666666, "idf": 0.8, 
                                    "act_days": [0, 1, 2, 3, 4], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 60]}
                            ]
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
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}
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

        exp_str = "get isactive3 default value"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get activedays3 default value"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get activedays90 default value"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))       
        exp_str = "get feature isactive3  value [0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature activedays3  value [0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature activedays90  value [4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testBesProfileIsinFeature(self):
        """
        testGetuiFeature
        testGetuiFeature, no  active app info, related feature set default
        json field enable, related feature valid
        """
        self.t.feedas.setGflag("use_feedbes_xbox")
        getui_apkname_appid_dict = GetuiApknameAppidDict()
        getui_apkname_appid_dict.append(**{"apkname":"ss.baidu.com", "appid":1990772190031339860}) 
        getui_apkname_appid_dict.append(**{"apkname":"ss.pomelo.com", "appid":74520666666}) 
        getui_apkname_appid_dict.append(**{"apkname":"ss.autumn.com", "appid":74520888888}) 
        getui_apkname_appid_dict.append(**{"apkname":"com.jingdong.app.mall", "appid":111})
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besprofile_isin_features_fix", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_iadid_ex_for_besroiq_model_fix", 1) 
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
                            "appid": [11579007277652786164, 7457780299815119501, 74520666666],
                            "user_vec": {"val": [0.115790, 0.745778, 0.501154]},
                            "items": [
                                {"appid": 11579007277652786164, "idf": 0.5, 
                                    "act_days": [0, 0, 0, 0, 0], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 7457780299815119501, "idf": 0.3, 
                                    "act_days": [1, 3, 8, 15, 60], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 74520666666, "idf": 0.8, 
                                    "act_days": [0, 1, 2, 3, 4], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 60]}
                            ]
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11, "plan_id": 12, "unit_id": 13, "winfo_id": 14, "idea_id": 15, "bid": 300,
                "title":"baichuan title", "desc":"baichuan ads desc", "media_category":1,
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
                "title":"baichuan title", "desc":"baichuan ads desc", "media_category":0,\
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}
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

        xboxData1 = {"status": "0", "result_status": "0", "result": {"profile":
            ["total^C1-0^Acmatch^C700:1-0^Aideaid^C171731010016:1-0^A\
title^C���������������������壿Ӱ������:1-0^Abidword^C���ܶ���:1-0^Am\
t^C3177:1-0^Atu^C5943405:1-0^Acn^Cbaidu:1-0^Amedia_id^C100677:\
1-0^Amedia_category^C0:1-0"]}}
        xboxData2 = {"status": "0", "result_status": "0", "result": {"profile":
            ["total^C2-0^Acmatch^C700:1-0^Aideaid^C171731010016:1-0^A\
title^C���������������������壿Ӱ������:1-0^Abidword^C���ܶ���:1-0^Am\
t^C3177:1-0^Atu^C5943405:1-0^Acn^Cbaidu:1-0^Amedia_id^C100677:\
1-0^Amedia_category^C0:1-0"]}}
        xboxData3 = {"status": "0", "result_status": "0", "result": {"profile":
            ["total^C3-0^Acmatch^C700:1-0^Aideaid^C171731010016:1-0^B1233222:9-2^A\
title^C���������������������壿Ӱ������:1-0^Abidword^C���ܶ���:1-0^Am\
t^C3177:1-0^Atu^C5943406:3-1^Acn^Cbaidu:1-0^Amedia_id^C100678:3-2^Amedia_category^C0:1-0"]}}
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2, xboxData3]
        mapperdata.setFeedbesXbox_MapperData(len(xboxInfo), xboxInfo)

        media_id_dict = TuMappingMediaId()
        media_id_dict.append(**{"tu":"1288_tu_id", "media_id": 777})
        media_id_dict.append(**{"tu": "test_tu", "media_id": 1000})
        self.t.feedas.setReloadFile(TuMappingMediaId, media_id_dict)

        self.t.xboxstub.setMapper(mapperdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "get feature cn_profile_clk  value [baidu:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature tu_profile_clk_list  value [5943406,1288_tu_id]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get media_category_profile_clk default value"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature media_id_profile_clk_list  value [100678,777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature media_category_profile_clk  value [0:0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get feature media_id_profile_clk_list  value [100678,777]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))       

    def testDqApplistFeature(self):
        """
        testDqApplistFeature
        """
        getui_apkname_appid_dict = GetuiApknameAppidDict()
        getui_apkname_appid_dict.append(**{"apkname":"ss.baidu.com", "appid":1990772190031339860}) 
        getui_apkname_appid_dict.append(**{"apkname":"ss.pomelo.com", "appid":74520666666}) 
        getui_apkname_appid_dict.append(**{"apkname":"ss.autumn.com", "appid":74520888888}) 
        getui_apkname_appid_dict.append(**{"apkname":"com.jingdong.app.mall", "appid":111})
        self.t.feedas.setReloadFile(GetuiApknameAppidDict, getui_apkname_appid_dict)

        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_dq_applist_fea", 1)
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_extract_url_apk_videoid_from_json", 1)
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besprofile_isin_features_fix", 1)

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
                            "appid": [275889282852028645, 3131486799814111046, 1969989260017262741],
                            "user_vec": {"val": [0.115790, 0.745778, 0.501154]},
                            "items": [
                                {"appid": 275889282852028645, "idf": 0.5, 
                                    "act_days": [1, 3, 10, 16, 18], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 3131486799814111046, "idf": 0.3, 
                                    "act_days": [2, 4, 12, 15, 15], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 1969989260017262741, "idf": 0.8, 
                                    "act_days": [0, 0, 0, 1, 1], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 60]}
                            ]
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
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 22, "plan_id": 23, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'com.jingdong.app.mall', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 22, "plan_id": 23, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'Amy.xxkg', \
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

        exp_str = "get_active_applist_3: [275889282852028645:1\0013131486799814111046:2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_active_applist_90: [275889282852028645:18\0013131486799814111046:15\0011969989260017262741:1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_gt_applist_size: [3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_sniff_applist_size: [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testApplistMinusFeature(self):
        """testApplistMinusFeature
        """
        getui_apkname_appid_dict = GetuiApknameAppidDict()
        getui_apkname_appid_dict.append(**{"apkname":"ss.baidu.com", "appid":1990772190031339860}) 
        getui_apkname_appid_dict.append(**{"apkname":"ss.pomelo.com", "appid":74520666666}) 
        getui_apkname_appid_dict.append(**{"apkname":"ss.autumn.com", "appid":74520888888}) 
        getui_apkname_appid_dict.append(**{"apkname":"com.jingdong.app.mall", "appid":111})
        self.t.feedas.setReloadFile(GetuiApknameAppidDict, getui_apkname_appid_dict)

        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_dq_applist_fea", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v3", 1)
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_extract_url_apk_videoid_from_json", 1)
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besprofile_isin_features_fix", 1)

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
                            "appid": [275889282852028645, 3131486799814111046, 111],
                            "user_vec": {"val": [0.115790, 0.745778, 0.501154]},
                            "items": [
                                {"appid": 275889282852028645, "idf": 0.5, 
                                    "act_days": [1, 3, 10, 16, 18], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 3131486799814111046, "idf": 0.3, 
                                    "act_days": [2, 4, 12, 15, 15], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 90]},
                                {"appid": 111, "idf": 0.8, 
                                    "act_days": [0, 0, 0, 1, 1], "notact_days": [3, 7, 15, 30, 90], 
                                    "unknown_days": [3, 7, 15, 30, 60]}
                            ]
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
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 22, "plan_id": 23, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'com.jingdong.app.mall', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 22, "plan_id": 23, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 2, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'Amy.xxkg', \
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

        exp_str = "get_applist_minus_[0]:[275889282852028645,3131486799814111046]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_applist_minus_[1]:[222]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
