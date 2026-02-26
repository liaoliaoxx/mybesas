#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: yuyang37
@copyright: Baidu Inc
@date: 2022.03.23
"""
from lib.feedasmodule.feedas_import import *

class TestBesVideoTransform(FeedAsCase):
    """test_bes_video_transform"""
    OWNER = "yuyang37"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """set_up"""
        # add DYNC switches
        confdict = {
            "search_id": 1234567,
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"refresh_state\",\"value\":\"2\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                        "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
                        "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3177\"},"
                        "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
            "]}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # add DYNC switches
        confdict = {
            "DYNC_component_mt":"1",
            "DYNC_mt_mulit_size_info":"1",
            "DYNC_enable_bes_splice_open_screen":"1",
            "DYNC_add_mt_whitelist_new":"1",
            "DYNC_open_screen_mt_temp_measure":"1",
            "DYNC_oppo_mt_support":"1",
            "DYNC_enable_bes_adjust_mt_info":"1",
            "DYNC_style_plugin_manager_upgrade":"1",
            "DYNC_bes_mt_transform_xbox":"1",
            "DYNC_magic_is_open":"1",
            "DYNC_pic3_transform_part_flow":"1",
            "DYNC_bes_mt_transform_type_flag":"1",
            "DYNC_bes_mt_transform_xbox_fix":"1",
            "DYNC_bes_vivo_mt_support":"1",
            "DYNC_bes_mt_trans_update":"1",
            "DYNC_bes_pic_size_fix":"1",
            "DYNC_get_pic_size_from_feedbs_res":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_mt_transform_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", 5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=truncate]."
                "plugin_desc[plugin_name=default_show_control].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=bes_mt_transform_prepare].alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=filter]."
                        "plugin_desc[plugin_name=bes_mt_transform_filter].alive", "1")
    
    def test_bes_video_transform_set_flag(self):
        """test_bes_video_transform_set_flag"""
        
        bes_tu_image_type_dict = BesTuImageTypeDict() 
        bes_tu_image_type_dict.append(**{"tu":"1288_appsid", "pic_width":"0", "pic_height":"0",
                "image_type_list":"[\t104\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)

        mt_group = "[{'mt':'16513','size_group':[{'width':'1280','height':'720'}]},\
                    {'mt':'16515','size_group':[{'width':'1280','height':'720'}]}]"
        confdict = {
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1080\"},"
                "{\"key\":\"pic_height\", \"value\":\"1920\"}]}" % (mt_group)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_vivo_mt_support_v2", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_vivo_interface_upgrade", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_video_transform_flag", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_appsid_get_image_type", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "vivo_image_type_list", "81,82,83,84,85,86,87")

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16525, "bid":100},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id": 16518, "bid":100}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "feedas: app_sid[1288_appsid] get image_type[104]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "video_to_big for bes_mt_transform_type[192]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "feedas: video transform set bes_mt_transform_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "adv[111111] bes_mt_transform_create_video add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[222222] bes_mt_transform_create_video add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [16518] to [16515]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [16525] to [16513]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_pa_transform_set_flag(self):
        """test_bes_pa_transform_set_flag"""
        
        bes_tu_image_type_dict = BesTuImageTypeDict() 
        bes_tu_image_type_dict.append(**{"tu":"1288_appsid", "pic_width":"0", "pic_height":"0",
                "image_type_list":"[\t104\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)

        mt_group = "[{'mt':'16513','size_group':[{'width':'1280','height':'720'}]},\
                    {'mt':'16515','size_group':[{'width':'1280','height':'720'}]}]"
        confdict = {
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1080\"},"
                "{\"key\":\"pic_height\", \"value\":\"1920\"}]}" % (mt_group)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_vivo_mt_support_v2", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_vivo_interface_upgrade", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_mt_trans_skip_shantou_shichang", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_appsid_get_image_type", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "vivo_image_type_list", "81,82,83,84,85,86,87")

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":111111, "winfo_id":111111, "idea_id":111111, 
                                "mt_id": 16525, "bid":100, "ad_type": 1001},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, 
                                "mt_id": 16518, "bid":100, "ad_type": 1001}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes_mt_transform_flag shantou shichang for adv[111111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        
        
