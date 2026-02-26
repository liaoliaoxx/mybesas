#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: yuyang37
@copyright: Baidu Inc
@date: 2021.08.05
"""

from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue, AssertFalse
from lib.feedasmodule.feedas_import import MtGroupSizeInfo
from lib.feedasmodule.feedas_import import BesTuImageTypeDict
from lib.feedasmodule.feedas_import import BesMtTransformTuBlackDict
from lib.feedasmodule.feedas_import import FeedAsXboxStubData
from lib.feedasmodule.feedas_import import BesPicImageTypeDict


class TestBesVivoInterfaceUpgrade(FeedAsCase):
    """test_bes_vivo_interface_upgrade"""
    OWNER = "yuyang37"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """set_up"""
        # create request dataframe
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

    def test_bes_mt_group_size_info_dict_for_mt_group_list(self):
        """
            test bes_mt_group_size_info_dict for mt_group_list.
            1.MT_GROUP and mt_group_size_info_dict has intersection, get first.
            2.MT_GROUP and mt_group_size_info_dict has intersection, get second.
            3.MT_GROUP and mt_group_size_info_dict hasn't intersection, get MT_GROUP first.
        """
        mt_group = "[{'mt':'16515','size_group':[{'width':'1140','height':'640'}, \
                        {'width':'960','height':'640'}]}, \
                    {'mt':'3177','size_group':[{'width':'960','height':'640'},\
                        {'width':'600','height':'500'}]}, \
                    {'mt':'3176','size_group':[{'width':'300','height':'200'},\
                        {'width':'200','height':'100'}]}]"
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

        bes_mt_group_size_info_dict = MtGroupSizeInfo()
        bes_mt_group_size_info_dict.append(**{"mt_id":"16515", "pic_info":"[\t1140\t640\t960\t640\t]"})
        bes_mt_group_size_info_dict.append(**{"mt_id":"3177", "pic_info":"[\t600\t300\t960\t640\t]"})
        bes_mt_group_size_info_dict.append(**{"mt_id":"3176", "pic_info":"[\t200\t150\t]"})
        self.t.feedas.setReloadFile(MtGroupSizeInfo, bes_mt_group_size_info_dict)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "parse mt mulit size info is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "found mt_id[16515] pic size info in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[16515], width[1140], height[640]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "found mt_id[3177] pic size info in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[3177], width[960], height[640]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "found mt_id[3176] pic size info in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[3176] size is not in config"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[3176], width[300], height[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_mt_group_list_for_image_type_list(self):
        """
            test_mt_group_list_for_image_type_list
            then, for each image_type in image_type_list, if image type in vivo_iamge_type_list, break
        """
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'330'}, \
                        {'width':'1280','height':'720'}, \
                        {'width':'600', 'height':'300'}]}, \
                    {'mt':'3177','size_group':[{'width':'240','height':'180'},\
                        {'width':'370','height':'245'}]}, \
                    {'mt':'3176','size_group':[{'width':'240','height':'180'},\
                        {'width':'370','height':'245'}]}]"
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

        bes_mt_group_size_info_dict = MtGroupSizeInfo()
        bes_mt_group_size_info_dict.append(**{"mt_id":"16515", "pic_info":"[\t640\t330\t1280\t720\t]"})
        bes_mt_group_size_info_dict.append(**{"mt_id":"3177", "pic_info":"[\t370\t245\t]"})
        bes_mt_group_size_info_dict.append(**{"mt_id":"3176", "pic_info":"[\t240\t180\t]"})
        self.t.feedas.setReloadFile(MtGroupSizeInfo, bes_mt_group_size_info_dict)

        bes_tu_image_type_dict = BesTuImageTypeDict() 
        bes_tu_image_type_dict.append(**{"tu":"1288_tu", "pic_width":"640", "pic_height":"330",
                "image_type_list":"[\t81\t]"})
        bes_tu_image_type_dict.append(**{"tu":"1288_tu", "pic_width":"370", "pic_height":"245",
                "image_type_list":"[\t85\t]"})
        bes_tu_image_type_dict.append(**{"tu":"1288_tu", "pic_width":"240", "pic_height":"180",
                "image_type_list":"[\t84\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_vivo_mt_support_v2", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_vivo_interface_upgrade", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "vivo_image_type_list", "81,82,83,84,85,86,87")

        self.t.feedas.restart()
        self.t.tester.sendReq() 

        exp_str = "parse mt mulit size info is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "found mt_id[16515] pic size info in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[16515], width[640], height[330]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "found mt_id[3177] pic size info in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[3177], width[370], height[245]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "found mt_id[3176] pic size info in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[3176], width[240], height[180]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "interface upgrade: pic_width:[640], pic_height:[330]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "pic_width[640], pic_height[330], image_type[81]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "interface upgrade: pic_width:[370], pic_height:[245]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "pic_width[370], pic_height[245], image_type[85]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "interface upgrade: pic_width:[240], pic_height:[180]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "pic_width[240], pic_height[180], image_type[84]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "interface upgrade: cur_image_type[81] hit vivo_image_type_list" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))