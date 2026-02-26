#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: chendongdong02
@copyright: Baidu Inc
@date: 2019.08.13
"""

from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue, AssertFalse
from lib.feedasmodule.feedas_import import BesPicImageTypeDict
from lib.feedasmodule.feedas_import import BesTuImageTypeDict
from lib.feedasmodule.feedas_import import BesMtTransformTuBlackDict
from lib.feedasmodule.feedas_import import FeedAsXboxStubData

class TestBesMtTransformType(FeedAsCase):
    """
    bes vivo mt support
    """
    OWNER = "chendongdong02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common configuration can be written here"""

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3177\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # switches
        confdict = {
            "DYNC_component_mt":"1",
            "DYNC_bes_mt_transform_xbox":"1",
            "DYNC_magic_is_open":"1",
            "DYNC_pic3_transform_part_flow":"1",
            "DYNC_bes_mt_transform_type_flag":"1",
            "DYNC_bes_mt_transform_xbox_fix":"1",
            "DYNC_bes_vivo_mt_support":"1",
            "DYNC_bes_mt_trans_update":"1",
            "DYNC_bes_pic_size_fix":"1",
            "DYNC_get_pic_size_from_feedbs_res":"1",
            "DYNC_simulation_sample_by_appsid_tu":"1",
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
                "plugin_desc[plugin_name=default_show_control].alive",1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=bes_mt_transform_prepare].alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=filter]."
                        "plugin_desc[plugin_name=bes_mt_transform_filter].alive", "1")
        bes_tu_image_type_dict = BesTuImageTypeDict()
        bes_tu_image_type_dict.append(**{"tu":"1288_tu", "pic_width":"240", "pic_height":"180",
                "image_type_list":"[\t8\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)
   
    def test_bes_mt_trans_for_vivo_black_type(self):
        """ test black list"""

        bes_mt_transform_tu_black_dict = BesMtTransformTuBlackDict()
        bes_mt_transform_tu_black_dict.append(**{"cmatch":700, "tu":"1288_tu", "black_type":"[\t15\t]"})
        self.t.feedas.setReloadFile(BesMtTransformTuBlackDict, bes_mt_transform_tu_black_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "pic_width[240], pic_height[180], image_type[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cmatch[700], tu[1288_tu], black_type[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "default vaule for bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_need[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simulation_sample_ratio from SimulationSampleByAppsidTu is [0.500000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_mt_trans_for_vivo_size(self):
        """Test mt 16151 3177 3176 for vivo size"""
       
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'width':370, 'height':245, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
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
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://pic3-1.jpg", "http://pic3-2.jpg", "http://pic3-3.jpg"],
                "csid":["123"], "image_type":8,
                "mt_id":3176, "posterior_info":"240,180", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://small.jpg"], "csid":["123"], "image_type":8,
                "mt_id":3177, "posterior_info":"240,180", "ext_info":"0"}
        }
        xboxData3 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://big.jpg"], "csid":["123"], "image_type":8,
                "mt_id":16515, "posterior_info":"640,330", "ext_info":"0"}
        }

        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2, xboxData3]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "pic_width[240], pic_height[180], image_type[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans_for_vivo for bes_mt_transform_type[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_need[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "common_info as_general_trans_info set bes_mt_transform_type:[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_element adv[1] [0]th material val [http://pic3-1.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_element adv[2] [0]th material val [http://small.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_element adv[3] [0]th material val [http://big.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1] bes_mt_transform_for_vivo add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] bes_mt_transform_for_vivo add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] bes_mt_transform_for_vivo add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before replace: the image url[http://image4.jpghttp://image5.jpghttp://image6.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ideaid_id[1], ori_mt_id[3176], transfered to new mt_id[3176]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after replace: the image url[http://pic3-1.jpghttp://pic3-2.jpghttp://pic3-3.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [3176] to [3176] and type[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ideaid_id[2], ori_mt_id[3177], transfered to new mt_id[3177]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [3177] to [3177] and type[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "deaid_id[3], ori_mt_id[16515], transfered to new mt_id[16515]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [16515] to [16515] and type[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedbs_res_width is [370], feedbs_res_height[245]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set width, height by [240][180]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set width, height by [640][330]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"item":[{"height":180,"url":"http:\/\/small.jpg","width":240}]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_mt_trans_for_rand_pic(self):
        """test_bes_mt_trans_for_rand_pic"""
        # switches
        self.t.feedas.setGflag("bda_test")
        confdict = {
            "DYNC_rand_pic_exp":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'width':370, 'height':245, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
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
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://pic3-1.jpg", "http://pic3-2.jpg", "http://pic3-3.jpg"],
                "csid":["123"], "image_type":8,
                "mt_id":3176, "posterior_info":"240,180", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://small.jpg"], "csid":["123"], "image_type":8,
                "mt_id":3177, "posterior_info":"240,180", "ext_info":"0"}
        }
        xboxData3 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://big.jpg"], "csid":["123"], "image_type":8,
                "mt_id":16515, "posterior_info":"640,330", "ext_info":"0"}
        }

        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2, xboxData3]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes_mt_transform_element adv[1] [0]th material val [http://pic3-1.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_element adv[2] [0]th material val [http://small.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_element adv[3] [0]th material val [http://big.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_mt_trans_for_vivo_size_filter(self):
        """Test mt 16151 3177 3176 for vivo size"""
       
        bes_tu_image_type_dict = BesTuImageTypeDict()
        bes_tu_image_type_dict.append(**{"tu":"*", "pic_width":"240", "pic_height":"180",
                "image_type_list":"[\t8\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)

        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "idea_id":4, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16541, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16541, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        xboxData1 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://pic3-1.jpg", "http://pic3-2.jpg", "http://pic3-3.jpg"],
                "csid":["123"], "image_type":8,
                "mt_id":3176, "posterior_info":"0", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"1",
            "result_status":"1",
            "result":{"url":["http://small.jpg"], "csid":["123"], "image_type":8,
                "mt_id":3177, "posterior_info":"0", "ext_info":"0"}
        }
        xboxData3 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://big.jpg"], "csid":["123"], "image_type":8,
                "mt_id":16515, "posterior_info":"0", "ext_info":"0"}
        }
        xboxData4 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://big2.jpg"], "csid":["123"], "image_type":101,
                "mt_id":16541, "posterior_info":"0", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2, xboxData3, xboxData4]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "pic_width[240], pic_height[180], image_type[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans_for_vivo for bes_mt_transform_type[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_need[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "common_info as_general_trans_info set bes_mt_transform_type:[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "skip mt whitelist for adv[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "skip mt whitelist for adv[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[2], reason[159]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[4], reason[159]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_mt_trans_for_vivo_big(self):
        """Test 16515 for 1280*720"""
      
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}]"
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_oppo_mt_support", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_mt_mulit_size_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_mt_whitelist_new", "1")
        bes_tu_image_type_dict = BesTuImageTypeDict()
        bes_tu_image_type_dict.append(**{"tu":"*", "pic_width":"1280", "pic_height":"720",
                "image_type_list":"[\t6\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)

        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        xboxData1 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://pic_1280_720.jpg"],
                "csid":["123"], "image_type":6,
                "mt_id":16515, "posterior_info":"1280,720", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "pic_width[1280], pic_height[720], image_type[6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "req for bes_mt_transform_type[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_need[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "common_info as_general_trans_info set bes_mt_transform_type:[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] [0]th material val [http://pic_1280_720.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] bes_mt_transform_for_vivo add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before replace: the image url[http://image6.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ideaid_id[3], ori_mt_id[16515], transfered to new mt_id[16515]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after replace: the image url[http://pic_1280_720.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [16515] to [16515] and type[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pic_width[1280], pic_height[720]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"item":[{"height":720,"url":"http:\/\/pic_1280_720.jpg","width":1280}],"mt":16515'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_mt_trans_for_oppo_1(self):
        """Test mt 16151 3177 3176 for oppo"""
       
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}, \
                {'mt':'3176','size_group':[{'width':'320','height':'210'}]}, \
                {'mt':'3177','size_group':[{'width':'320','height':'210'}]} ]"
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
                "{\"key\":\"pic_width\",\"value\":\"640\"},"
                "{\"key\":\"pic_height\", \"value\":\"320\"}]}" % (mt_group),
	    "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_oppo_mt_support", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_mt_mulit_size_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_mt_whitelist_new", "1")
        bes_tu_image_type_dict = BesTuImageTypeDict()
        bes_tu_image_type_dict.append(**{"tu":"*", "pic_width":"640", "pic_height":"320",
                "image_type_list":"[\t13\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)

        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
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
        
        xboxData1 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://pic3-1.jpg", "http://pic3-2.jpg", "http://pic3-3.jpg"],
                "csid":["123"], "image_type":8,
                "mt_id":3176, "posterior_info":"320,210", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"1",
            "result_status":"1",
            "result":{"url":["http://small.jpg"], "csid":["123"], "image_type":8,
                "mt_id":3177, "posterior_info":"320,210", "ext_info":"0"}
        }
        xboxData3 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://big.jpg"], "csid":["123"], "image_type":8,
                "mt_id":16515, "posterior_info":"640,320", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2, xboxData3]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "pic_width[640], pic_height[320], image_type[13]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "req for bes_mt_transform_type[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_need[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "common_info as_general_trans_info set bes_mt_transform_type:[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "skip mt whitelist for adv[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[2], reason[159]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1] bes_mt_transform_for_vivo add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] bes_mt_transform_for_vivo add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [3176] to [3176] and type[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pic_width[320], pic_height[210]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [16515] to [16515] and type[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pic_width[640], pic_height[320]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '{"height":210,"url":"http:\/\/pic3-3.jpg","width":320}],"mt":3176'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"item":[{"height":320,"url":"http:\/\/big.jpg","width":640}],"mt":16515'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_bes_mt_trans_for_oppo_2(self):
        """Test mt 16151 3177 3176 for oppo"""
       
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}, \
                {'mt':'3176','size_group':[{'width':'320','height':'210'}]}, \
                {'mt':'3177','size_group':[{'width':'320','height':'210'}]} ]"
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
                "{\"key\":\"pic_width\",\"value\":\"320\"},"
                "{\"key\":\"pic_height\", \"value\":\"210\"}]}" % (mt_group),
	    "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_oppo_mt_support", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_mt_mulit_size_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_mt_whitelist_new", "1")
        bes_tu_image_type_dict = BesTuImageTypeDict()
        bes_tu_image_type_dict.append(**{"tu":"*", "pic_width":"320", "pic_height":"210",
                "image_type_list":"[\t13\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)

        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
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
        
        xboxData1 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://pic3-1.jpg", "http://pic3-2.jpg", "http://pic3-3.jpg"],
                "csid":["123"], "image_type":8,
                "mt_id":3176, "posterior_info":"320,210", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://small.jpg"], "csid":["123"], "image_type":8,
                "mt_id":3177, "posterior_info":"320,210", "ext_info":"0"}
        }
        xboxData3 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://big.jpg"], "csid":["123"], "image_type":8,
                "mt_id":16515, "posterior_info":"640,320", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2, xboxData3]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "success do_bes_mt_transform from [3176] to [3176] and type[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pic_width[320], pic_height[210]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [3176] to [3176] and type[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [3177] to [3177] and type[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pic_width[320], pic_height[210]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [16515] to [16515] and type[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pic_width[640], pic_height[320]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"item":[{"height":210,"url":"http:\/\/pic3-1.jpg","width":320},'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '{"height":210,"url":"http:\/\/pic3-2.jpg","width":320},'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '{"height":210,"url":"http:\/\/pic3-3.jpg","width":320}],"mt":3176'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"item":[{"height":210,"url":"http:\/\/small.jpg","width":320}],"mt":3177'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"item":[{"height":320,"url":"http:\/\/big.jpg","width":640}],"mt":16515'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_mt_trans_video(self):
        """Test video mt"""
       
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}, \
                {'mt':'16518','size_group':[{'width':'320','height':'210'}]}, \
                {'mt':'3176','size_group':[{'width':'320','height':'210'}]}, \
                {'mt':'16510','size_group':[{'width':'320','height':'210'}]}, \
                {'mt':'16525','size_group':[{'width':'320','height':'210'}]} ]"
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
                "{\"key\":\"pic_width\",\"value\":\"320\"},"
                "{\"key\":\"pic_height\", \"value\":\"210\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=adv_mt_json_process]"
                ".style_strategy_desc[strategy_name=set_adv_status].style_plugin_desc[plugin_name=bes_set_desc_content]"
                ".alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=interact_with_xbox].plugin_params.bes_mt_trans_table_prefix", "exp2")
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_oppo_mt_support", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_mt_mulit_size_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_mt_whitelist_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ov_video_mt_fix", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_mt_trans_exp", "1")
        bes_tu_image_type_dict = BesTuImageTypeDict()
        bes_tu_image_type_dict.append(**{"tu":"*", "pic_width":"320", "pic_height":"210",
                "image_type_list":"[\t13\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)

        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id": 2, \
                "title": "baichuan title1", "title_sign": 12345678, "brand": "baichuan brand",\
                "brand_sign": 87654321, "desc": "baichuan ads desc", 'ori_mt_id':16525, \
                "target_url": "https://www.baidu.com", "show_url": "www.baidu.com", "mt_id":16525, \
                "mt_json": "{'title':'test_title','app_name':'test_app_name',"
                "'midpage_url':'http://m.midpage_url.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914','pictures':[{'image':'"
                "http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}],"
                "'reserved':{'video':416}}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id": 3, \
                "title": "baichuan title1", "title_sign": 12345678, "brand": "",
                "brand_sign": 87654321, "desc": "baichuan ads desc", "ori_mt_id":16518,
                "target_url": "https://www.baidu.com", "show_url": "www.baidu.com", "mt_id":16518,
                "mt_json": "{'title':'test_title','pictures':[{'image':'"
                "http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}],"
                "'reserved':{'video':416}}"},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "idea_id":4, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'brand':'', 'ori_mt_id':16515, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        xboxData1 = {
            "status":"1",
            "result_status":"1",
            "result":{"url":["http://pic3-1.jpg", "http://pic3-2.jpg", "http://pic3-3.jpg"],
                "csid":["123"], "image_type":8,
                "mt_id":3176, "posterior_info":"320,210", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://big.jpg"], "csid":["123"], "image_type":8,
                "mt_id":16515, "posterior_info":"640,320", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = 'skip mt whitelist for adv[1]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # adv[2] adv[3] do not requset with xbox
        exp_str = 'skip xbox request for pic_transform_with_xbox[0]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'skip mt whitelist for adv[4]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'delete adv[1], reason[159]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'xbox add_key[exp2-4-13]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'do bes set desc content'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'after replace app_name[baichuan brand]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'adv[4] brand is empty'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'adv[3] brand is empty'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'adv[2]: brand[baichuan brand], desc1[baichuan brand], desc2[baichuan brand]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_bes_mt_trans_pa_ad(self):
        """Test pa ad"""
       
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}, \
                {'mt':'16518','size_group':[{'width':'320','height':'210'}]}, \
                {'mt':'3176','size_group':[{'width':'320','height':'210'}]}, \
                {'mt':'16510','size_group':[{'width':'320','height':'210'}]}, \
                {'mt':'16525','size_group':[{'width':'320','height':'210'}]} ]"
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
                "{\"key\":\"pic_width\",\"value\":\"320\"},"
                "{\"key\":\"pic_height\", \"value\":\"210\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=adv_mt_json_process]"
                ".style_strategy_desc[strategy_name=set_adv_status].style_plugin_desc[plugin_name=bes_set_desc_content]"
                ".alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=interact_with_xbox].plugin_params.bes_mt_trans_table_prefix", "exp2")
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_oppo_mt_support", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_mt_mulit_size_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_mt_whitelist_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ov_video_mt_fix", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ov_video_mt_fix_v2", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_mt_trans_exp", "1")
        bes_tu_image_type_dict = BesTuImageTypeDict()
        bes_tu_image_type_dict.append(**{"tu":"*", "pic_width":"320", "pic_height":"210",
                "image_type_list":"[\t13\t]"})
        self.t.feedas.setReloadFile(BesTuImageTypeDict, bes_tu_image_type_dict)

        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id": 2, \
                "title": "baichuan title1", "title_sign": 12345678, "brand": "baichuan brand",\
                "brand_sign": 87654321, "desc": "baichuan ads desc", 'ori_mt_id':16525, \
                "target_url": "https://www.baidu.com", "show_url": "www.baidu.com", "mt_id":16525, \
                "mt_json": "{'title':'test_title','app_name':'test_app_name',"
                "'midpage_url':'http://m.midpage_url.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914','pictures':[{'image':'"
                "http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}],"
                "'reserved':{'video':416}}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id": 3, \
                "title": "baichuan title1", "title_sign": 12345678, "brand": "",
                "brand_sign": 87654321, "desc": "baichuan ads desc", "ori_mt_id":16518,
                "target_url": "https://www.baidu.com", "show_url": "www.baidu.com", "mt_id":16518,
                "mt_json": "{'title':'test_title','pictures':[{'image':'"
                "http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}],"
                "'reserved':{'video':416}}"},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "idea_id":4, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'brand':'', 'ori_mt_id':16515, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", "ad_type": 1000, \
                "product_type":3, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        xboxData1 = {
            "status":"1",
            "result_status":"1",
            "result":{"url":["http://pic3-1.jpg", "http://pic3-2.jpg", "http://pic3-3.jpg"],
                "csid":["123"], "image_type":8,
                "mt_id":3176, "posterior_info":"320,210", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://big.jpg"], "csid":["123"], "image_type":8,
                "mt_id":16515, "posterior_info":"640,320", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = 'adv[4] bes_trans_skip_mt_witelist[0]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'idea=2,3,4'
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))

    def test_bes_mt_trans_for_appsid_black_type(self):
        """ test black list"""
        
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3177\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_appsid_transform_black_type", "1")
        bes_mt_transform_tu_black_dict = BesMtTransformTuBlackDict()
        bes_mt_transform_tu_black_dict.append(**{"cmatch":700, "tu":"1288_appsid", "black_type":"[\t15\t]"})
        self.t.feedas.setReloadFile(BesMtTransformTuBlackDict, bes_mt_transform_tu_black_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "pic_width[240], pic_height[180], image_type[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: cmatch[700], appsid[1288_appsid], black_type[15]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "default vaule for bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_need[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
