#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: mengxianggen
@copyright: Baidu Inc
@date: 2023.7.6
"""
from lib.feedasmodule.feedas_import import *
import time

class TestApkChannel(FeedAsCase):
    """
    TestApkChannel
    """
    OWNER = "mengxianggen"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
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
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]"
            ".style_strategy_desc[strategy_name=init_data].style_plugin_desc[plugin_name=newstyle_material_select]"
            ".alive", "0")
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

    def test_apk_channel(self):
        """
        test_apk_channel
        """

        # switches
        confdict = {
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_parse_crowd_package_ids_v2":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_user_understand_signal_xbox":"1",
            "DYNC_add_adplus_trans_info":"1",
            "DYNC_enable_apk_channel":"1",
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
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288]"
                                        ".src_params.as_truncate_num", 6)

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        flow_package_ids = "[\\\"1134065\\\"]"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":6,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;wosid:2",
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
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":11111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":22222222, "winfo_id":222222, "idea_id":222222, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":33333333, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},
                {"user_id":44444444, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},
                {"user_id":55555555, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},      
                {"user_id":66666666, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        bes_adv_channel_dict = BesAdvChannelDict()
        bes_adv_channel_dict.append(**{"src_id": 1288, "app_sid": "1288_appsid", "tu": "1288_tu",
                "user_id": 11111111, "plan_id": 0, "attribution": 1, "apk_channel_id": 11111111})
        bes_adv_channel_dict.append(**{"src_id": 1288, "app_sid": "1288_appsid", "tu": "1288_tu",
                "user_id": 22222222, "plan_id": 0, "attribution": 2, "apk_channel_id": 22222222})
        self.t.feedas.setReloadFile(BesAdvChannelDict, bes_adv_channel_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "apk_channel: src_id[1288] app_sid[1288_appsid] tu[1288_tu]" \
                    " userid[11111111] planid[1] attribution[1] channel_id[11111111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "apk_channel: set package_channe[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "apk_channel: src_id[1288] app_sid[1288_appsid] tu[1288_tu]" \
                    " userid[22222222] planid[2] attribution[2] channel_id[22222222]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "apk_channel: set package_channe[2] channel[22222222]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_default_apk_channel(self):
        """
        test_default_apk_channel
        """

        # switches
        confdict = {
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_parse_crowd_package_ids_v2":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_user_understand_signal_xbox":"1",
            "DYNC_add_adplus_trans_info":"1",
            "DYNC_enable_apk_channel":"1",
            "DYNC_default_apk_channel":"1",
            "DYNC_enable_apk_name_pv_filter":"1",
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
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288]"
                                        ".src_params.as_truncate_num", 6)

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        flow_package_ids = "[\\\"1134065\\\"]"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":6,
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
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":11111111, "plan_id":11111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":22222222, "plan_id":22222222, "winfo_id":222222, "idea_id":222222, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":33333333, "plan_id":33333333, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},
                {"user_id":44444444, "plan_id":44444444, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},
                {"user_id":55555555, "plan_id":55555555, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},      
                {"user_id":66666666, "plan_id":66666666, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "apk_channel: plan_id[11111111] set default package_channel[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "apk_channel: plan_id[22222222] set default package_channel[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "apk_channel: plan_id[33333333] set default package_channel[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_apk_size(self):
        """
        test_apk_size
        """

        # switches
        confdict = {
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_parse_crowd_package_ids_v2":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_user_understand_signal_xbox":"1",
            "DYNC_add_adplus_trans_info":"1",
            "DYNC_enable_set_apk_size":"1",
            "DYNC_enable_return_apk_size":"1",
            "DYNC_enable_apk_name_pv_filter":"1",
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
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288]"
                                        ".src_params.as_truncate_num", 6)

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        flow_package_ids = "[\\\"1134065\\\"]"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":6,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;wosid:2",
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
                "{\"key\":\"mobile_model\",\"value\":\"TEST_VIVO\"},"
                "{\"key\":\"os_id\",\"value\":\"2\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, flow_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        brand_apk_size_dict = BrandApkSizeDict()
        brand_apk_size_dict.append(**{"apk_name": "com.apk.test", "app_store_id": 8, "apk_size": 1024})
        self.t.feedas.setReloadFile(BrandApkSizeDict, brand_apk_size_dict)

        device_brand_format_dict = DeviceBrandFormatDict()
        device_brand_format_dict.append(**{"device_brand": "TEST_VIVO", "device_brand_id": 2, "device_price_id": 1})
        self.t.feedas.setReloadFile(DeviceBrandFormatDict, device_brand_format_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":11111111, "plan_id":11111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789,
                "apk_name": "com.apk.test"},
                {"user_id":22222222, "plan_id":22222222, "winfo_id":222222, "idea_id":222222, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789,
                "apk_name": "com.apk.test"},
                {"user_id":33333333, "plan_id":33333333, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                "apk_name": "com.apk.test"},
                {"user_id":44444444, "plan_id":44444444, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                "apk_name": "com.apk.test"},
                {"user_id":55555555, "plan_id":55555555, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                "apk_name": "com.apk.test"},      
                {"user_id":66666666, "plan_id":66666666, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                "apk_name": "com.apk.test"}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "set_apk_size os_id[2] device_brand_id[2] app_store_id[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set_apk_size apk_name[com.apk.test] apk_size[1024.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "return_apk_size apk_size[1024.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_union_flow_type(self):
        """test_union_flow_type"""

        # switches
        confdict = {
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_parse_crowd_package_ids_v2":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_user_understand_signal_xbox":"1",
            "DYNC_add_adplus_trans_info":"1",
            "DYNC_enable_apk_channel":"1",
            "DYNC_bes_quick_app_media_into_model_asp":"1",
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
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288]"
                                        ".src_params.as_truncate_num", 6)

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        flow_package_ids = "[\\\"1134065\\\"]"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":6,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;wosid:2",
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
                "{\"key\":\"union_flow_type\",\"value\":\"union_flow_type\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, flow_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":11111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":22222222, "winfo_id":222222, "idea_id":222222, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":33333333, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},
                {"user_id":44444444, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},
                {"user_id":55555555, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},      
                {"user_id":66666666, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        bes_adv_channel_dict = BesAdvChannelDict()
        bes_adv_channel_dict.append(**{"src_id": 1288, "app_sid": "1288_appsid", "tu": "1288_tu",
                "user_id": 11111111, "plan_id": 0, "attribution": 1, "apk_channel_id": 11111111})
        bes_adv_channel_dict.append(**{"src_id": 1288, "app_sid": "1288_appsid", "tu": "1288_tu",
                "user_id": 22222222, "plan_id": 0, "attribution": 2, "apk_channel_id": 22222222})
        self.t.feedas.setReloadFile(BesAdvChannelDict, bes_adv_channel_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "besas: aspreq get union flow type from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: union_flow_type[union_flow_type]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: quick app appsid[1288_appsid] trade1[union_flow_type] trade2[union_flow_type] if_wangzhuan[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

#sug_bid_price cts
    def test_sug_bid_price(self):
        """test_sug_bid_price"""

        # switches
        confdict = {
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_parse_crowd_package_ids_v2":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_user_understand_signal_xbox":"1",
            "DYNC_add_adplus_trans_info":"1",
            "DYNC_enable_apk_channel":"1",
            "DYNC_bes_quick_app_media_into_model_asp":"1",
            "DYNC_bes_huawei_sug_bid_price":"1",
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
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288]"
                                        ".src_params.as_truncate_num", 6)

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        flow_package_ids = "[\\\"1134065\\\"]"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":6,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;wosid:2",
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
                "{\"key\":\"union_flow_type\",\"value\":\"union_flow_type\"},"
                "{\"key\":\"sug_bid_price\",\"value\":\"3.1415926\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, flow_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":11111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":22222222, "winfo_id":222222, "idea_id":222222, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":33333333, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},
                {"user_id":44444444, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},
                {"user_id":55555555, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},      
                {"user_id":66666666, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        bes_adv_channel_dict = BesAdvChannelDict()
        bes_adv_channel_dict.append(**{"src_id": 1288, "app_sid": "1288_appsid", "tu": "1288_tu",
                "user_id": 11111111, "plan_id": 0, "attribution": 1, "apk_channel_id": 11111111})
        bes_adv_channel_dict.append(**{"src_id": 1288, "app_sid": "1288_appsid", "tu": "1288_tu",
                "user_id": 22222222, "plan_id": 0, "attribution": 2, "apk_channel_id": 22222222})
        self.t.feedas.setReloadFile(BesAdvChannelDict, bes_adv_channel_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "besas: aspreq get sug bid price from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: sug_bid_price[3.1415926]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_apk_size_v2(self):
        """
        test_apk_size_v2
        """

        # switches
        confdict = {
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_parse_crowd_package_ids_v2":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_user_understand_signal_xbox":"1",
            "DYNC_add_adplus_trans_info":"1",
            "DYNC_enable_set_apk_size":"1",
            "DYNC_enable_return_apk_size":"1",
            "DYNC_enable_apk_name_pv_filter":"1",
            "DYNC_bes_pkg_size_fix":"1",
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
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288]"
                                        ".src_params.as_truncate_num", 6)

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        flow_package_ids = "[\\\"1134065\\\"]"
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":6,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;wosid:2",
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
                "{\"key\":\"mobile_model\",\"value\":\"TEST_VIVO\"},"
                "{\"key\":\"os_id\",\"value\":\"2\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, flow_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        device_brand_format_dict = DeviceBrandFormatDict()
        device_brand_format_dict.append(**{"device_brand": "TEST_VIVO", "device_brand_id": 2, "device_price_id": 1})
        self.t.feedas.setReloadFile(DeviceBrandFormatDict, device_brand_format_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":11111111, "plan_id":11111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789,
                "apk_name": "com.apk.test"},
                {"user_id":22222222, "plan_id":22222222, "winfo_id":222222, "idea_id":222222, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789,
                "apk_name": "com.apk.test"},
                {"user_id":33333333, "plan_id":33333333, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                "apk_name": "com.apk.test"},
                {"user_id":44444444, "plan_id":44444444, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                "apk_name": "com.apk.test"},
                {"user_id":55555555, "plan_id":55555555, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                "apk_name": "com.apk.test"},      
                {"user_id":66666666, "plan_id":66666666, "winfo_id":333333, "idea_id":333333, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                "apk_name": "com.apk.test"}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "besas: return apk_size[0.000000] equal 0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_jimuyu_url(self):
        """
        test_jimuyu_url
        """
        # switches
        confdict = {
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_parse_crowd_package_ids_v2":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_user_understand_signal_xbox":"1",
            "DYNC_add_adplus_trans_info":"1",
            "DYNC_enable_set_jimuyu_url":"1",
            "DYNC_enable_return_jimuyu_url":"1",
            "DYNC_bes_media_jimuyu_url_control":"1",
            "DYNC_enable_apk_name_pv_filter":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288]"
                                        ".src_params.as_truncate_num", 6)

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        flow_package_ids = "[\\\"1134065\\\"]"
        mt_group = "[{'mt':'16525','size_group':[{'width':'640','height':'320'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":6,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;wosid:2",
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
                "{\"key\":\"mobile_model\",\"value\":\"TEST_VIVO\"},"
                "{\"key\":\"os_id\",\"value\":\"2\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, flow_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        bes_jimuyu_url_dict = BesJimuyuUrlDict()
        bes_jimuyu_url_dict.append(**{"apk_name": "com.apk.test", "doc_id": "*",
         "user_id": 0, "jimuyu_url": "https://jimuyu_url"})
        bes_jimuyu_url_dict.append(**{"apk_name": "com.apk.test", "doc_id": "*",
         "user_id": 11111111, "jimuyu_url": "https://jimuyu_url_userid"})
        self.t.feedas.setReloadFile(BesJimuyuUrlDict, bes_jimuyu_url_dict)

        bes_media_url_flow_control_dict = BesMediaUrlFlowControlDict()
        bes_media_url_flow_control_dict.append(**{"cmatch":700, "app_sid":"1288_appsid",
            "tu": "1288_tu", "flow_control":1})
        self.t.feedas.setReloadFile(BesMediaUrlFlowControlDict, bes_media_url_flow_control_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":11111111, "plan_id":11111111, "winfo_id":111111, "idea_id":1188765432, "mt_id": 16525,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789,
                "apk_name": "com.apk.test"},
                {"user_id":22222222, "plan_id":22222222, "winfo_id":222222, "idea_id":222222, "mt_id":16525,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789,
                "apk_name": "com.apk.test"},
                {"user_id":33333333, "plan_id":33333333, "winfo_id":333333, "idea_id":333333, "mt_id":16525,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                "apk_name": "com.apk.test"},
                {"user_id":44444444, "plan_id":44444444, "winfo_id":333333, "idea_id":333333, "mt_id":16525,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                "apk_name": "com.apk.test"},
                {"user_id":55555555, "plan_id":55555555, "winfo_id":333333, "idea_id":333333, "mt_id":16525,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                "apk_name": "com.apk.test"},      
                {"user_id":66666666, "plan_id":66666666, "winfo_id":333333, "idea_id":333333, "mt_id":16525,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                "apk_name": "com.apk.testno"}
                ]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "set_jimuyu_url: apk_name[com.apk.test] jimuyu_url[https://jimuyu_url]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "return_jimuyu_url jimuyu_url[https://jimuyu_url]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_media_url_filter] userid[66666666] mtid[16525] tu[1288_tu] no jumuyu_url"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_disable_jimuyu_url_check(self):
        """
        test_disable_jimuyu_url_check
        """
        # switches
        confdict = {
            "DYNC_bes_close_personal_mode": "1",
            "DYNC_add_adx_trans":"1",
            "DYNC_parse_crowd_package_ids_v2":"1",
            "DYNC_enable_adx_media_attribute":"1",
            "DYNC_enable_user_understand_signal_xbox":"1",
            "DYNC_add_adplus_trans_info":"1",
            "DYNC_enable_set_jimuyu_url":"1",
            "DYNC_enable_return_jimuyu_url":"1",
            "DYNC_bes_media_jimuyu_url_control":"1",
            "DYNC_enable_apk_name_pv_filter":"1",
            "DYNC_disable_jimuyu_url_check":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", "new_predict_phases[phase_name=unified_p" \
                "redict_phase].models[model_name=feedasq].enabled", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_get_crowdpackage_appinfo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_cuid_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_record_visit_mode", "1")
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288]"
                                        ".src_params.as_truncate_num", 6)

        # imas_tester
        appinfo = "[{'score':'0.0','id':'fa21c9b05ac4aac953c2912e5c1f6a90'}," \
                    "{'score':'0.0','id':'64680f396de48bfc4e97367589838288'}]"
        flow_package_ids = "[\\\"1134065\\\"]"
        mt_group = "[{'mt':'16525','size_group':[{'width':'640','height':'320'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":6,
            "req_print":"cuid:A377367517B4C7570DE8A5B1EB191DD2;wosid:2",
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
                "{\"key\":\"mobile_model\",\"value\":\"TEST_VIVO\"},"
                "{\"key\":\"os_id\",\"value\":\"2\"},"
                "{\"key\":\"appInfo\",\"value\":\"%s\"}]}" % (mt_group, flow_package_ids, appinfo)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        bes_jimuyu_url_dict = BesJimuyuUrlDict()
        self.t.feedas.setReloadFile(BesJimuyuUrlDict, bes_jimuyu_url_dict)

        bes_media_url_flow_control_dict = BesMediaUrlFlowControlDict()
        bes_media_url_flow_control_dict.append(**{"cmatch":700, "app_sid":"1288_appsid",
            "tu": "1288_tu", "flow_control":2})
        self.t.feedas.setReloadFile(BesMediaUrlFlowControlDict, bes_media_url_flow_control_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":11111111, "plan_id":11111111, "winfo_id":111111, "idea_id":1188765432, "mt_id": 16525,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789,
                "apk_name": "com.apk.test"} 
                ]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "bes_media_url_filter: cmatch[700] appsid[1288_appsid] tu[1288_tu] " \
                "find flow_control[2] disable_jimuyu_url_check"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_media_url_filter] userid[11111111] mtid[16525] tu[1288_tu] no jumuyu_url"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
