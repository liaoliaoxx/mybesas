#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wangwenjing05
@copyright: Baidu Inc
@date: 2024.05.26
"""
from lib.commonlib.asserts import AssertTrue
from lib.commonlib.asserts import AssertFalse
from lib.feedasmodule.feedas_case import FeedAsCase
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
from lib.feedasmodule.feedas_feedproxystub import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import *

class TestBesUseridBrand(FeedAsCase):
    """
    TestBesUseridBrand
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

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)

        #self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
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


    def test_userid_brand(self):
        """
        test_userid_brand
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

        #######
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_seperate_roiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v2_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_user_action_as_v2", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_userid_hack_brand", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_extract_url_apk_videoid_from_json", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_adcpm_flow_type", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_adv_dca_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ad_dca_info_asplog", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_ad_dca_axe_info_asplog", 1)

        #bes userid brand dict
        bes_userid_brand_dict = BesUseridBrandDict()
        bes_userid_brand_dict.append(**{"user_id": 1234, "brand": "天猫618"})
        bes_userid_brand_dict.append(**{"user_id": 54321, "brand": "天猫年中购物节"})
        self.t.feedas.setReloadFile(BesUseridBrandDict, bes_userid_brand_dict)

        confdict= {"DYNC_seperate_roiq_model": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        update = [{"user_id": 1234, "plan_id": 12, "unit_id": 13, "winfo_id": 14, "idea_id": 15, "bid": 300,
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
            {"user_id": 123, "plan_id": 22, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4, \
                "general_trans_info": {"trans_id":1234567890, "is_ocpc_deep":True, 
                    "deep_trans_type":28, "deep_ocpc_bid":40000},
                "media_category": 11, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                'brand':'原始brand', \
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                    'brand':'pdd','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}, \
            {"user_id": 54321, "plan_id": 22, "unit_id": 23, "winfo_id": 24, "idea_id": 25, "atp_id":26, "bid": 300, \
                "product_type":456, \
                "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4, \
                "general_trans_info": {"trans_id":1234567890, "is_ocpc_deep":True, 
                    "deep_trans_type":28, "deep_ocpc_bid":40000},
                "media_category": 11, \
                "title":"baichuan title", "desc":"baichuan ads desc", \
                "target_url":"https://www.baidu.com", \
                "show_url":"www.baidu.com", \
                "mt_id": 3176, "mt_json": "{'title':'test_title', \
                    'brand':'test_brand','desc':'test_desc', \
                    'videoid':'57589',\
                    'apk_name':'ss.pomelo.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}]


        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.266, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)
        
        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.015, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[get_hack_brand] get_hack_brand:[天猫618] in dict, key is [1234]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[get_hack_brand] get_hack_brand:[天猫年中购物节] in dict, key is [54321]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[get_hack_brand] get_hack_brand:[原始brand], switch is close or userid is not in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
