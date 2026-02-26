#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: libaizhen
@copyright: Baidu Inc
@date: 2021.05.10
"""
from lib.feedasmodule.feedas_import import *
import time
import datetime
class TestEncourageVideoMaxFrontCase(FeedAsCase):
    """
    add floating layer case for video ad
    """
    OWNER = "libaizhen"
    RESTART = False
    quick = []
    slow = []
    daily = []
    ignorelist = ["ALL"] # TODO: need fix

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"max_video_duration","value":"30"},' \
                '{"key":"video_file_size","value":"1024001"},' \
                '{"key":"idfa_md5","value":"123456789ABCD"},' \
                '{"key":"app_sid", "value":"1408_app_test"},' \
                '{"key":"tu", "value":"test_tu"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1527,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
                        "wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;"
                        "cuid:A377367517B4C7570DE8A5B1EB191DD2",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def testCroppedVideoUpdate(self):
        """命中更新截断后视频的信息"""
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_cropped_video_update", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_huawei_sixty_update", 1)
        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=labels]."\
                "style_plugin_desc[plugin_name=video_max_front].alive", 1)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 113)
        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 51, "idea_id": 142488, "plan_id": 51, "unit_id": 51, "winfo_id": 1, "bid": 200,
                   "title": "zhenaiwang", "desc": "love 2 ads desc", "target_url": "https://www.loving.com",
                   "show_url": "www.loving.com", "mt_id": 16518,
                   "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', "
                              "'duration':85, 'desc':'desc', 'reserved':{'naUrlGenerationType':1,'usePublic':1, "
                              "'videoid':123456},'monitor_url':'',"
                              "'video_target_rcv_url':'','poster':'aaa','exposure_url':null, "
                              "'url':'http://m.zhenai.com/from.do','user_portrait':'',"
                              "'video_file_size':123,"
                              "'video_url':'http://fcvbjbcebos.baidu.com/41b612dac6e71375e5c97e301dcca941.mp4', "
                              "'isSmartUrl':false,'videoid':123456,"
                              "'pictures':[{'image':"
                              "'http://bj.bcebos.com/fc-feed/0/pic/27a675409859dfcb59f4e48959cbd6b7.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        #set stub
        cropped_video = CroppedVideoDict()
        cropped_video.append(**{"ori_url": "http://fcvbjbcebos.baidu.com/41b612dac6e71375e5c97e301dcca941.mp4",
                "src_id": 1527,
                "new_url": "abc",
                "duration": 15,
                "videoid": 123456,
                "video_file_size":654321})
        self.t.feedas.setReloadFile(CroppedVideoDict, cropped_video)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = ("video_max_front execute")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ("adv[142488] cropped_video_update execute")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ("adv[142488] hits the cropped video dict")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))    
        exp_str = ("adv[142488] get the normal cropped video info")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ("cropped_video_update json_dict idea_id[142488],video_url[abc],duration[15],"
                "videoid[123456],video_file_size[654321]")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testCroppedVideoNotUpdate1(self):
        """命中字典但字典内容信息不合规"""
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_cropped_video_update", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_huawei_sixty_update", 1)
        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=labels]."\
                "style_plugin_desc[plugin_name=video_max_front].alive", 1)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 113)
        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 51, "idea_id": 142488, "plan_id": 51, "unit_id": 51, "winfo_id": 1, "bid": 200,
                   "title": "zhenaiwang", "desc": "love 2 ads desc", "target_url": "https://www.loving.com",
                   "show_url": "www.loving.com", "mt_id": 16518,
                   "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', "
                              "'duration':85, 'desc':'desc', 'reserved':{'naUrlGenerationType':1,'usePublic':1, "
                              "'videoid':123456},'monitor_url':'',"
                              "'video_target_rcv_url':'','poster':'aaa','exposure_url':null, "
                              "'url':'http://m.zhenai.com/from.do','user_portrait':'',"
                              "'video_file_size':123,"
                              "'video_url':'http://fcvbjbcebos.baidu.com/41b612dac6e71375e5c97e301dcca941.mp4', "
                              "'isSmartUrl':false,'videoid':951788,"
                              "'pictures':[{'image':"
                              "'http://bj.bcebos.com/fc-feed/0/pic/27a675409859dfcb59f4e48959cbd6b7.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        #set stub
        cropped_video = CroppedVideoDict()
        cropped_video.append(**{"ori_url": "http://fcvbjbcebos.baidu.com/41b612dac6e71375e5c97e301dcca941.mp4",
                "src_id": 1527,
                "new_url": "abc",
                "duration": 90,
                "videoid": 123456,
                "video_file_size":654321})
        self.t.feedas.setReloadFile(CroppedVideoDict, cropped_video)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = ("video_max_front execute")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ("adv[142488] cropped_video_update execute")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ("adv[142488] hits the cropped video dict")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))    
        exp_str = ("adv[142488] skip the abnormal cropped video")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testCroppedVideoNotUpdate2(self):
        """duration合规"""
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_cropped_video_update", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_huawei_sixty_update", 1)
        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=labels]."\
                "style_plugin_desc[plugin_name=video_max_front].alive", 1)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 113)
        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 51, "idea_id": 142488, "plan_id": 51, "unit_id": 51, "winfo_id": 1, "bid": 200,
                   "title": "zhenaiwang", "desc": "love 2 ads desc", "target_url": "https://www.loving.com",
                   "show_url": "www.loving.com", "mt_id": 16518,
                   "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', "
                              "'duration':29, 'desc':'desc', 'reserved':{'naUrlGenerationType':1,'usePublic':1, "
                              "'videoid':123456},'monitor_url':'',"
                              "'video_target_rcv_url':'','poster':'aaa','exposure_url':null, "
                              "'url':'http://m.zhenai.com/from.do','user_portrait':'',"
                              "'video_file_size':123,"
                              "'video_url':'http://fcvbjbcebos.baidu.com/41b612dac6e71375e5c97e301dcca941.mp4', "
                              "'isSmartUrl':false,'videoid':951788,"
                              "'pictures':[{'image':"
                              "'http://bj.bcebos.com/fc-feed/0/pic/27a675409859dfcb59f4e48959cbd6b7.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        #set stub
        cropped_video = CroppedVideoDict()
        cropped_video.append(**{"ori_url": "http://fcvbjbcebos.baidu.com/41b612dac6e71375e5c97e301dcca941.mp4",
                "src_id": 1527,
                "new_url": "abc",
                "duration": 15,
                "videoid": 123456,
                "video_file_size":654321})
        self.t.feedas.setReloadFile(CroppedVideoDict, cropped_video)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = ("video_max_front execute")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ("adv[142488] cropped_video_update execute")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ("adv[142488] skip cropped_video_update for the qualified duration")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testCroppedVideoNotUpdate3(self):
        """未命中字典"""
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_cropped_video_update", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_huawei_sixty_update", 1)
        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=labels]."\
                "style_plugin_desc[plugin_name=video_max_front].alive", 1)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 113)
        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 51, "idea_id": 142488, "plan_id": 51, "unit_id": 51, "winfo_id": 1, "bid": 200,
                   "title": "zhenaiwang", "desc": "love 2 ads desc", "target_url": "https://www.loving.com",
                   "show_url": "www.loving.com", "mt_id": 16518,
                   "mt_json": "{'title':'zhenaihunajie','brand':'zhenai', "
                              "'duration':85, 'desc':'desc', 'reserved':{'naUrlGenerationType':1,'usePublic':1, "
                              "'videoid':123456},'monitor_url':'',"
                              "'video_target_rcv_url':'','poster':'aaa','exposure_url':null, "
                              "'url':'http://m.zhenai.com/from.do','user_portrait':'',"
                              "'video_file_size':123,"
                              "'video_url':'http://fcvbjbcebos.baidu.com/41b612dac6e71375e5c97e301dcca941.mp4', "
                              "'isSmartUrl':false,'videoid':951788,"
                              "'pictures':[{'image':"
                              "'http://bj.bcebos.com/fc-feed/0/pic/27a675409859dfcb59f4e48959cbd6b7.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        #set stub
        cropped_video = CroppedVideoDict()
        cropped_video.append(**{"ori_url": "aurl",
                "src_id": 1527,
                "new_url": "abc",
                "duration": 40,
                "videoid": 123456,
                "video_file_size":654321})
        self.t.feedas.setReloadFile(CroppedVideoDict, cropped_video)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = ("video_max_front execute")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ("adv[142488] cropped_video_update execute")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ("adv[142488] no relative cropped video in dict")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        
