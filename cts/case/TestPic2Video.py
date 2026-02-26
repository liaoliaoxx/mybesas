#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: gaoyinglei
@copyright: Baidu Inc
@date: 2022.07.01
"""

from lib.feedasmodule.feedas_import import *

class TestPic2Video(FeedAsCase):
    """
    video v2h
    """
    OWNER = "zhongqiuyue"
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

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_mt_transform_srcids", "1249,1250,1251,1288,1301")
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
        图片转视频
        """
        mt_group = "[{'mt':'16518','size_group':[{'width':'1280','height':'720'}]},\
            {'mt':'16525','size_group':[{'width':'1280','height':'720'}]}],\
            {'mt':'16532','size_group':[{'width':'720','height':'1280'}]}],\
            {'mt':'16538','size_group':[{'width':'720','height':'1280'}]}]"
        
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
            "DYNC_enable_pic2video": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        # self.t.feedas.ModifyConfByCfmod("global_params", "video_lp_charge_mts", "16582,16583")
        # self.t.feedas.ModifyConfByCfmod("global_params", "ssp_app_download_mts", "16583")

        # set proxy stub
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 51, "idea_id": 51, "plan_id": 51, "unit_id": 51, "winfo_id": 51, "bid": 200, \
            "title": "zhenaiwang", "desc": "love 2 ads desc", "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16515, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'desc':'desc', 'reserved':{'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com?moniurl','video_target_rcv_url':'', \
            'exposure_url':'http://www.baidu.com?exprourl','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'isSmartUrl':false, \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61344324_-669512604_19798909.jpg'}]}"},
            {"user_id": 52, "idea_id": 52, "plan_id": 52, "unit_id": 52, "winfo_id": 52, "bid": 300, \
            "title": "title_2", "desc": "love 2 ads desc", "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16513, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'desc':'desc', 'reserved':{'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com?{{CALLBACK_URL}}&akey=NjMwMTUy','video_target_rcv_url':'', \
            'exposure_url':'','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'isSmartUrl':false, \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/332158693_-1217898070_-325400525.jpg'}]}"},
            {"user_id": 53, "idea_id": 53, "plan_id": 53, "unit_id": 53, "winfo_id": 53, "bid": 400, \
            "title": "title_3", "desc": "love 3 ads desc", "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16540, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'desc':'desc', 'reserved':{'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com?{{CALLBACK_URL}}&akey=NjMwMTUy','video_target_rcv_url':'', \
            'exposure_url':'','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'isSmartUrl':false, \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg'}]}"}]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "pic2video for bes_mt_transform_type[393216]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[51] bes_mt_tranform_candidate add mt_id[16518] "\
            "pic_url[https://feed-image.baidu.com/0/pic/61344324_-669512604_19798909.jpg]"\
            " bit_rate[456.829987] moov_size[841]"\
            " video_url[http://publish-pic-cpu.baidu.com/p2v_1140_640_61344324_-669512604_19798909.mp4]"\
            " duration[15] video_id[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testVecticalVideo2Pic(self):
        """
        竖版视频转图
        """
        mt_group = "[{'mt':'16518','size_group':[{'width':'1280','height':'720'}]},\
            {'mt':'16525','size_group':[{'width':'1280','height':'720'}]},\
            {'mt':'16540','size_group':[{'width':'720','height':'1280'}]},\
            {'mt':'16542','size_group':[{'width':'720','height':'1280'}]}]"
        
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
            "DYNC_vertical_video2pic": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set proxy stub
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 51, "idea_id": 51, "plan_id": 51, "unit_id": 51, "winfo_id": 51, "bid": 200, \
            "title": "zhenaiwang", "desc": "love 2 ads desc", "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16532, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'desc':'desc', 'reserved':{'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com?moniurl','video_target_rcv_url':'', \
            'exposure_url':'http://www.baidu.com?exprourl','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'isSmartUrl':false, \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/61344324_-669512604_19798909.jpg'}]}"},
            {"user_id": 52, "idea_id": 52, "plan_id": 52, "unit_id": 52, "winfo_id": 52, "bid": 300, \
            "title": "title_2", "desc": "love 2 ads desc", "target_url": "https://www.loving.com", \
            "show_url": "www.loving.com", "mt_id": 16538, "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', \
            'desc':'desc', 'reserved':{'usePublic':1,'naUrlGenerationType':1}, \
            'monitor_url':'http://www.baidu.com?{{CALLBACK_URL}}&akey=NjMwMTUy','video_target_rcv_url':'', \
            'exposure_url':'','url':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg', \
            'isSmartUrl':false, \
            'pictures':[{'image':'https://feed-image.baidu.com/0/pic/332158693_-1217898070_-325400525.jpg'}]}"}]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "vertical_video2pic for bes_mt_transform_type[6292224]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "mt_id[16532] not need req transform xbox and skip mt_whitelist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[51] mt_id[16532] bes_mt_transform_vertical_video2pic add mt_id[16540]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[52] mt_id[16538] bes_mt_transform_vertical_video2pic add mt_id[16542]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[52] video2pic mt_id[16542] bes_mt_product_type[35]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[51] video2pic mt_id[16540] bes_mt_product_type[34]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
