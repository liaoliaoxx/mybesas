#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: mengxianggen
@copyright: Baidu Inc
@date: 2021.02.08
"""
from lib.feedasmodule.feedas_import import *

class TestBesOpenScreenAdapt(FeedAsCase):
    """
    test_bes_open_screen_adapt
    """
    OWNER = "mengxianggen"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """
        setUp
        """
        # switches
        confdict = {
            "DYNC_mt_mulit_size_info":"1",
            "DYNC_add_mt_whitelist_new":"1",
            "DYNC_enable_bes_adjust_mt_info":"1",
            "DYNC_style_plugin_manager_upgrade":"1",
            "DYNC_get_pic_size_from_feedbs_res":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        # plugin
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 61)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[1].stra_desc[name=data_prepare]"
            ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1293)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1293].gid", 61)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1293].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=61].stra_desc[name=truncate]"
            ".plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1293].exper[exper_id=0].truncate_num", 7)

    def testBesOpenScreenCutRealtime(self):
        """
        testBesOpenScreenCutRealtime
        """
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":111111, "winfo_id":111111, "idea_id":111111, "mt_id":16540, "bid":100,
                    "mt_json":"{ \
                    'title':'珍爱网#{年龄}婚恋婚介#{地域}交友征#{时间}婚服务', \
                    'brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}] \
                    }",
                    "width":1080, "height":1920},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":16542, "bid":100,
                    "mt_json":"{ \
                    'title':'珍爱网#{年龄}婚恋婚介#{地域}交友征#{时间}婚服务', \
                    'brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}] \
                    }",
                    "width":1080, "height":1920}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # req
        confdict = {
            "search_id": 1234567,
            "src_num": 1,
            "src_id_0": 1293,
            "req_num_0": 6,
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
                "{\"key\":\"tu\",\"value\":\"1293_tu\"},"
                "{\"key\":\"mt_group\",\"value\":\"["
                        "{'mt':'16540','size_group':[{'height':'1800','width':'1080'}]},"
                        "{'mt':'16542','size_group':[{'height':'800','width':'640'}]}"
                "]\"}"
            "]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()
    
    def testBesOpenScreenSizeAdaptV2_1(self):
        """
        test xbox
        """
        # switches
        confdict = {
            "DYNC_mt_mulit_size_info":"1",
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
            "DYNC_get_pic_size_from_feedbs_res":"1",
            "DYNC_bes_open_screen_size_adapt_v2":"1",
            "DYNC_bes_open_screen_size_adapt_v2_fix":"1",
            "DYNC_bes_open_screen_size_adapt_v2_srcids":"1",
            "DYNC_prog_super_framework":"1",
            "DYNC_support_prog_open":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # conf
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_mt_transform_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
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

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":111111, "winfo_id":111111, "idea_id":111111, "com_idea_id":0, "mt_id":16540, "bid":100,
                    "mt_json":"{ \
                    'title':'珍爱网#{年龄}婚恋婚介#{地域}交友征#{时间}婚服务', \
                    'brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}] \
                    }",
                    "width":1080, "height":1920},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "com_idea_id":233333, "mt_id":16542, "bid":100,
                    "mt_json":"{ \
                    'title':'珍爱网#{年龄}婚恋婚介#{地域}交友征#{时间}婚服务', \
                    'brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'app_url': 'http://www.baidu.com', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}], \
                    'url_type': 3 \
                    }",
                    "width":1080, "height":1920,
                    "general_trans_info":{"compose_id":123, "title_element_id":456, "media_element_id":789,
                    "program_strategy":111, "is_prog_adv":True}},
                {"user_id":333333, "winfo_id":333333, "idea_id":333333, "mt_id":16515, "bid":100,
                    "mt_json":"{ \
                    'title':'珍爱网#{年龄}婚恋婚介#{地域}交友征#{时间}婚服务', \
                    'brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}] \
                    }",
                    "width":1140, "height":640},
                {"user_id":444444, "winfo_id":444444, "idea_id":444444, "mt_id":16513, "bid":100,
                    "mt_json":"{ \
                    'title':'珍爱网#{年龄}婚恋婚介#{地域}交友征#{时间}婚服务', \
                    'brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'app_url': 'http://www.baidu.com', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}], \
                    'url_type': 3 \
                    }",
                    "width":1140, "height":640}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # xbox
        xboxData1 = {
            "status":"1",
            "result_status":"1",
            "result":{"url":["http://open-screen-1.jpg"],
                "csid":["0,0"], "image_type":0,
                "mt_id":16540, "posterior_info":"1800,1080", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://open-screen-2.jpg"],
                "csid":["0,0"], "image_type":0,
                "mt_id":16542, "posterior_info":"800,640", "ext_info":"0"}
        }
        xboxData3 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://open-screen-3.jpg"],
                "csid":["0,0"], "image_type":14,
                "mt_id":16540, "posterior_info":"1800,1080", "ext_info":"0"}
        }
        xboxData4 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://open-screen-4.jpg"],
                "csid":["0,0"], "image_type":14,
                "mt_id":16542, "posterior_info":"800,640", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2, xboxData3, xboxData4]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        # bes_tu_aspect_ratio_dict
        bes_tu_aspect_ratio_dict = BesTuAspectRatioDict()
        bes_tu_aspect_ratio_dict.append(**{"src_id": "1288", "tu": "*",
            "size_id_info": "[\t440\t510\t1\t510\t570\t2\t570\t700\t3\t700\t900\t4\t]"})
        self.t.feedas.setReloadFile(BesTuAspectRatioDict, bes_tu_aspect_ratio_dict)

        # req
        confdict = {
            "search_id": 1234567,
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 6,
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
                "{\"key\":\"tu\",\"value\":\"1293_tu\"},"
                "{\"key\":\"mt_group\",\"value\":\"["
                        "{'mt':'16540','size_group':[{'height':'1800','width':'1080'}]},"
                        "{'mt':'16542','size_group':[{'height':'800','width':'640'}]},"
                        "{'mt':'16515','size_group':[{'height':'1140','width':'640'}]}"
                "]\"}"
            "]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "src_id[1288] hit size_id dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "src_id[1288] tu[1293_tu] get mt[16540] size_id[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "src_id[1288] tu[1293_tu] get mt[16542] size_id[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fix adv[111111] mt_id[16540] size_id[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111111] mt_id[16540] size_id[3] pic_transform_with_xbox[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[222222] mt_id[16542] size_id[4] pic_transform_with_xbox[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "xbox add_key[111111-3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "xbox add_key[233333-4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "xbox add_key[333333-14-3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "xbox add_key[444444-14-4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111111] mt_id[16540] add material for size adapt"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[222222] mt_id[16542] add material for size adapt"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[222222] add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333333] add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[444444] add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111111] mt_id[16540] bes_mt_transform_candidate_size[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111111] mt_id[16540] do_bes_mt_transform failed, bes_open_screen_cut_realtime"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_open_screen_size_adapt_v2_srcids", "1293")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "srcid[1288] skip_splice_open_screen"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        confdict = {
            "DYNC_fix_open_screen_mt_size":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        # req
        confdict = {
            "search_id": 1234567,
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 6,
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
                "{\"key\":\"tu\",\"value\":\"1293_tu\"},"
                "{\"key\":\"pic_width\",\"value\":\"380\"},"
                "{\"key\":\"pic_height\", \"value\":\"800\"},"
                "{\"key\":\"mt_group\",\"value\":\"["
                        "{'mt':'16540','size_group':[{'height':'1800','width':'1080'}]},"
                        "{'mt':'16542','size_group':[{'height':'800','width':'640'}]},"
                        "{'mt':'16515','size_group':[{'height':'1140','width':'640'}]}"
                "]\"}"
            "]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "src_id[1288] tu[1293_tu] get adapt_size req_width[380] req_height[800]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testPaOpenScreenAdapt(self):
        """
        testPaOpenScreenAdapt
        """
        # switches
        confdict = {
            "DYNC_mt_mulit_size_info":"1",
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
            "DYNC_get_pic_size_from_feedbs_res":"1",
            "DYNC_bes_open_screen_size_adapt_v2":"1",
            "DYNC_enable_pa_skip_open_screen_cut":"1",
            "DYNC_enable_pa_open_screen_cut_by_adtype":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # conf
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_mt_transform_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "pa_open_screen_cut_ad_type", "1000")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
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

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":111111, "winfo_id":111111, "idea_id":111111, "mt_id":16540, "bid":100, "ad_type":1000,
                    "mt_json":"{ \
                    'title':'珍爱网#{年龄}婚恋婚介#{地域}交友征#{时间}婚服务', \
                    'brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}] \
                    }",
                    "width":1080, "height":1920},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":16542, "bid":100, "ad_type":1001,
                    "mt_json":"{ \
                    'title':'珍爱网#{年龄}婚恋婚介#{地域}交友征#{时间}婚服务', \
                    'brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'app_url': 'http://www.baidu.com', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}], \
                    'url_type': 3 \
                    }",
                    "width":1080, "height":1920}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # xbox
        xboxData1 = {
            "status":"1",
            "result_status":"1",
            "result":{"url":["http://open-screen-1.jpg"],
                "csid":["0,0"], "image_type":0,
                "mt_id":16540, "posterior_info":"1800,1080", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"1",
            "result_status":"0",
            "result":{"url":["http://open-screen-2.jpg"],
                "csid":["0,0"], "image_type":0,
                "mt_id":16542, "posterior_info":"800,640", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        # bes_tu_aspect_ratio_dict
        bes_tu_aspect_ratio_dict = BesTuAspectRatioDict()
        bes_tu_aspect_ratio_dict.append(**{"src_id": "1288", "tu": "*",
            "size_id_info": "[\t440\t510\t1\t510\t570\t2\t570\t700\t3\t700\t900\t4\t]"})
        self.t.feedas.setReloadFile(BesTuAspectRatioDict, bes_tu_aspect_ratio_dict)

        # req
        confdict = {
            "search_id": 1234567,
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 6,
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
                "{\"key\":\"tu\",\"value\":\"1293_tu\"},"
                "{\"key\":\"mt_group\",\"value\":\"["
                        "{'mt':'16540','size_group':[{'height':'1800','width':'1080'}]},"
                        "{'mt':'16542','size_group':[{'height':'800','width':'640'}]},"
                        "{'mt':'16515','size_group':[{'height':'1140','width':'640'}]}"
                "]\"}"
            "]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[111111] ad_type[1000] enable pa open screen cut"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesOpenScreenTpl(self):
        """
        testBesOpenScreenTpl
        """
        # switches
        confdict = {
            "DYNC_mt_mulit_size_info":"1",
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
            "DYNC_get_pic_size_from_feedbs_res":"1",
            "DYNC_bes_open_screen_size_adapt_v2":"1",
            "DYNC_bes_open_screen_size_adapt_v2_fix":"1",
            "DYNC_bes_open_screen_size_adapt_v2_srcids":"1",
            "DYNC_open_screen_add_old_tpl":"1",
            "DYNC_set_trans_tpl_by_pv":"1",
            "DYNC_set_trans_tpl_by_ad":"1",
            "DYNC_open_screen_use_trans_tpl":"1",
            "DYNC_prog_super_framework":"1",
            "DYNC_enable_program_transform":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # conf
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_mt_transform_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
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
                        "plugin_desc[plugin_name=interact_with_xbox].plugin_params.transform_use_com_idea_id", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=bes_mt_transform_prepare].alive", "1")
        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=labels]."\
                "style_plugin_desc[plugin_name=add_trans_tpl].alive", "1")
        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=labels]."\
                "style_plugin_desc[plugin_name=add_trans_tpl].src_white_list", "1288")


        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":111111, "winfo_id":111111, "idea_id":111111, "mt_id":16540, "bid":100,
                    "mt_json":"{ \
                    'title':'珍爱网#{年龄}婚恋婚介#{地域}交友征#{时间}婚服务', \
                    'brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}] \
                    }",
                    "width":1080, "height":1920},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":16542, "bid":100,
                    "mt_json":"{ \
                    'title':'珍爱网#{年龄}婚恋婚介#{地域}交友征#{时间}婚服务', \
                    'brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'app_url': 'http://www.baidu.com', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}], \
                    'url_type': 3 \
                    }",
                    "width":1080, "height":1920},
                {"user_id":333333, "winfo_id":333333, "idea_id":333333, "mt_id":16515, "bid":100, 
                    "mt_json":"{ \
                    'title':'珍爱网#{年龄}婚恋婚介#{地域}交友征#{时间}婚服务', \
                    'brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}] \
                    }",
                    "width":1140, "height":640},
                {"user_id":444444, "winfo_id":444444, "idea_id":444444, "mt_id":16513, "bid":100, "com_idea_id": 4444444444,
                    "mt_json":"{ \
                    'title':'珍爱网#{年龄}婚恋婚介#{地域}交友征#{时间}婚服务', \
                    'brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'app_url': 'http://www.baidu.com', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61fcf734eda793db2d45b341a71552f5.jpg'}], \
                    'url_type': 3 \
                    }",
                    "width":1140, "height":640, "general_trans_info":{"is_prog_adv":True}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # bes_tu_aspect_ratio_dict
        bes_tu_aspect_ratio_dict = BesTuAspectRatioDict()
        bes_tu_aspect_ratio_dict.append(**{"src_id": "1288", "tu": "*",
            "size_id_info": "[\t440\t510\t1\t510\t570\t2\t570\t700\t3\t700\t900\t4\t]"})
        self.t.feedas.setReloadFile(BesTuAspectRatioDict, bes_tu_aspect_ratio_dict)

        # req
        confdict = {
            "search_id": 1234567,
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 6,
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
                "{\"key\":\"tu\",\"value\":\"1293_tu\"},"
                "{\"key\":\"mt_group\",\"value\":\"["
                        "{'mt':'16540','size_group':[{'height':'1800','width':'1080'}]},"
                        "{'mt':'16542','size_group':[{'height':'800','width':'640'}]},"
                        "{'mt':'16515','size_group':[{'height':'1140','width':'640'}]}"
                "]\"}"
            "]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "open_screen_add_old_tpl"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "idea_id[333333] use trans_tpl"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "xbox_key_ad_id use com_idea_id"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[444444] xbox_key_ad_id use com_idea_id[4444444444]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "json add trans_tpl"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
