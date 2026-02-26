#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: chendongdong02
@copyright: Baidu Inc
@date: 2020.10.27
"""
from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue, AssertFalse

class TestSetVideoInfo(FeedAsCase):
    """
    set video info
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
            "DYNC_get_pic_size_from_feedbs_res":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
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
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=adv_mt_json_process]"
                ".style_strategy_desc[strategy_name=set_adv_status].style_plugin_desc[plugin_name=bes_set_video_info]"
                ".alive", "1")

    def test_set_video_info_1(self):
        """
        测试横版视频
        """
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}, \
                {'mt':'16518','size_group':[{'width':'320','height':'210'}]}, \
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
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"320\"},"
                "{\"key\":\"pic_height\", \"value\":\"210\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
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
                "'reserved':{'video':416}}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "mt[16515] not in mt_white_list[16510,16525,16518,16532,16538]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get width[1140] and height[640] by mt_id[16525] for adv[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get width[1140] and height[640] by mt_id[16518] for adv[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "\"video_height\":640"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "\"video_poster_height\":640"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "\"video_poster_width\":1140"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "\"video_width\":1140"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_set_video_info_2(self):
        """
        测试竖版视频
        """
        mt_group = "[{'mt':'16532','size_group':[{'width':'640','height':'1140'}]}, \
                {'mt':'16538','size_group':[{'width':'640','height':'1140'}]} ]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"320\"},"
                "{\"key\":\"pic_height\", \"value\":\"210\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        feedbsdata = FeedAsFeedProxyStubData()
        update = [
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id": 2, \
                "title": "baichuan title1", "title_sign": 12345678, "brand": "baichuan brand",\
                "brand_sign": 87654321, "desc": "baichuan ads desc", 'ori_mt_id':16538, \
                "target_url": "https://www.baidu.com", "show_url": "www.baidu.com", "mt_id":16538, \
                "mt_json": "{'title':'test_title','app_name':'test_app_name',"
                "'midpage_url':'http://m.midpage_url.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914','pictures':[{'image':'"
                "http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}],"
                "'reserved':{'video':416}}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id": 3, \
                "title": "baichuan title1", "title_sign": 12345678, "brand": "",
                "brand_sign": 87654321, "desc": "baichuan ads desc", "ori_mt_id":16532,
                "target_url": "https://www.baidu.com", "show_url": "www.baidu.com", "mt_id":16532,
                "mt_json": "{'title':'test_title','pictures':[{'image':'"
                "http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}],"
                "'reserved':{'video':416}}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "mt_id conf search mt_id[16538] success"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get width[720] and height[1280] by mt_id[16538] for adv[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get width[720] and height[1280] by mt_id[16532] for adv[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "\"video_height\":1280"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "\"video_poster_height\":1280"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "\"video_poster_width\":720"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "\"video_width\":720"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_set_video_info_split(self):
        """
        测试横版视频
        """
        confdict = {
                    "DYNC_split_video_size_from_mt_size":"1",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]}, \
                {'mt':'16518','size_group':[{'width':'320','height':'210'}]}, \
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
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"320\"},"
                "{\"key\":\"pic_height\", \"value\":\"210\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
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
                "'reserved':{'video':416}}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "mt[16515] not in mt_white_list[16510,16525,16518,16532,16538]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set bes video size width[1280] and height[720] by mt_id[16525] for adv[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set bes video poster size width[1140] and height[640] by mt_id[16518] for adv[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "\"video_height\":720"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "\"video_poster_height\":640"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "\"video_poster_width\":1140"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "\"video_width\":1280"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
