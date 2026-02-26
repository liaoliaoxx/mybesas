#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: xiaenyong
@copyright: Baidu Inc
@date: 2021.07.28
"""

from lib.feedasmodule.feedas_import import *

class TestAddOpenScreenVideo(FeedAsCase):
    """
    add openscreen video
    """
    OWNER = "xiaenyong"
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


    def testOpenScreenVideo1(self):
        """
        开屏视频
        """
        mt_group = "[{'mt':'16582','size_group':[{'width':'720','height':'1280'}]},\
            {'mt':'16583','size_group':[{'width':'720','height':'1280'}]}]"
        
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
            "{\"key\":\"pic_width\",\"value\":\"720\"},"
            "{\"key\":\"pic_height\", \"value\":\"1280\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_enable_add_open_screen_video_mt": 1,
            "DYNC_get_enetity_id_from_proxy": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "video_lp_charge_mts", "16582,16583")
        self.t.feedas.ModifyConfByCfmod("global_params", "ssp_app_download_mts", "16583")

        # set proxy stub
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 51, "idea_id": 51, "plan_id": 51, "unit_id": 51, "winfo_id": 51, "bid": 200, \
            "title": "zhenaiwang", "desc": "love 2 ads desc", "trans_type":4, "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16582, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'duration':3, 'desc':'desc', 'reserved':{'videoid':6161697,'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com?moniurl','video_target_rcv_url':'', \
            'poster':'https://feed-image.baidu.com/0/pic/c87777bde275d5e2a3f9578060403072.jpg', \
            'exposure_url':'http://www.baidu.com?exprourl','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'video_url':'http://nadvideo.baidu.com/35205_20190703144252_769531.mp4','isSmartUrl':false, \
            'videoid':6161697, \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/c87777bde275d5e2a3f9578060403072.jpg'}]}"},
            {"user_id": 52, "idea_id": 52, "plan_id": 52, "unit_id": 52, "winfo_id": 52, "entity_id": 53, "bid": 300, \
            "title": "title_2", "desc": "love 2 ads desc", "trans_type":4, "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16583, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'duration':5, 'desc':'desc', 'reserved':{'videoid':6161820,'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com?{{CALLBACK_URL}}&akey=NjMwMTUy','video_target_rcv_url':'', \
            'poster':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg', \
            'exposure_url':'','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'video_url':'http://nadvideo.baidu.com/35240_20190703203314_836914.mp4','isSmartUrl':false, \
            'videoid':6161820, 'na_url': '',\
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg'}]}"}]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "res=(2,)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))

    def testOpenScreenVideo2(self):
        """
        开屏视频
        """
        mt_group = "[{'mt':'16582','size_group':[{'width':'720','height':'1280'}]},\
            {'mt':'16583','size_group':[{'width':'720','height':'1280'}]}]"
        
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
            "{\"key\":\"pic_width\",\"value\":\"720\"},"
            "{\"key\":\"pic_height\", \"value\":\"1280\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_enable_add_open_screen_video_mt": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "video_lp_charge_mts", "16582,16583")
        self.t.feedas.ModifyConfByCfmod("global_params", "ssp_app_download_mts", "16583")

        # set proxy stub
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 51, "idea_id": 51, "plan_id": 51, "unit_id": 51, "winfo_id": 51, "bid": 200, \
            "title": "zhenaiwang", "desc": "love 2 ads desc", "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16582, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'duration':3, 'desc':'desc', 'reserved':{'videoid':6161697,'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com?moniurl','video_target_rcv_url':'', \
            'poster':'https://feed-image.baidu.com/0/pic/c87777bde275d5e2a3f9578060403072.jpg', \
            'exposure_url':'http://www.baidu.com?exprourl','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'video_url':'http://nadvideo.baidu.com/35205_20190703144252_769531.mp4','isSmartUrl':false, \
            'videoid':6161697, \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/c87777bde275d5e2a3f9578060403072.jpg'}]}"},
            {"user_id": 52, "idea_id": 52, "plan_id": 52, "unit_id": 52, "winfo_id": 52, "bid": 300, \
            "title": "title_2", "desc": "love 2 ads desc", "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16538, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'duration':5, 'desc':'desc', 'reserved':{'videoid':6161820,'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com?{{CALLBACK_URL}}&akey=NjMwMTUy','video_target_rcv_url':'', \
            'poster':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg', \
            'exposure_url':'','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'video_url':'http://nadvideo.baidu.com/35240_20190703203314_836914.mp4','isSmartUrl':false, \
            'videoid':6161820, \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg'}]}"}]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "res=(1,)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
