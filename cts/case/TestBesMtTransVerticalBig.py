#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: miaohaiwei 
@copyright: Baidu Inc
@date: 2019.08.06
"""
from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue, AssertFalse
from lib.feedasmodule.feedas_import import BesPicImageTypeDict
from lib.feedasmodule.feedas_import import feed_mt_process_whitelist 
from lib.feedasmodule.feedas_import import BesMtTransformTuBlackDict
from lib.feedasmodule.feedas_import import FeedAsXboxStubData
class TestBesMtTransformType(FeedAsCase):
    """
    bes mt transform type 
    """
    OWNER = "miaohaiwei"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """common configuration can be written here"""
        
        # switches
        confdict = {
            "DYNC_component_mt":"1",
            "DYNC_adapt_picture_replace":"1",
            "DYNC_bes_mt_transform_xbox":"1",
            "DYNC_magic_is_open":"1",
            "DYNC_pic3_transform_part_flow":"1",
            "DYNC_bes_mt_transform_type_flag":"1",
            "DYNC_bes_mt_transform_xbox_fix":"1",
            "DYNC_bes_pic_size_fix":"1",
            "DYNC_get_pic_size_from_feedbs_res":"1",
            "DYNC_bes_mt_trans_update":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_mt_transform_srcids", "1288")
        
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)
        # 打开的模块有data_prepare:set_status_before_predictor|bes_mt_transform_prepare; filter:bes_mt_transform_filter
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status_before_predictor]."
                "plugin_params.replace_picture_in_cmatch", 1) 
        self.t.feedas.InsertConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status]."
                "plugin_params.is_set_bes_mt_transform_status", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=bes_mt_transform_prepare].alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=filter]."
                        "plugin_desc[plugin_name=bes_mt_transform_filter].alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1]."\
                                        "stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control]"\
                                        ".alive", 1)
        
        self.t.feedas.ModifyConfByCfmod("feed_src_info",
                            "feed_src_conf[src_id=1288].as_truncate_num", 6)
        
    def test_bes_mt_transform_trans_to_vertical_big_16553(self):
        """Test trans to verticl large"""
       
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16553\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16541\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"640\"},"
                "{\"key\":\"pic_height\", \"value\":\"960\"}]}",
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict) 
        
        #"{\"key\":\"mt_whitelist_id_2\", \"value\":\"16554\"},"
        feedbsdata = FeedAsFeedProxyStubData() 
    
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "ori_mt_id": 3176, 'width':370, 'height':245, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', 'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3177, "ori_mt_id": 3177, "width":370, "height":245, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', 'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16515, "ori_mt_id": 16515, "width":1140, "height":640, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', 'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'}]}"}]
 
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        bes_pic_image_type_dict = BesPicImageTypeDict()
        bes_pic_image_type_dict.append(**{"pic_width":"640", "pic_height":"960", "image_type_list":"[\t9\t]"})
        bes_pic_image_type_dict.append(**{"pic_width":"768", "pic_height":"1024", "image_type_list":"[\t10\t]"})
        bes_pic_image_type_dict.append(**{"pic_width":"480", "pic_height":"800", "image_type_list":"[\t11\t]"})
        bes_pic_image_type_dict.append(**{"pic_width":"1080", "pic_height":"1920", "image_type_list":"[\t12\t]"})
        self.t.feedas.setReloadFile(BesPicImageTypeDict, bes_pic_image_type_dict)
        xboxData1 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://vertical_big.jpg"], "csid":["123"], "image_type":9,
            "mt_id":16553, "posterior_info":"640,960", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://vertical_big2.jpg"], "csid":["123"], "image_type":9,
            "mt_id":16553, "posterior_info":"640,960", "ext_info":"0"}
        }
        xboxData3 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://vertical_big3.jpg"], "csid":["123"], "image_type":9,
            "mt_id":16553, "posterior_info":"640,960", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2, xboxData3] 
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
 
        self.t.feedas.restart()
        self.t.tester.sendReq()
        # req_porc/set_bes_mt_transform_dicts 设置image_type 
        exp_str = "pic_width[640], pic_height[960], image_type[9]" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
        # REQ_PROC/set_bes_mt_transform_type 设置转置类型
        # TODO bes_mt_transform_type需要与bs协调
        exp_str = "before bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans_to_vertical large for bes_mt_transform_type[16]" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # req_proce/req_data_prepare 根据bes_mt_transform_type设置是否转置参数
        exp_str = "bes_mt_transform_need[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        
        # 黑名单判断完成后 打印一下bes_mt_transform_flag
        exp_str = "enable set_bes_mt_transform_status[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # 请求xbox完成后 添加物料到candiate中
        exp_str = "adv[1] bes_mt_transform_create_vertical_big add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "adv[2] bes_mt_transform_create_vertical_big add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "adv[3] bes_mt_transform_create_vertical_big add material"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # post转置方式打点 后打印
        exp_str = "success do_bes_mt_transform vertical_big_pic from [3176] to [16553]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform vertical_big_pic from [3177] to [16553]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform vertical_big_pic from [16515] to [16553]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_vertical_big_pic change size pic_width[640], pic_height[960]" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_mt_skip_white_fix(self):
        """Test trans to verticl large"""
       
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16553\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"640\"},"
                "{\"key\":\"pic_height\", \"value\":\"960\"}]}",
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict) 
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "ori_mt_id": 3176, 'width':370, 'height':245, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', 'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3177, "ori_mt_id": 3177, "width":370, "height":245, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', 'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'}]}"},
                {"user_id": 138, "plan_id": 138, "unit_id": 138, "winfo_id": 138, "idea_id":138, "pic_transform_flag": 0, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16515, "ori_mt_id": 16515, "width":1140, "height":640, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', 'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        bes_pic_image_type_dict = BesPicImageTypeDict()
        bes_pic_image_type_dict.append(**{"pic_width":"640", "pic_height":"960", "image_type_list":"[\t9\t]"})
        self.t.feedas.setReloadFile(BesPicImageTypeDict, bes_pic_image_type_dict)
        
        feed_userid_whitelist_dict = feed_mt_process_whitelist()
        feed_userid_whitelist_dict.append(**{"user_id":138})
        self.t.feedas.setReloadFile(feed_mt_process_whitelist, feed_userid_whitelist_dict)
  
        xboxData1 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://vertical_big.jpg"], "csid":["123"], "image_type":9,
            "mt_id":16553, "posterior_info":"640,960", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://vertical_big2.jpg"], "csid":["123"], "image_type":9,
            "mt_id":16553, "posterior_info":"640,960", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2] 
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
 
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "pic_width[640], pic_height[960], image_type[9]" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
        # REQ_PROC/set_bes_mt_transform_type 设置转置类型
        exp_str = "before bes_mt_transform_type[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans_to_vertical large for bes_mt_transform_type[16]" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # req_proce/req_data_prepare 根据bes_mt_transform_type设置是否转置参数
        exp_str = "bes_mt_transform_need[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "adv[1] bes_trans_skip_mt_witelist[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] bes_trans_skip_mt_witelist[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[138] bes_trans_skip_mt_witelist[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # 黑名单判断完成后 打印一下bes_mt_transform_flag
        exp_str = "enable set_bes_mt_transform_status[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
         
        # 请求xbox完成后 添加物料到candiate中
        exp_str = "skip xbox request for pic_transform_with_xbox[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[138] bes_mt_transform_create_vertical_big add material"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
       
        exp_str = "skip mt whitelist for adv[138]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
        # post转置方式打点 后打印
        exp_str = "success do_bes_mt_transform vertical_big_pic from [3176] to [16553]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform vertical_big_pic from [16515] to [16553]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_mt_transform_vertical_big_pic change size pic_width[640], pic_height[960]" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_bes_mt_skip_pa_shichang(self):
        """test_bes_mt_skip_pa_shichang"""
       
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16553\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"640\"},"
                "{\"key\":\"pic_height\", \"value\":\"960\"}]}",
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict) 
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_mt_trans_skip_shantou_shichang", "1")
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "ori_mt_id": 3176, 'width':370, 'height':245, \
                "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', 'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}", "ad_type": 1001},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3177, "ori_mt_id": 3177, "width":370, "height":245, \
                "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', 'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'}]}", "ad_type": 1001},
                {"user_id": 138, "plan_id": 138, "unit_id": 138, "winfo_id": 138, \
                 "idea_id":138, "pic_transform_flag": 0, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16515, "ori_mt_id": 16515, "width":1140, "height":640, \
                "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', 'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'}]}", "ad_type": 1001}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        bes_pic_image_type_dict = BesPicImageTypeDict()
        bes_pic_image_type_dict.append(**{"pic_width":"640", "pic_height":"960", "image_type_list":"[\t9\t]"})
        self.t.feedas.setReloadFile(BesPicImageTypeDict, bes_pic_image_type_dict)
        
        feed_userid_whitelist_dict = feed_mt_process_whitelist()
        feed_userid_whitelist_dict.append(**{"user_id":138})
        self.t.feedas.setReloadFile(feed_mt_process_whitelist, feed_userid_whitelist_dict)
  
        xboxData1 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://vertical_big.jpg"], "csid":["123"], "image_type":9,
            "mt_id":16553, "posterior_info":"640,960", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://vertical_big2.jpg"], "csid":["123"], "image_type":9,
            "mt_id":16553, "posterior_info":"640,960", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2] 
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
 
        self.t.feedas.restart()
        self.t.tester.sendReq()
       
        exp_str = "mt_trans skip shantou shichang for adv[138]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        self.t.feedas.ModifyConfByCfmod("global_params", "pa_not_skip_bes_mt_trans_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_pa_not_skip_bes_mt_trans", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()
       
        exp_str = "adv[138] ad_type[1001] not skip bes mt trans"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
