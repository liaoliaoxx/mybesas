#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: gaoyinglei
@copyright: Baidu Inc
@date: 2024.01.10
"""

from lib.feedasmodule.feedas_import import *

class TestIosDp(FeedAsCase):
    """
    test ios dp
    """
    OWNER = "gaoyinglei"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common configuration can be written here"""
        # switches
        confdict = {
            "DYNC_mt_mulit_size_info":"1",
            "DYNC_add_adx_trans":"1",
            "DYNC_enable_parse_extension":"1",
            "DYNC_enable_parse_extension_sdk_v":"1",
            "DYNC_add_mt_whitelist_new":"1",
            "DYNC_enable_bes_splice_open_screen":"1",
            "DYNC_open_screen_mt_temp_measure":"1",
            "DYNC_component_mt":"1",
            "DYNC_bes_mt_transform_xbox":"1",
            "DYNC_magic_is_open":"1",
            "DYNC_pic3_transform_part_flow":"1",
            "DYNC_bes_mt_transform_type_flag":"1",
            "DYNC_bes_mt_transform_xbox_fix":"1",
            "DYNC_bes_vivo_mt_support":"1",
            "DYNC_bes_mt_trans_update":"1",
            "DYNC_bes_pic_size_fix":"1",
            "DYNC_oppo_mt_support":"1",
            "DYNC_fix_iad_ex":"1",
            "DYNC_get_pic_size_from_feedbs_res":"1",
            "DYNC_parse_iad_ex_effective":"1",
            "DYNC_enable_extract_url_apk_videoid_from_json":"1",
            "DYNC_ios_add_app_id":"1",
            "DYNC_ios_active_add_na_url":"1",
            "DYNC_move_plugin_to_data_prepare_parallel":"1",
            "DYNC_parse_iadid_ex_for_besroiq_model_fix":"1",
            "DYNC_get_enetity_id_from_proxy": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.InsertConfByCfmod("global_params", "parse_extension_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", 5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=truncate]."
                "plugin_desc[plugin_name=default_show_control].alive", 1)
        # self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
        #         "style_strategy_desc[strategy_name=truncate]."
        #         "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

    def test_ios_del_dp(self):
        """
        test_ios_del_dp
        """
        mt_group = "[{'mt':'16582','size_group':[{'width':'720','height':'1280'}]},\
            {'mt':'16583','size_group':[{'width':'720','height':'1280'}]}]"
        
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "adx_req_trans":"{\"id\":\"333333\", \"extension\":\"{'sdk_v':'ios5.31'}\"}",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
            "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"720\"},"
            "{\"key\":\"sdk_iadlist\",\"value\":\"15,2,\"},"\
            "{\"key\":\"iadex\",\"value\":\"7,2\"},"\
            "{\"key\":\"pic_height\", \"value\":\"1280\"},"\
            "{\"key\":\"app_ver\", \"value\":\"app123456\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_del_dp_ulk_for_uninstalled_active":"1",
            "DYNC_del_dp_ulk_for_unknown_active":"1",
            "DYNC_parse_app_ver":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set proxy stub
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 51, "idea_id": 51, "plan_id": 51, "unit_id": 51, "winfo_id": 51, "bid": 200, \
            "title": "zhenaiwang", "desc": "love 2 ads desc", "trans_type":4, "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16582, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'duration':3, 'desc':'desc', 'reserved':{'videoid':6161697,'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com?moniurl','video_target_rcv_url':'', 'app_id':'123456', \
            'poster':'https://feed-image.baidu.com/0/pic/c87777bde275d5e2a3f9578060403072.jpg', \
            'exposure_url':'http://www.baidu.com?exprourl','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'video_url':'http://nadvideo.baidu.com/35205_20190703144252_769531.mp4','isSmartUrl':false, \
            'videoid':6161697, \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/c87777bde275d5e2a3f9578060403072.jpg'}]}"},
            {"user_id": 52, "idea_id": 52, "plan_id": 52, "unit_id": 52, "winfo_id": 52, "entity_id": 522, "bid": 300, \
            "title": "title_2", "desc": "love 2 ads desc", "trans_type":4, "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16583, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'duration':5, 'desc':'desc', 'reserved':{'videoid':6161820,'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com','video_target_rcv_url':'', \
            'poster':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg', \
            'exposure_url':'','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'video_url':'http://nadvideo.baidu.com/35240_20190703203314_836914.mp4','isSmartUrl':false, \
            'videoid':6161820, 'na_url': 'snssdk1128://',\
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg'}]}"},
            {"user_id": 53, "idea_id": 53, "plan_id": 53, "unit_id": 53, "winfo_id": 53, "entity_id": 53, "bid": 300, \
            "title": "title_2", "desc": "love 2 ads desc", "trans_type":4, "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16583, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'duration':5, 'desc':'desc', 'reserved':{'videoid':6161820,'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com','video_target_rcv_url':'', 'app_id':'3456', \
            'poster':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg', \
            'exposure_url':'','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'video_url':'http://nadvideo.baidu.com/35240_20190703203314_836914.mp4','isSmartUrl':false, \
            'videoid':6161820, 'na_url': '', 'ulkUrl': 'https://ulk.com', \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg'}]}"},
            ]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "parse app_ver[app123456]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "ios_iad_effective_appid_set add app_id[111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "ios_iad_effective_appid_set add app_id[222]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "user_id[52] app_id[-] app_install_state[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "user_id[52] del na_url[snssdk1128://]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "user_id[53] app_id[333] app_install_state[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "user_id[53] del ulk_url[https://ulk.com]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "user_id[51] app_id[111] app_install_state[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "im_res_print set bdapp_video_wtype[app123456]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_ios_add_dp(self):
        """
        test_ios_add_dp
        """
        mt_group = "[{'mt':'16582','size_group':[{'width':'720','height':'1280'}]},\
            {'mt':'16583','size_group':[{'width':'720','height':'1280'}]}]"
        
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "adx_req_trans":"{\"id\":\"333333\", \"extension\":\"{'sdk_v':'ios5.31'}\"}",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
            "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"720\"},"
            "{\"key\":\"sdk_iadlist\",\"value\":\"15,2,\"},"\
            "{\"key\":\"iadex\",\"value\":\"7,2\"},"\
            "{\"key\":\"pic_height\", \"value\":\"1280\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_add_dp_ulk_for_installed_active":"1",
            "DYNC_add_dp_ulk_for_unknown_active":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set proxy stub
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 51, "idea_id": 51, "plan_id": 51, "unit_id": 51, "winfo_id": 51, "bid": 200, \
            "title": "zhenaiwang", "desc": "love 2 ads desc", "trans_type":4, "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16582, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'duration':3, 'desc':'desc', 'reserved':{'videoid':6161697,'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com?moniurl','video_target_rcv_url':'', 'app_id':'123456', \
            'poster':'https://feed-image.baidu.com/0/pic/c87777bde275d5e2a3f9578060403072.jpg', \
            'exposure_url':'http://www.baidu.com?exprourl','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'video_url':'http://nadvideo.baidu.com/35205_20190703144252_769531.mp4','isSmartUrl':false, \
            'videoid':6161697, \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/c87777bde275d5e2a3f9578060403072.jpg'}]}"},
            {"user_id": 52, "idea_id": 52, "plan_id": 52, "unit_id": 52, "winfo_id": 52, "entity_id": 522, "bid": 300, \
            "title": "title_2", "desc": "love 2 ads desc", "trans_type":4, "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16583, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'duration':5, 'desc':'desc', 'reserved':{'videoid':6161820,'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com','video_target_rcv_url':'', \
            'poster':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg', \
            'exposure_url':'','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'video_url':'http://nadvideo.baidu.com/35240_20190703203314_836914.mp4','isSmartUrl':false, \
            'videoid':6161820, 'na_url': 'snssdk1128://',\
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg'}]}"},
            {"user_id": 53, "idea_id": 53, "plan_id": 53, "unit_id": 53, "winfo_id": 53, "entity_id": 53, "bid": 300, \
            "title": "title_2", "desc": "love 2 ads desc", "trans_type":4, "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16583, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'duration':5, 'desc':'desc', 'reserved':{'videoid':6161820,'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com','video_target_rcv_url':'', 'app_id':'3456', \
            'poster':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg', \
            'exposure_url':'','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'video_url':'http://nadvideo.baidu.com/35240_20190703203314_836914.mp4','isSmartUrl':false, \
            'videoid':6161820, 'na_url': '', 'ulkUrl': 'https://ulk.com', \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg'}]}"},
            ]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "seek entity_id_new[522] in AdvNaUrlDict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "add ulkUrl[https://522.com]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "seek user_id[51] in AdvNaUrlDict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "add na_url[snssdk1128://]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "add ulkUrl[https://51.com]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "add ulkScheme[sssdk1110://]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
