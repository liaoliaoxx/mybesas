#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: chendongdong02
@copyright: Baidu Inc
@date: 2020.03.05
"""

from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue, AssertFalse
from lib.feedasmodule.feedas_import import BesTuMtInfoDict
from lib.feedasmodule.feedas_import import BesTuImageTypeDict
from lib.feedasmodule.feedas_import import BesMtTransformTuBlackDict
from lib.feedasmodule.feedas_import import FeedAsXboxStubData

class TestBesSpliceOpenScreen(FeedAsCase):
    """
    bes splice open screen
    """
    OWNER = "chendongdong02"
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
            "DYNC_prog_super_framework":"1",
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

    def test_bes_splice_open_screen_1(self):
        """16540 & 16542 not in mt_whitelist"""
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]},\
            {'mt':'3176','size_group':[{'width':'640','height':'320'}]},\
            {'mt':'3177','size_group':[{'width':'640','height':'320'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"1280\"},"
            "{\"key\":\"pic_height\", \"value\":\"720\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "before bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set bes_mt_transform_tmp_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "default vaule for bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "common_info as_general_trans_info set bes_mt_transform_type:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_splice_open_screen_2(self):
        """ test black list"""
        mt_group = "[{'mt':'16540','size_group':[{'width':'640','height':'960'}]},\
                        {'mt':'16542','size_group':[{'width':'640','height':'960'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"1280\"},"
            "{\"key\":\"pic_height\", \"value\":\"720\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        bes_mt_transform_tu_black_dict = BesMtTransformTuBlackDict()
        bes_mt_transform_tu_black_dict.append(**{"cmatch":700, "tu":"1288_tu", "black_type":"[\t20\t]"})
        self.t.feedas.setReloadFile(BesMtTransformTuBlackDict, bes_mt_transform_tu_black_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "cmatch[700], tu[1288_tu], black_type[20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set bes_mt_transform_tmp_type[768]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "default vaule for bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_need[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_bes_splice_open_screen_3(self):
        """16540 16540 in whitelist filter adv[1] adv[4]"""

        confdict = {
            "DYNC_enable_program_transform":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        mt_group = "[{'mt':'16540','size_group':[{'width':'640','height':'960'}]},\
            {'mt':'16542','size_group':[{'width':'640','height':'960'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"1280\"},"
            "{\"key\":\"pic_height\", \"value\":\"720\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id":1, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}",
                "general_trans_info":{"compose_id":123, "title_element_id":456, "media_element_id":789,
                    "program_strategy":111, "is_prog_adv":True}},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16512, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 16512, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', 'url_type':'2', 'app_url':'http://www.app.com/1',\
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16513, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':1140, 'height':640, \
                "mt_id": 16513, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', 'url_type':'2', 'app_url':'http://www.app.com/1', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        xboxData1 = {
            "status":"1",
            "result_status":"1",
            "result":{"url":["http://open-screen-1.jpg"],
                "csid":["123"], "image_type":14,
                "mt_id":16540, "posterior_info":"640,960", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://open-screen-download-1.jpg"], "csid":["123"], "image_type":14,
                "mt_id":16542, "posterior_info":"640,960", "ext_info":"0"}
        }
        xboxData3 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://open-screen-2.jpg"], "csid":["123"], "image_type":14,
                "mt_id":16540, "posterior_info":"640,960", "ext_info":"0"}
        }
        xboxData4 = {
            "status":"1",
            "result_status":"1",
            "result":{"url":["http://open-screen-download-2.jpg"], "csid":["123"], "image_type":14,
                "mt_id":16542, "posterior_info":"640,960", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2, xboxData3, xboxData4]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "before bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set bes_mt_transform_tmp_type[768]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set bes_mt_transform_type[768]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_need[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "new type interface common_info as_general_trans_info set bes_mt_transform_type:[768]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[1], reason[159]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[3], reason[159]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before replace: the image url[http://image6.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after replace: the image url[http://open-screen-download-1.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [16512] to [16542] and type[20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] pic_width[640], pic_height[960]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after replace: the image url[http://open-screen-2.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ideaid_id[3], ori_mt_id[16515], transfered to new mt_id[16540]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [16515] to [16540] and type[20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] pic_width[640], pic_height[960]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set width, height by [640][960]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"item":[{"height":960,"url":"http:\/\/open-screen-2.jpg","width":640}]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"item":[{"height":960,"url":"http:\/\/open-screen-download-1.jpg","width":640}]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = 'idea_id[1] is_prog_adv[1] can transform'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_splice_open_screen_4(self):
        """16540 in whitelist"""
        confdict = {
            "DYNC_enable_src_program_transform":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        mt_group = "[{'mt':'16540','size_group':[{'width':'640','height':'960'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"1280\"},"
            "{\"key\":\"pic_height\", \"value\":\"720\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id":1, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':1140, 'height':640, \
                "mt_id": 16515, "ad_lib_src": 4, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}",
                "general_trans_info":{"compose_id":123, "title_element_id":456, "media_element_id":789,
                    "program_strategy":111, "is_prog_adv":True}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        xboxData1 = {
            "status":"1",
            "result_status":"1",
            "result":{"url":["http://open-screen-1.jpg"],
                "csid":["123"], "image_type":14,
                "mt_id":16540, "posterior_info":"640,960", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://open-screen-2.jpg"], "csid":["123"], "image_type":14,
                "mt_id":16540, "posterior_info":"640,960", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "set bes_mt_transform_tmp_type[256]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set bes_mt_transform_type[256]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_need[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[1], reason[159]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before replace: the image url[http://image6.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after replace: the image url[http://open-screen-2.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ideaid_id[3], ori_mt_id[16515], transfered to new mt_id[16540]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [16515] to [16540] and type[20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] pic_width[640], pic_height[960]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set width, height by [640][960]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"item":[{"height":960,"url":"http:\/\/open-screen-2.jpg","width":640}]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = 'idea_id[3] ftype[4] can transform'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def test_bes_splice_open_screen_5(self):
        """16540 in whitelist"""
        mt_group = "[{'mt':'16540','size_group':[{'width':'1080','height':'1920'}]},\
                     {'mt':'16515','size_group':[{'width':'1080','height':'1920'}]},\
                     {'mt':'3177','size_group':[{'width':'1080','height':'1920'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"1080\"},"
            "{\"key\":\"pic_height\", \"value\":\"1920\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        bes_tu_image_type_dict = BesTuImageTypeDict()
        bes_tu_image_type_dict.append(**{"tu":"*", "pic_width":"1080", "pic_height":"1920",
                                        "image_type_list":"[\t15\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id":1, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16540, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':1140, 'height':640, \
                "mt_id": 16540, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        xboxData1 = {
            "status":"1",
            "result_status":"1",
            "result":{"url":["http://open-screen-1.jpg"],
                "csid":["123"], "image_type":15,
                "mt_id":16540, "posterior_info":"640,960", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://open-screen-2.jpg"], "csid":["123"], "image_type":15,
                "mt_id":16540, "posterior_info":"640,960", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "set bes_mt_transform_tmp_type[256]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set bes_mt_transform_type[256]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pic_width[1080], pic_height[1920], image_type[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "skip mt whitelist for adv[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[1], reason[159]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ideaid_id[3], ori_mt_id[16515], transfered to new mt_id[16540]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [16515] to [16540] and type[20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] pic_width[640], pic_height[960]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set width, height by [640][960]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"item":[{"height":960,"url":"http:\/\/open-screen-2.jpg","width":640}]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def test_click_area1(self):
        """
        test_click_area1
        """
        confdict = {
            "DYNC_enable_bes_splice_multi_image_type":"1",
            "DYNC_add_adx_trans":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        mt_group = "[{'mt':'16540','size_group':[{'width':'1080','height':'1920'}]},\
                     {'mt':'16542','size_group':[{'width':'1080','height':'1920'}]},\
                     {'mt':'16515','size_group':[{'width':'1080','height':'1920'}]},\
                     {'mt':'3177','size_group':[{'width':'1080','height':'1920'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"1080\"},"
            "{\"key\":\"pic_height\", \"value\":\"1920\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "adx_req_trans":"{\"id\":\"123\", \"adslot\":[{\"click_area\":0}]}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        bes_tu_image_type_dict = BesTuImageTypeDict()
        bes_tu_image_type_dict.append(**{"tu":"vivo", "pic_width":"1080", "pic_height":"1920",
                                        "image_type_list":"[\t15\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'cmatch[700] tu[1288_tu] click_area[0] set image_type with button'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'set bes_mt_transform_type[768]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_click_area2(self):
        """
        test_click_area2
        """
        confdict = {
            "DYNC_enable_bes_splice_multi_image_type":"1",
            "DYNC_add_adx_trans":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        bes_tu_image_type_dict = BesTuImageTypeDict()
        bes_tu_image_type_dict.append(**{"tu":"vivo", "pic_width":"0", "pic_height":"0",
                                        "image_type_list":"[\t81\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)

        # click_area=1
        mt_group = "[{'mt':'16540','size_group':[{'width':'1080','height':'1920'}]},\
                     {'mt':'16542','size_group':[{'width':'1080','height':'1920'}]},\
                     {'mt':'16515','size_group':[{'width':'1080','height':'1920'}]},\
                     {'mt':'3177','size_group':[{'width':'1080','height':'1920'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"1080\"},"
            "{\"key\":\"pic_height\", \"value\":\"1920\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "adx_req_trans":"{\"id\":\"123\", \"adslot\":[{\"click_area\":1}]}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'cmatch[700] tu[1288_tu] click_area[1] set image_type without button'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'set bes_mt_transform_type[768]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_click_area3(self):
        """
        test_click_area3
        """
        confdict = {
            "DYNC_enable_bes_splice_multi_image_type":"1",
            "DYNC_add_adx_trans":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        bes_tu_image_type_dict = BesTuImageTypeDict()
        bes_tu_image_type_dict.append(**{"tu":"vivo", "pic_width":"0", "pic_height":"0",
                                        "image_type_list":"[\t81\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)

        # click_area=2
        mt_group = "[{'mt':'16540','size_group':[{'width':'1080','height':'1920'}]},\
                     {'mt':'16542','size_group':[{'width':'1080','height':'1920'}]},\
                     {'mt':'16515','size_group':[{'width':'1080','height':'1920'}]},\
                     {'mt':'3177','size_group':[{'width':'1080','height':'1920'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"1080\"},"
            "{\"key\":\"pic_height\", \"value\":\"1920\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "adx_req_trans":"{\"id\":\"123\", \"adslot\":[{\"click_area\":2}]}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'cmatch[700] tu[1288_tu] click_area[2] set image_type without button'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'set bes_mt_transform_type[768]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
