#!/usr/bin/env python
# -*- coding: utf-8 -*-

"""
@author: yuyang37
@copyright: Baidu Inc
@date: 2021.11.22
"""

from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue, AssertFalse
from lib.feedasmodule.feedas_import import BesTuImageTypeDict
from lib.feedasmodule.feedas_import import BesMtTransformTuBlackDict
from lib.feedasmodule.feedas_import import FeedAsXboxStubData
from lib.feedasmodule.feedas_import import BesPicImageTypeDict


class TestBesBannerTrans(FeedAsCase):
    """test_bes_banner_trans"""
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
            "src_id_0": 1251,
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
            "DYNC_bes_vivo_interface_upgrade":"1",
            "DYNC_bes_enable_banner_transform":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_mt_transform_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1251].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1251].product_type", 5)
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

    def test_bes_banner_transform(self):
        """test_bes_banner_transform"""
        bes_tu_image_type_dict = BesTuImageTypeDict() 
        bes_tu_image_type_dict.append(**{"tu":"2432547", "pic_width":"800", "pic_height":"120",
                "image_type_list":"[\t103\t]"})
        bes_tu_image_type_dict.append(**{"tu":"2432547", "pic_width":"1280", "pic_height":"720",
            "image_type_list":"[\t82\t]"})      
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)
        mt_group = "[{'mt':'16541','size_group':[{'width':'800','height':'120'}]},\
                     {'mt':'16543','size_group':[{'width':'800','height':'120'}]},\
                     {'mt':'16515','size_group':[{'width':'1280','height':'720'}]},\
                     {'mt':'16513','size_group':[{'width':'800','height':'120'}]}]"
        confdict = {
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1251\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"2432547\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1251_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"800\"},"
                "{\"key\":\"pic_height\", \"value\":\"120\"}]}" % (mt_group)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":111111, "winfo_id":111111, "idea_id":111111, "mt_id":16515, "bid":100, "ori_mt_id":16515,
                    "mt_json":"{ \
                    'title':'zhenaiwang title', \
                    'brand':'zhenaiwang brand', \
                    'desc':'zhenaiwang desc', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}] \
                    }",
                    "width":1280, "height":720},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":16513, "bid":100, "ori_mt_id":16513,
                    "mt_json":"{ \
                    'title':'zhenaiwang title', \
                    'brand':'zhenaiwang brand', \
                    'desc':'zhenaiwang desc', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}] \
                    }",
                    "width":1280, "height":720},
                {"user_id":333333, "winfo_id":333333, "idea_id":333333, "mt_id":16541, "bid":100, "ori_mt_id":16541,
                    "mt_json":"{ \
                    'brand':'zhenaiwang brand', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}] \
                    }",
                    "width":800, "height":120},
                {"user_id":444444, "winfo_id":444444, "idea_id":444444, "mt_id":16543, "bid":100, "ori_mt_id":16543,
                    "mt_json":"{ \
                    'brand':'zhenaiwang brand', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}], \
                    }",
                    "width":800, "height":120}]
        # update = [{"user_id":111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16515, "bid":100, "ori_mt_id":16515},
        #         {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":16513, "bid":100, "ori_mt_id":16513},
        #         {"user_id":333333, "winfo_id":333333, "idea_id":333333, "mt_id":16541, "bid":100, "ori_mt_id":16541},
        #         {"user_id":444444, "winfo_id":444444, "idea_id":444444, "mt_id":16543, "bid":100, "ori_mt_id":16543}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://open-screen-2.jpg"], "csid":["123"], "image_type":666,
                "mt_id":16543, "posterior_info":"800,120", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData2]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "pic_width[800], pic_height[120], image_type[103]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "pic_width[1280], pic_height[720], image_type[82]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: bes_banner_transform_identify_ziti insert[16515]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: set bes_mt_transform_tmp_type[6144]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: set bes_mt_transform_type[6144]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: bes_banner_transform emplace_back image_type[666]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "enable set_bes_mt_transform_status"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111111] bes_trans_skip_mt_witelist[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[222222] bes_trans_skip_mt_witelist[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "BesMtTransform xbox add_key[222222-666]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_element adv[222222] [0]th material val [http://open-screen-2.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[222222] add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "do_bes_mt_transform_func skip_splice_open_screen"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: success do_bes_mt_transform from [16513] to [16543] and type[24]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: adv[222222] pic_width[800], pic_height[120]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        


