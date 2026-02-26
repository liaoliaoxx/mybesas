#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: yuyang37
@copyright: Baidu Inc
@date: 2021.07.29
"""

from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue, AssertFalse
from lib.feedasmodule.feedas_import import BesTuImageTypeDict
from lib.feedasmodule.feedas_import import BesMtTransformTuBlackDict
from lib.feedasmodule.feedas_import import FeedAsXboxStubData
from lib.feedasmodule.feedas_import import BesPicImageTypeDict


class TestBesVivoTransImageType(FeedAsCase):
    """test_bes_vivo_trans_image_type"""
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

    def test_bes_tu_transform_dicts_for_image_type(self):
        """test_bes_tu_transform_dicts_for_image_type"""
        bes_tu_image_type_dict = BesTuImageTypeDict()                
        bes_tu_image_type_dict.append(**{"tu":"1288_tu", "pic_width":"640", "pic_height":"330",
                "image_type_list":"[\t81\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict) 
        confdict = {
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"640\"},"
                "{\"key\":\"pic_height\", \"value\":\"330\"}]}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "pic_width[640], pic_height[330], image_type[81]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
       
    def test_bes_mt_transform_type_for_vivo(self):
        """test_bes_mt_transform_type_for_vivo, if tu, width, height hit dict, run vivo transform"""
        bes_tu_image_type_dict = BesTuImageTypeDict() 
        bes_tu_image_type_dict.append(**{"tu":"1288_tu", "pic_width":"1280", "pic_height":"720",
                "image_type_list":"[\t82\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)  
        confdict = {
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                    "{\"key\":\"fenrun_1288\", \"value_list\":["
                        "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                        "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                    "{\"key\":\"pic_width\",\"value\":\"1280\"},"
                    "{\"key\":\"pic_height\", \"value\":\"720\"}]}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_vivo_mt_support_v2", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "vivo_image_type_list", "81,82,83,84,85,86,87")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "pic_width[1280], pic_height[720], image_type[82]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "before bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu/width/height hit iamge_type_dict, skip_splice_open_screen transform ture(default false)"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur_image_type[82] hit vivo_image_type_list"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans_for_vivo for bes_mt_transform_type[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_mt_transform_type_for_open_screen(self):
        """test_bes_mt_transform_type_for_open_screen, if *, width, height hit dict, run open screen transform"""
        bes_tu_image_type_dict = BesTuImageTypeDict() 
        bes_tu_image_type_dict.append(**{"tu":"1293_tu", "pic_width":"1080", "pic_height":"1920",
                "image_type_list":"[\t86\t]"})
        bes_tu_image_type_dict.append(**{"tu":"*", "pic_width":"1080", "pic_height":"1920",
                "image_type_list":"[\t15\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)

        mt_group = "[{'mt':'16540','size_group':[{'width':'1080','height':'1920'}]},\
                    {'mt':'16542','size_group':[{'width':'1080','height':'1920'}]}]"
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
        self.t.feedas.ModifyConfByCfmod("global_params", "vivo_image_type_list", "81,82,83,84,85,86,87")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "pic_width[1080], pic_height[1920], image_type[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "before bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set bes_mt_transform_tmp_type[768]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set bes_mt_transform_type[768]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_vivo_transform_hit_xbox_key(self):
        """test_vivo_transform_hit_xbox_key, use new add image_type and idea_id seek xbox"""
        bes_tu_image_type_dict = BesTuImageTypeDict() 
        bes_tu_image_type_dict.append(**{"tu":"1288_tu", "pic_width":"1080", "pic_height":"1920",
                "image_type_list":"[\t86\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)
        mt_group = "[{'mt':'16540','size_group':[{'width':'1080','height':'1920'}]},\
                     {'mt':'16542','size_group':[{'width':'1080','height':'1920'}]}]"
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

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16540, "bid":100},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":16542, "bid":100}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        xboxData1 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://open-screen-11.jpg", "http://open-screen-22.jpg"],
                "csid":["123"], "image_type":86,
                "mt_id":16540, "posterior_info":"1080,1920", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://open-screen-2.jpg"], "csid":["123"], "image_type":86,
                "mt_id":16542, "posterior_info":"640,960", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.setGflag("bda_test")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_rand_pic_exp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_vivo_mt_support_v2", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "vivo_image_type_list", "81,82,83,84,85,86,87")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "pic_width[1080], pic_height[1920], image_type[86]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "before bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu/width/height hit iamge_type_dict, skip_splice_open_screen transform ture(default false)"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur_image_type[86] hit vivo_image_type_list"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans_for_vivo for bes_mt_transform_type[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "new type interface common_info as_general_trans_info set bes_mt_transform_type:[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "BesMtTransform xbox add_key[111111-86]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "BesMtTransform xbox add_key[222222-86]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_element adv[111111] [0]th material val [http://open-screen-11.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_element adv[222222] [0]th material val [http://open-screen-2.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111111] bes_mt_transform_for_vivo add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[222222] bes_mt_transform_for_vivo add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_skip_style_process(self):
        """test_skip_style_process"""
        bes_tu_image_type_dict = BesTuImageTypeDict() 
        bes_tu_image_type_dict.append(**{"tu":"1288_tu", "pic_width":"640", "pic_height":"960",
                "image_type_list":"[\t87\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)
        mt_group = "[{'mt':'16540','size_group':[{'width':'1080','height':'1920'}]},\
                    {'mt':'16542','size_group':[{'width':'1080','height':'1920'}]}]"
        confdict = {
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"640\"},"
                "{\"key\":\"pic_height\", \"value\":\"960\"}]}" % (mt_group)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16540, "bid":100, "ori_mt_id":16540},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":16542, "bid":100, "ori_mt_id":16542}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        xboxData1 = {
            "status":"1",
            "result_status":"1",
            "result":{"url":["http://open-screen-11.jpg", "http://open-screen-22.jpg"],
                "csid":["123"], "image_type":87,
                "mt_id":16540, "posterior_info":"1080,1920", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://open-screen-2.jpg"], "csid":["123"], "image_type":87,
                "mt_id":16542, "posterior_info":"640,960", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.setGflag("bda_test")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_rand_pic_exp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_vivo_mt_support_v2", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "vivo_image_type_list", "81,82,83,84,85,86,87")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "pic_width[640], pic_height[960], image_type[87]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "before bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu/width/height hit iamge_type_dict, skip_splice_open_screen transform ture(default false)"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur_image_type[87] hit vivo_image_type_list"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans_for_vivo for bes_mt_transform_type[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "new type interface common_info as_general_trans_info set bes_mt_transform_type:[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "BesMtTransform xbox add_key[111111-87]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "BesMtTransform xbox add_key[222222-87]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_element adv[222222] [0]th material val [http://open-screen-2.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[222222] bes_mt_transform_for_vivo add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[111111], reason[159]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "do_bes_mt_transform_func skip_splice_open_screen"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [16542] to [16542] and type[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "pic_width[640], pic_height[960]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  

    def test_vivo_transform_program_idea_hit_xbox_key(self):
        """test_vivo_transform_program_idea_hit_xbox_key, use new add image_type and idea_id seek xbox"""
        bes_tu_image_type_dict = BesTuImageTypeDict() 
        bes_tu_image_type_dict.append(**{"tu":"1288_tu", "pic_width":"0", "pic_height":"0",
                "image_type_list":"[\t82\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)
        mt_group = "[{'mt':'16515','size_group':[{'width':'1280','height':'720'}]},\
                     {'mt':'16513','size_group':[{'width':'1280','height':'720'}]},\
                     {'mt':'18888','size_group':[{'width':'0','height':'0'}]},\
                     {'mt':'19888','size_group':[{'width':'0','height':'0'}]}]"
        confdict = {
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"0\"},"
                "{\"key\":\"pic_height\", \"value\":\"0\"}]}" % (mt_group)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":111111, "winfo_id":111111, "idea_id":111111, "mt_id": 18888, "bid":100},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":19888, "bid":100}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        xboxData1 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://open-screen-11.jpg", "http://open-screen-22.jpg"],
                "csid":["123"], "image_type":82,
                "mt_id":16515, "posterior_info":"1280,720", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://open-screen-2.jpg"], "csid":["123"], "image_type":82,
                "mt_id":16513, "posterior_info":"1280,720", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.setGflag("bda_test")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_rand_pic_exp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_vivo_mt_support_v2", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_enable_vivo_transform_program_idea", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_prog_super_framework", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_program_idea", "1")
        self.t.feedas.setGflag("program_idea")
        self.t.feedas.ModifyConfByCfmod("global_params", "vivo_image_type_list", "81,82,83,84,85,86,87")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "pic_width[0], pic_height[0], image_type[82]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "before bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu/width/height hit iamge_type_dict, skip_splice_open_screen transform ture(default false)"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur_image_type[82] hit vivo_image_type_list"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans_for_vivo for bes_mt_transform_type[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "new type interface common_info as_general_trans_info set bes_mt_transform_type:[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "enable set_bes_mt_transform_status"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111111] bes_trans_skip_mt_witelist[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: data prepare set flag[1] for transform type[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "BesMtTransform xbox add_key[111111-82]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "BesMtTransform xbox add_key[222222-82]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_element adv[111111] [0]th material val [http://open-screen-11.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_element adv[222222] [0]th material val [http://open-screen-2.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111111] bes_mt_transform_for_vivo add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[222222] bes_mt_transform_for_vivo add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))