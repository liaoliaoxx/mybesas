# -*- coding: utf-8 -*-
"""
@author: zhouying13; pengpeiyan@baidu.com
@copyright: Baidu Inc
@date: 2022.04.02
"""
from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue
import time

class TestVivoCrowdPackageAppinfo(FeedAsCase):
    """
    TestVivoCrowdPackageAppinfo
    """
    OWNER = "yuyang37"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """�?用配�?等可在这里写"""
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

    def test_vivo_crowdpackage_appinfo(self):
        """TestVivoCrowdPackageAppinfo"""
        
        # conf
        confdict = {
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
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
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, crowd_package_ids, appinfo)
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

        exp_str = "feedas: parse_crowdpackage_appinfo DYNC_bes_get_crowdpackage_appinfo is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: get crowd_package_ids[['1134065','1167717']]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: get crowd_package_status[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: score[0.000000] id[fa21c9b05ac4aac953c2912e5c1f6a90] pair emplace_back"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: score[0.000000] id[64680f396de48bfc4e97367589838288] pair emplace_back"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: return used crowd_package_ids[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_shop_increase_ratio(self):
        """TestBesShopIncreasRatio"""
        
        # conf
        confdict = {
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_bes_shop_increase_ratio":"1",
            "DYNC_simulation_pblog": "1",
            "DYNC_increase_ratios_into_simu_log": "1",
            "DYNC_increase_ratio_into_proxy": "1",
            "DYNC_enable_adx_media_attribute": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        increase_ratios = "['com.kuaishou.nebula:0.300000','com.smile.gifmaker:0.200000']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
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
                "{\"key\":\"increase_ratios\",\"value\":\"%s\"},"
                "{\"key\":\"crowdPackageIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, increase_ratios, crowd_package_ids, appinfo)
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

        exp_str = "besas: parse_increase_ratio DYNC_parse_increase_ratio is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse increase_ratios from afdbes"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after string split increase_ratios contains pkg_info[com.kuaishou.nebula] increase_ratio[0.30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after string split increase_ratios contains pkg_info[com.smile.gifmaker] increase_ratio[0.20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_shop_increase_ratios_simu: "\
            "bes_shop_increase_ratios[com.kuaishou.nebula#0.30_com.smile.gifmaker#0.20_]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_oppo_cat(self):
        """TestOppoCat"""

        # conf
        confdict = {
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_enable_parse_oppo_cat":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_media_attribute_log":"1",
            "DYNC_ad_cpm_layer_fix":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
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
                "{\"key\":\"appInfo\",\"value\":\"%s\"},"
                "{\"key\":\"oppo_cat1\",\"value\":\"12\"},"
                "{\"key\":\"oppo_cat\",\"value\":\"1200\"}]}" % (mt_group, crowd_package_ids, appinfo)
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

    def test_huawei_store_attribute(self):
        """test_huawei_store_attribute"""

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
            "DYNC_bes_pkg_whitelist_hierarchy_pos_signal":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")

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

        exp_str = "huawei_search_info get pkg[test_apk1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trade_whitelist emplace trade[111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trade_whitelist emplace trade[222]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trade_blacklist emplace trade[333]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trade_blacklist emplace trade[444]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ideaid_blacklist emplace idea_id[111111111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ideaid_blacklist emplace idea_id[222222222]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "media_attribute_set add trade_whitelist[222]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "media_attribute_set add trade_whitelist[111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "media_attribute_set add trade_blacklist[444]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "media_attribute_set add trade_blacklist[333]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "media_attribute_set add ideaid_blacklist[222222222]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "media_attribute_set add ideaid_blacklist[111111111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: hierarchy_trigger_signals add [0] pkg_whitelist_pos_3rd_gear_item"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_fix_huawei_kw(self):
        """test_fix_huawei_kw"""

        # conf
        confdict = {
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_media_attribute_log":"1",
            "DYNC_enable_parse_media_attribute":"1",
            "DYNC_enable_parse_huawei_search_info":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")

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

        exp_str = "huawei_search_info get pkg[test_apk1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "do not filter with kw"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_fix_huawei_kw_merge(self):
        """test_fix_huawei_kw_merge"""

        # conf
        confdict = {
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_media_attribute_log":"1",
            "DYNC_enable_parse_media_attribute":"1",
            "DYNC_enable_parse_huawei_search_info":"1",
            "DYNC_enable_filter_with_huawei_kw":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")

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

        exp_str = "huawei_search_info get pkg[test_apk1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pkg_whitelist is empty, use huawei_search_info as pkg_whitelist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_fix_huawei_kw_app_info(self):
        """test_fix_huawei_kw_app_info"""

        # conf
        confdict = {
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_media_attribute_log":"1",
            "DYNC_enable_parse_media_attribute":"1",
            "DYNC_enable_parse_huawei_search_info":"1",
            "DYNC_enable_huawei_kw_app_info":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")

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

        exp_str = "huawei_search_info get pkg[test_apk1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "put huawei_search_info kw pkg[test_apk1] to app_info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_huawei_kw_length_conf(self):
        """test_huawei_kw_length_conf"""
        # conf
        confdict = {
            "DYNC_add_bes_related_field": "1",
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_media_attribute_log":"1",
            "DYNC_enable_parse_media_attribute":"1",
            "DYNC_enable_parse_huawei_search_info":"1",
            "DYNC_enable_huawei_kw_app_info":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")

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
                "{\"key\":\"dc_req_pkg\", \"value\":\"test_media_apk_name\"},"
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

        exp_str = "get huawei_kw_max_length[5000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "huawei_search_info get pkg[test_apk1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "put huawei_search_info kw pkg[test_apk1] to app_info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_parse_huawei_search_info_v2(self):
        """test_parse_huawei_search_info_v2"""
        # conf
        confdict = {
            "DYNC_bes_close_personal_mode":"1",
            "DYNC_add_adx_trans":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_media_attribute_log":"1",
            "DYNC_enable_parse_huawei_search_info_v2":"1",
            "DYNC_enable_kw_to_asp_log":"1",
            "DYNC_enable_pkg_whitelist_to_asp_log":"1",
            "DYNC_enable_general_trans_huawei_search_info":"1",
            "DYNC_enable_filter_with_huawei_kw":"1",
            "DYNC_enable_huawei_kw_app_info":"1",
            "DYNC_enable_media_apk_name_to_asp_log":"1",
            "DYNC_add_bes_related_field":"1",
            "DYNC_enable_feedbesroihq": "1",
            "DYNC_enable_wangzhuan_feature":"1",
            "DYNC_bes_open_screen_size_adapt_v2":"1",
            "DYNC_enable_bes_huawei_index_fea":"1",
            "DYNC_bes_open_screen_size_adapt_v2_fix":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=process_xbox_before_predictor]"
                ".alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_extract_url_apk_videoid_from_json", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "kw_1st_gear_size", 3)
        self.t.feedas.ModifyConfByCfmod("global_params", "kw_2nd_gear_size", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_kw_hierarchy_trigger_signals", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_original_query_hierarchy_trigger_signals", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_pkg_whitelist_hierarchy_trigger_signals", "1")

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        media_attribute = "{'pkg_whitelist':['test_apk1','test_apk2'],'pkg_blacklist':['test_apk3']}"
        huawei_search_info = "{'qry':'test_qry','chnl':'test_chnl','relevance':[2]," \
                            "'kws':[{'type':3,'kw':'test_apk1'},{'type':3,'kw':'test_apk2'},{'type':3,'kw':'test_apk3'}," \
                            "{'type':3,'kw':'test_apk4'},{'type':3,'kw':'test_apk5'},{'type':3,'kw':'test_apk6'}," \
                            "{'type':2,'kw':'test_分类1'},{'type':2,'kw':'test_分类2'},{'type':2,'kw':'test_分类3'}," \
                            "{'type':1,'kw':'test_应用1'},{'type':1,'kw':'test_应用2'},{'type':1,'kw':'test_应用3'}]}"
        trade_whitelist = "[111,222]"
        trade_blacklist = "[333,444]"
        ideaid_blacklist = "[111111111,222222222]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "bes_level":6,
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
                "{\"key\":\"dc_req_pkg\", \"value\":\"test_media_apk_name\"},"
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

        feedbesroihq_result = [
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)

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
                'zhitou_url':'market://details?id=com.baidu', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # resart feedas
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "get huawei_kw_max_length[5000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse huawei_search_info qry[test_qry]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse huawei_search_info chnl[test_chnl]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse huawei_search_info relevance[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "emplace huawei_search_info kws: type[3], kw[test_apk1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pkg_whitelist is empty, use huawei_search_info as pkg_whitelist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "put huawei_search_info kw pkg[test_apk1] to app_info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "huawei_search_info set qry[test_qry] chnl[test_chnl]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "huawei_search_info add relevance[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "huawei_search_info add kw_item: type[3] kw[test_apk1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print:huawei_kw[test_apk1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print:pkg_whitelist[test_apk1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_bes_huawei_kw [test_apk4,test_apk3,test_apk6,test_apk5,test_apk2,test_apk1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        for i in range(6):
            exp_str = "get_pkg_whitelist \[.*test_apk%d.*\]" % (i + 1)
            AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        exp_str = "get_media_apk_name [test_media_apk_name]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_is_zhitou [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "hierarchy_trigger_signals add [3] kw_apkname_1st_gear"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hierarchy_trigger_signals add [1] kw_apkname_2nd_gear"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hierarchy_trigger_signals add [2] kw_apkname_3rd_gear"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hierarchy_trigger_signals add [3] kw_appname_1st_gear"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hierarchy_trigger_signals add [0] kw_appname_2nd_gear"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hierarchy_trigger_signals add [0] kw_appname_3rd_gear"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hierarchy_trigger_signals add [3] kw_apptype"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "hierarchy_trigger_signals add original_query_item [�ʻ�]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hierarchy_trigger_signals add pkg_whitelist_item [6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_trans_kw_to_gbk(self):
        """test_trans_kw_to_gbk"""
        # conf
        confdict = {
            "DYNC_bes_close_personal_mode":"1",
            "DYNC_add_adx_trans":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_media_attribute_log":"1",
            "DYNC_enable_parse_huawei_search_info_v2":"1",
            "DYNC_enable_kw_to_asp_log":"1",
            "DYNC_enable_pkg_whitelist_to_asp_log":"1",
            "DYNC_enable_general_trans_huawei_search_info":"1",
            "DYNC_enable_filter_with_huawei_kw":"1",
            "DYNC_enable_huawei_kw_app_info":"1",
            "DYNC_enable_media_apk_name_to_asp_log":"1",
            "DYNC_add_bes_related_field":"1",
            "DYNC_enable_feedbesroihq": "1",
            "DYNC_enable_wangzhuan_feature":"1",
            "DYNC_bes_open_screen_size_adapt_v2":"1",
            "DYNC_bes_open_screen_size_adapt_v2_fix":"1",
            "DYNC_trans_kw_to_gbk":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=process_xbox_before_predictor]"
                ".alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_extract_url_apk_videoid_from_json", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "['1134065','1167717']"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        media_attribute = "{'pkg_whitelist':['test_apk1','test_apk2'],'pkg_blacklist':['test_apk3']}"
        huawei_search_info = "{'qry':'test_qry','chnl':'test_chnl','relevance':[2]," \
                            "'kws':[{'type':3,'kw':'test_apk1'},{'type':2,'kw':'����Ƶ'}]}"
        trade_whitelist = "[111,222]"
        trade_blacklist = "[333,444]"
        ideaid_blacklist = "[111111111,222222222]"
        confdict_1 = {
            "src_num":1,
            "src_id_0":1288,
            "bes_level":6,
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
                "{\"key\":\"dc_req_pkg\", \"value\":\"test_media_apk_name\"},"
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
                'zhitou_url':'market://details?id=com.baidu', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # resart feedas
        self.t.feedas.restart()
        self.t.tester.sendReq()

    def test_crowd_package_fix_1(self):
        """TestCrowdPackageFix_1"""
        
        # conf
        confdict = {
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans":"1",
                "DYNC_parse_crowd_package_ids_v2":"1",
                "DYNC_enable_adx_media_attribute":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "[\\\"1134065\\\",\\\"1167717\\\"]"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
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
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, crowd_package_ids, appinfo)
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

        exp_str = 'crowd_package_ids emplace id[1134065]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'crowd_package_ids emplace id[1167717]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'add crowd_package_id[1134065]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'add crowd_package_id[1167717]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_crowd_package_fix_2(self):
        """TestCrowdPackageFix_2"""
        
        # conf
        confdict = {
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans":"1",
                "DYNC_parse_crowd_package_ids_v2":"1",
                "DYNC_enable_adx_media_attribute":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        crowd_package_ids = "[\\\"1134065\\\"]"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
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
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, crowd_package_ids, appinfo)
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

        exp_str = 'crowd_package_ids emplace id[1134065]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'add crowd_package_id[1134065]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_flow_package_ids(self):
        """TestFlowPackageIds"""
        
        # conf
        confdict = {
                "DYNC_bes_close_personal_mode": "1",
                "DYNC_add_adx_trans":"1",
                "DYNC_parse_crowd_package_ids_v2":"1",
                "DYNC_enable_adx_media_attribute":"1",
                "DYNC_enable_user_understand_signal_xbox":"1",
                "DYNC_add_adplus_trans_info":"1",
                "DYNC_enable_parse_flow_package_ids":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clear_user_lbs_feature", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="
                + "interact_with_predictor].alive", "1")

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        flow_package_ids = "[\\\"1134065\\\"]"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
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
                "{\"key\":\"flowPkgIds\",\"value\":\"%s\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, flow_package_ids, appinfo)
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

        exp_str = 'flow_package_ids_item emplace id[1134065]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'HierarchyTriggerSignals [flow_package_ids], size[1] add into adplus'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
