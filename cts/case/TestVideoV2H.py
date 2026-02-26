#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: gaoyinglei
@copyright: Baidu Inc
@date: 2022.07.01
"""

from lib.feedasmodule.feedas_import import *

class TestVideoV2H(FeedAsCase):
    """
    video v2h
    """
    OWNER = "gaoyinglei"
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


    def testVideoV2H(self):
        """
        视频竖转横
        """
        mt_group = "[{'mt':'16525','size_group':[{'width':'720','height':'1280'}]},\
            {'mt':'16518','size_group':[{'width':'720','height':'1280'}]}]"
        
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
            "DYNC_video_vertical_to_horizontal": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        # self.t.feedas.ModifyConfByCfmod("global_params", "video_lp_charge_mts", "16582,16583")
        # self.t.feedas.ModifyConfByCfmod("global_params", "ssp_app_download_mts", "16583")

        # set proxy stub
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 51, "idea_id": 51, "plan_id": 51, "unit_id": 51, "winfo_id": 51, "bid": 200, \
            "title": "zhenaiwang", "desc": "love 2 ads desc", "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16538, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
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
            "show_url": "www.loving.com", "mt_id": 16532, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'duration':5, 'desc':'desc', 'reserved':{'videoid':6161820,'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com?{{CALLBACK_URL}}&akey=NjMwMTUy','video_target_rcv_url':'', \
            'poster':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg', \
            'exposure_url':'','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'video_url':'http://nadvideo.baidu.com/35240_20190703203314_836914.mp4','isSmartUrl':false, \
            'videoid':6161820, \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg'}]}"},
            {"user_id": 53, "idea_id": 53, "plan_id": 53, "unit_id": 53, "winfo_id": 53, "bid": 400, \
            "title": "title_3", "desc": "love 3 ads desc", "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16532, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'duration':5, 'desc':'desc', 'reserved':{'videoid':6161820,'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com?{{CALLBACK_URL}}&akey=NjMwMTUy','video_target_rcv_url':'', \
            'poster':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg', \
            'exposure_url':'','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'video_url':'http://nadvideo.baidu.com/35240_20190703203314_836920.mp4','isSmartUrl':false, \
            'videoid':6161820, \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg'}]}"}]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "video_vertical_to_horizontal for bes_mt_transform_type[24576]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[51] bes_mt_tranform_candidate add mt_id[16525] "\
            "video_url[http://nadvideo.baidu.com/35205_20190703144252_769532.mp4]"\
            " bit_rate[19999.000000] moov_size[29999] "\
            "poster[https://feed-image.baidu.com/0/pic/c87777bde275d5e2a3f9578060403073.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "video_url[http://nadvideo.baidu.com/35240_20190703203314_836920.mp4] not in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[delete_adv] delete adv[53], reason[159]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = '"item":[{"height":640,'\
            '"url":"https:\/\/feed-image.baidu.com\/0\/pic\/cef888c6d333447f25a56374f95246dd.jpg","width":1140}]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testPicV2H(self):
        """
        图文竖转横
        """
        mt_group = "[{'mt':'16515','size_group':[{'width':'1140','height':'640'}]},\
            {'mt':'16513','size_group':[{'width':'1140','height':'640'}]}]"
        
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
            "{\"key\": \"tu\", \"value\": \"1288_tu\"}, "
            "{\"key\": \"app_sid\", \"value\": \"ac0b71be\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"720\"},"
            "{\"key\":\"pic_height\", \"value\":\"1280\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_enable_pic_v2h": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set proxy stub
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 51, "idea_id": 51, "plan_id": 51, "unit_id": 51, "winfo_id": 51, "bid": 200, \
            "title": "zhenaiwang", "desc": "love 2 ads desc", "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16542, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'duration':3, 'desc':'desc', 'monitor_url':'http://www.baidu.com?moniurl', \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/c87777bde275d5e2a3f9578060403072.jpg'}]}"},
            {"user_id": 52, "idea_id": 52, "plan_id": 52, "unit_id": 52, "winfo_id": 52, "bid": 300, \
            "title": "title_2", "desc": "love 2 ads desc", "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16540, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'duration':5, 'desc':'desc', 'monitor_url':'http://www.baidu.com?{{CALLBACK_URL}}&akey=NjMwMTUy', \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f95246dc.jpg'}]}"},
            {"user_id": 53, "idea_id": 53, "plan_id": 53, "unit_id": 53, "winfo_id": 53, "bid": 400, \
            "title": "title_3", "desc": "love 3 ads desc", "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16540, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'duration':5, 'desc':'desc', 'monitor_url':'http://www.baidu.com?{{CALLBACK_URL}}&akey=NjMwMTUy', \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f9524xxx.jpg'}]}"}]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "pic_v2h for bes_mt_transform_type[98304]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[51] bes_mt_tranform_candidate add mt_id[16513] "\
            "url[https://feed-image.baidu.com/0/pic/c87777bde275d5e2a3f9578060403073.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "url[https://feed-image.baidu.com/0/pic/cef888c6d333447f25a56374f9524xxx.jpg] not in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[51] title[精选推荐]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[delete_adv] delete adv[53], reason[159]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = '"item":[{"height":720,'\
            '"url":"https:\/\/feed-image.baidu.com\/0\/pic\/cef888c6d333447f25a56374f95246dd.jpg","width":1280}]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
