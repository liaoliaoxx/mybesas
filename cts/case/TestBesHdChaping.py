#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: songzihui
@copyright: Baidu Inc
@date: 2023.03.28
"""

from lib.feedasmodule.feedas_import import *
import time
   
class TestBesHdChaping(FeedAsCase):
    """TestBesHdChaping""" 
    OWNER = "songzihui"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    
    def setUp(self):
        """公用配置等可在这里写"""
        confdict = {
            "src_id_0":1288,
            "src_num":1,
            "req_num_0":3,
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"video_time_length\",\"value\":\"60\"},"
                "{\"key\":\"cmode\",\"value\":\"2\"}"
            "]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", 5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=truncate]."
                "plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=adv_mt_json_process]"
            ".style_strategy_desc[strategy_name=set_adv_status].style_plugin_desc[plugin_name=bes_set_desc_content]"
            ".alive", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_mt_transform_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=bes_mt_transform_prepare].alive", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_oppo_mt_support", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_mt_mulit_size_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_mt_whitelist_new", "1")

        confdict = {
            "DYNC_mt_mulit_size_info":"1",
            "DYNC_add_mt_whitelist_new":"1",
            "DYNC_enable_bes_adjust_mt_info":"1",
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
            "DYNC_enable_imageuserq":"1",
            "DYNC_bes_tu_request_userq":"1",
            "DYNC_get_pic_size_from_feedbs_res":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_video_feature")


    def testbeshudongchaping(self):
        """test_hudong_chaping"""
        # conf
        confdict = {
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_media_attribute_log":"1",
            "DYNC_enable_parse_media_attribute":"1",
            "DYNC_enable_parse_huawei_search_info":"1",
            "DYNC_enable_parse_trade_list":"1",
            "DYNC_enable_ideaid_blacklist":"1",
            "DYNC_enable_parse_pkg_whitelist":"1",
            "DYNC_enable_parse_pkg_blacklist":"1",
		    "DYNC_enable_hd_support_chaping":"1",
            "DYNC_enable_parse_bes_hd_chaping":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_hd_support_chaping", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_parse_bes_hd_chaping", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")
    
        # set dict
        dict1 = BesHdChapingUseridDict()
        dict1.append(**{"userid":"1"})
        self.t.feedas.setReloadFile(BesHdChapingUseridDict, dict1)
    
        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        media_attribute = "{'pkg_whitelist':['test_apk1','test_apk2'],'pkg_blacklist':['test_apk3']}"
        huawei_search_info = "{'kws':[{'type':3,'kw':'test_apk1'}]}"
        trade_whitelist = "[111,222]"
        trade_blacklist = "[333,444]"
        ideaid_blacklist = "[111111111,222222222]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"t_act_url\",\"value\":\"1\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"},"
                "{\"key\":\"oppo_cat1\",\"value\":\"12\"},"
                "{\"key\":\"oppo_cat\",\"value\":\"1200\"},"
                "{\"key\":\"media_attribute\",\"value\":\"%s\"},"
                "{\"key\":\"huawei_search_info\",\"value\":\"%s\"},"
                "{\"key\":\"trade_whitelist\",\"value\":\"%s\"},"
                "{\"key\":\"trade_blacklist\",\"value\":\"%s\"},"
                "{\"key\":\"ideaid_blacklist\",\"value\":\"%s\"}]}" %\
                (mt_group, crowd_package_ids, appinfo,\
                media_attribute, huawei_search_info,\
                trade_whitelist, trade_blacklist, ideaid_blacklist)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':16515, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # resart feedas
        self.t.feedas.restart()
        self.t.tester.sendReq()
    
        exp_str = "parse_bes_hd_chaping success"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "Bes_Hd_Chaping_Userid[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add_bes_hd_chaping success"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAppidToAtiontype(self):
        """testAppidToAtiontype"""
        # conf

        getui_apkname_appid_dict = GetuiApknameAppidDict()
        getui_apkname_appid_dict.append(**{"apkname":"ss.baidu.com", "appid":333}) 
        getui_apkname_appid_dict.append(**{"apkname":"ss.pomelo.com", "appid":111}) 
        getui_apkname_appid_dict.append(**{"apkname":"ss.autumn.com", "appid":222}) 
        self.t.feedas.setReloadFile(GetuiApknameAppidDict, getui_apkname_appid_dict)

        confdict = {
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_media_attribute_log":"1",
            "DYNC_enable_parse_media_attribute":"1",
            "DYNC_enable_parse_huawei_search_info":"1",
            "DYNC_enable_parse_trade_list":"1",
            "DYNC_enable_ideaid_blacklist":"1",
            "DYNC_enable_parse_pkg_whitelist":"1",
            "DYNC_enable_parse_pkg_blacklist":"1",
		    "DYNC_enable_hd_support_chaping":"1",
            "DYNC_enable_parse_bes_hd_chaping":"1",
            "DYNC_bes_appid_to_action_type":"1",
            "DYNC_parse_iadid_ex_for_besroiq_model_fix":"1",
            "DYNC_parse_iadid_ex_for_besroiq_model":"1",
            "DYNC_fix_iad_ex": "1",
            "DYNC_enable_extract_url_apk_videoid_from_json":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_hd_support_chaping", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_parse_bes_hd_chaping", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")
    
        # set dict
        dict1 = BesHdChapingUseridDict()
        dict1.append(**{"userid":"1"})
        self.t.feedas.setReloadFile(BesHdChapingUseridDict, dict1)
    
        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        media_attribute = "{'pkg_whitelist':['test_apk1','test_apk2'],'pkg_blacklist':['test_apk3']}"
        huawei_search_info = "{'kws':[{'type':3,'kw':'test_apk1'}]}"
        trade_whitelist = "[111,222]"
        trade_blacklist = "[333,444]"
        ideaid_blacklist = "[111111111,222222222]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;"
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"iadex\",\"value\":\"7,2\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                "{\"key\":\"pic_height\", \"value\":\"720\"},"
                "{\"key\":\"video_vid\",\"value\":\"88888888\"},"
                "{\"key\":\"dislike_no_dsp\",\"value\":\"1\"},"
                "{\"key\":\"video_time_length\",\"value\":\"200\"},"
                "{\"key\":\"cmode\",\"value\":\"0\"},"
                "{\"key\":\"privacy_auth\",\"value\":\"2\"},"
                "{\"key\":\"crowdStatus\",\"value\":\"1\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"t_act_url\",\"value\":\"1\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"},"
                "{\"key\":\"oppo_cat1\",\"value\":\"12\"},"
                "{\"key\":\"oppo_cat\",\"value\":\"1200\"},"
                "{\"key\":\"media_attribute\",\"value\":\"%s\"},"
                "{\"key\":\"huawei_search_info\",\"value\":\"%s\"},"
                "{\"key\":\"trade_whitelist\",\"value\":\"%s\"},"
                "{\"key\":\"trade_blacklist\",\"value\":\"%s\"},"
                "{\"key\":\"ideaid_blacklist\",\"value\":\"%s\"}]}" %\
                (mt_group, crowd_package_ids, appinfo,\
                media_attribute, huawei_search_info,\
                trade_whitelist, trade_blacklist, ideaid_blacklist)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict_1)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':16515, "general_trans_info":{"app_id":"12345"}, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'apk_name':'ss.pomelo.com', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com",
                "general_trans_info":{"app_id":"111"}, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'apk_name':'ss.pomelo.com', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com",
                "general_trans_info":{"app_id":""}, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'apk_name':'ss.baidu.com', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # resart feedas
        self.t.feedas.restart()
        self.t.tester.sendReq()
    
        exp_str = "besas: adv->app_id_new[111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "iad applist appid all size:[48], iad applist appid :[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: appid[111] install_status[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: appid[12345] install_status[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        
