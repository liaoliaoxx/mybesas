#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wangwenjing05
@copyright: Baidu Inc
@date: 2023.09.21
"""
from lib.commonlib.asserts import AssertTrue
from lib.commonlib.asserts import AssertFalse
from lib.feedasmodule.feedas_case import FeedAsCase
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
from lib.feedasmodule.feedas_feedproxystub import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import *

class TestBesAppPair(FeedAsCase):
    """
    TestBesAppPair
    """
    OWNER = "wangwenjing05"
    RESTART = False
    quick = ['ALL']
    slow = []
    ignorelist = []

    def setUp(self):
        """common config"""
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
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"
                "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=process_xbox_before_predictor].alive", 1)   

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]"
            ".plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]"
            ".plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=filter]"
            ".plugin_desc[plugin_name=thr_filter].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[2].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1288].stra_desc[name=truncate]."\
                    "plugin_desc[plugin_name=default_show_control].alive", "1")

        self.t.feedas.ModifyConfByCfmod("feed_src_info",
            "feed_src_conf[src_id=1288].as_truncate_num", 2)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")

        self.t.feedas.ModifyConfByCfmod("bes_level_strategy", 
            "bes_level_stra_desc[strategy_tag=2].ignore_downstream_params.ignore_feeddnnbesq", 0)

        #self.t.feedas.ModifyConfByCfmod("style_plugin",
        #        "style_stage_desc[stage_name=pv_prepare].style_strategy_desc[strategy_name=truncate]."\
        #        "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 1)

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "print_asq_ed_srcids", 1288)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_adjust_mt_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_mt_mulit_size_info", 1)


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


    def test_ad_app_pair(self):
        """
        test_ad_app_pair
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
                    '{"key":"app_sid","value":"1288_appsid"}]},' \
                '{"key": "device_id_type", "value": "1"},' \
                '{"key": "device_id", "value": "imei_123"},' \
                '{"key": "dev_tp", "value": "skyhon-x5"},' \
                '{"key":"mt_group","value":"%s"}]}' % (mt_group)

        confdict = {
            "src_num":1, 
            "src_id_0":1288,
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
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2"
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

        #######
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        #wosid=1 ios, wosid=2, android; 
        #imei or idfa value is calc accroding to wosid and device_id_type(1:imei) 

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_seperate_roiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v2_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v2", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_app_pair", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_app_pair_to_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_extract_url_apk_videoid_from_json", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_action_asplog", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_adcpm_flow_type", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_tu_type_asp_log", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_adv_dca_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ad_dca_info_asplog", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ad_dca_axe_info_asplog", 1)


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
                            "trade_visit_count":"4",
                            "visit_list": "app1\x01app2\x01app3"}

        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result": user_action_data
        }

        xboxInfo = [xboxData1]
        mapperdata.setBesUserActionExp_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        getui_apkname_appid_dict = GetuiApknameAppidDict()
        getui_apkname_appid_dict.append(**{"apkname":"ss.baidu.com", "appid":74520101010}) 
        getui_apkname_appid_dict.append(**{"apkname":"ss.pomelo.com", "appid":74520666666}) 
        getui_apkname_appid_dict.append(**{"apkname":"ss.autumn.com", "appid":74520888888}) 
        self.t.feedas.setReloadFile(GetuiApknameAppidDict, getui_apkname_appid_dict)

        #bes app pair dict
        bes_app_pair_dict = BesAdAppPairDict()
        bes_app_pair_dict.append(**{"corr_type": "pos", "source_type": "sniff", "appid": "74520101010", 
            "is_shop": 0, "trans_type":4, "deep_trans_type":28, "app_list": "app20\x01app40\x01app60"})
        bes_app_pair_dict.append(**{"corr_type": "neg", "source_type": "sniff", "appid": "74520101010", 
            "is_shop": 0, "trans_type":4, "deep_trans_type":28, "app_list": "app10\x01app30\x01app50"})
        bes_app_pair_dict.append(**{"corr_type": "pos", "source_type": "active30", "appid": "74520666666", 
            "is_shop": 0, "trans_type":4, "deep_trans_type":28, "app_list": "app200\x01app400\x01app600"})
        bes_app_pair_dict.append(**{"corr_type": "neg", "source_type": "active30", "appid": "74520666666", 
            "is_shop": 0, "trans_type":4, "deep_trans_type":28, "app_list": "app100\x01app300\x01app500"})
        bes_app_pair_dict.append(**{"corr_type": "pos", "source_type": "visit", "appid": "74520101010", 
            "is_shop": 0, "trans_type":4, "deep_trans_type":28, "app_list": "app2\x01app4\x01app6"})
        bes_app_pair_dict.append(**{"corr_type": "neg", "source_type": "visit", "appid": "74520101010", 
            "is_shop": 0, "trans_type":4, "deep_trans_type":28, "app_list": "app1\x01app3\x01app5"})
        self.t.feedas.setReloadFile(BesAdAppPairDict, bes_app_pair_dict)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        update = [{"user_id": 11, "plan_id": 12, "unit_id": 13, "winfo_id": 14, "idea_id": 15, "bid": 300,
                "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                "general_trans_info": {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":28, 
                    "deep_ocpc_bid":40000},
                "media_category": 11,
                "title":"baichuan title", "desc":"baichuan ads desc", 
                "target_url":"https://www.baidu.com", 
                "show_url":"www.baidu.com",
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'apk_name':'ss.baidu.com', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 21, "plan_id": 22, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4, \
                "general_trans_info": {"trans_id":1234567890, "is_ocpc_deep":True, 
                    "deep_trans_type":28, "deep_ocpc_bid":40000},
                "media_category": 11, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}]


        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)
        
        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)

        adv_dca_info_dict = AdvDcaInfoDict()
        adv_dca_info_dict.append(**{"unitid": 13, "product_id": 1, 
                               "schemaid": 4, "dca_userid": 1,
                               "catalogid": 1, "dca_brand": 1,
                               "name": "shop", "bizcategory": "shop_biz", "sellername": "-", 
                               "actor": "-", "director": "-", "tags": "-", 
                               "category": "shop1", "subcategory": "shop2", "thirdcategory": "shop3",
                               "price": 0, "ori_price": 0, "discount": 0})
        adv_dca_info_dict.append(**{"unitid": 23, "product_id": 1, 
                               "schemaid": 1005, "dca_userid": 1,
                               "catalogid": 1, "dca_brand": 1,
                               "name": "short_video", "bizcategory": "-", "sellername": "-", 
                               "actor": "-", "director": "-", "tags": "-", 
                               "category": "short_video1", "subcategory": "short_video2", 
                               "thirdcategory": "short_video3",
                               "price": 0, "ori_price": 0, "discount": 0})
        self.t.feedas.setReloadFile(AdvDcaInfoDict, adv_dca_info_dict)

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
                  "||16||5||3||1||30||10||leisure:0,0,1,0,0,0,1sports:0,0,1,1,0,0,1"\
                  "||4||12||4||app1\u0001app2\u0001app3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "bes_user_visit_action add visit_list[app1\u0001app2\u0001app3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 


        exp_str = "succ_parse, appsid_visit_count:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "in dict, key is"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get_bes_tu_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "im_res_print:bes_tu_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get_visit_list:[app1\u0001app2\u0001app3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_is_shop:[1], app_sid=[test_appsid]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "type[pos] source[sniff] ad_appid[74520101010] shop[0], transtype[4], "\
                "deep_trans_type[28] hit bes_ad_app_pair_dict, app_list[app20app40app60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "type[neg] source[sniff] ad_appid[74520101010] shop[0], transtype[4], "\
                "deep_trans_type[28] hit bes_ad_app_pair_dict, app_list[app10\x01app30\x01app50]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "type[pos] source[visit] ad_appid[74520101010] shop[0], transtype[4], "\
                "deep_trans_type[28] hit bes_ad_app_pair_dict, app_list[app2\x01app4\x01app6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "type[neg] source[visit] ad_appid[74520101010] shop[0], transtype[4], "\
                "deep_trans_type[28] hit bes_ad_app_pair_dict, app_list[app1\x01app3\x01app5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "type[pos] source[active30] ad_appid[74520666666] shop[0], transtype[4], "\
                "deep_trans_type[28] hit bes_ad_app_pair_dict, app_list[app200\x01app400\x01app600]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "type[neg] source[active30] ad_appid[74520666666] shop[0], transtype[4], "\
                "deep_trans_type[28] hit bes_ad_app_pair_dict, app_list[app100\x01app300\x01app500]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[15] set bes_app_pair_feas[app20\x01app40\x01app60|app10\x01app30\x01app50|"\
                "app2\x01app4\x01app6|app1\x01app3\x01app5|-|-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[25] set bes_app_pair_feas[-|-|-|-|app200\x01app400\x01app600|"\
                "app100\x01app300\x01app500]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[15] get_app_pair_sniff_pos [app20\x01app40\x01app60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[15] get_app_pair_sniff_neg [app10\x01app30\x01app50]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[15] get_app_pair_visit_pos [app2\x01app4\x01app6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[15] get_app_pair_visit_neg [app1\x01app3\x01app5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[15] get_app_pair_active_pos [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[15] get_app_pair_active_neg [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[25] get_app_pair_sniff_pos [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[25] get_app_pair_sniff_neg [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[25] get_app_pair_visit_pos [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[25] get_app_pair_visit_neg [-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[25] get_app_pair_active_pos [app200\x01app400\x01app600]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[25] get_app_pair_active_neg [app100\x01app300\x01app500]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        col_name_list = ["bizcategory", "sellername", 
                "actor", "director", "tags"]

        for col_n in col_name_list:
            exp_str = "get_" + col_n + "[-]"
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get_common_schemaid[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get_dca_name[shop]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_common_bizcategory[shop_biz]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_category[shop1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_subcategory[shop2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_thirdcategory[shop3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get_dca_name[short_video]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_category[short_video1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_subcategory[short_video2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_thirdcategory[short_video3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv userid[11] set bes_ad_dca_axe_info_asplog: "\
                  "[4||1||1||1||shop||1||shop_biz||-||-||-||-||shop1||shop2||shop3||0||0||0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv userid[21] set bes_ad_dca_info_asplog: [1005||1||1||1||-||-||-||-||-||"\
                  "-||-||-||-||-||-||-||-||short_video||1||-||-||-||-||-||short_video1||short_video2||"\
                  "short_video3||0||0||0||-||-||-||-||-||-||-||-||-||-||-||-||-||-||-||-||-||-||-||-||"\
                  "-||-||-||-||-||-||-||-||-||-||-||-||-||-||-||-||-||-||-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_ios_add_appid(self):
        """
        test_ios_add_appid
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
                    '{"key":"app_sid","value":"1288_appsid"}]},' \
                '{"key": "device_id_type", "value": "1"},' \
                '{"key": "device_id", "value": "imei_123"},' \
                '{"key": "dev_tp", "value": "skyhon-x5"},' \
                '{"key":"mt_group","value":"%s"}]}' % (mt_group)

        confdict = {
            "src_num":1, 
            "src_id_0":1288,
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
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
            "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" \
            "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_seperate_roiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_extract_url_apk_videoid_from_json", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ios_add_app_id", 1)

        update = [{"user_id": 1, "plan_id": 111, "unit_id": 111, "winfo_id": 111, "idea_id": 111, "bid": 300,
                "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
                "general_trans_info": {"trans_id":1234567890, "is_ocpc_deep":True, "deep_trans_type":28, 
                    "deep_ocpc_bid":40000},
                "media_category": 11,
                "title":"baichuan title", "desc":"baichuan ads desc", 
                "target_url":"https://www.baidu.com", 
                "show_url":"www.baidu.com",
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'apk_name':'ss.baidu.com', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"},
            {"user_id": 2, "plan_id": 222, "unit_id": 222, "winfo_id": 222, "idea_id": 222, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4, \
                "general_trans_info": {"trans_id":1234567890, "is_ocpc_deep":True, 
                    "deep_trans_type":28, "deep_ocpc_bid":40000},
                "media_category": 11, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589', 'app_id':'1142110895',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"},
            {"user_id": 3, "plan_id": 333, "unit_id": 333, "winfo_id": 333, "idea_id": 333, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4, \
                "general_trans_info": {"trans_id":1234567890, "is_ocpc_deep":True, 
                    "deep_trans_type":28, "deep_ocpc_bid":40000},
                "media_category": 11, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                    'brand':'抖音','desc':'test_desc', \
                    'videoid':'57589', \
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}
        ]


        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "user_id[1] found in IosAppidDict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "app_id[1142110895] found in IosAppidDict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "brand[抖音] found in IosAppidDict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "ios set appid[17757290144906957055]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

