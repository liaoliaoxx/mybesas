#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: yuyang37
@copyright: Baidu Inc
@date: 2021.08.10
"""

from lib.feedasmodule.feedas_import import *

class TestBesDeeplinkDomainToApkname(FeedAsCase):
    """test_bes_deeplink_domain_to_apk_name"""
    OWNER = "yuyang37"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    
    def setUp(self):
        """set_up"""
        # switches
        confdict = {
            "DYNC_feedproxy_switch":"1", 
            "DYNC_add_new_download_url":"1",
            "DYNC_enable_as_fill_apk_name":"1",
            "DYNC_enable_uas":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1251)

        self.t.feedas.ModifyConfByCfmod("feed_src_info",
            "feed_src_conf[src_id=1251].as_truncate_num", 7)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
            "show_src_exp_conf[src_id=1251].exper[exper_id=0].truncate_num", 7)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare]"
            ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare]"
            ".plugin_desc[plugin_name=set_status].plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]"
            ".plugin_desc[plugin_name=set_status].plugin_params.src_id_priority_list", '1092')
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1251].stra_desc[name=truncate]"
            ".plugin_desc[plugin_name=default_show_control].alive", 1)

    def test_bes_deeplink_domain_to_apk_name_dict(self):
        """test_bes_deeplink_domain_to_apk_name_dict"""
        feedbsdata = FeedAsFeedProxyStubData()
        
        update = [{"user_id": 32053449, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'width':370, 'height':245, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', 'na_url':'baiduboxapp://asdasdnada', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', 'na_url':'baiduboxapp://asdasdnada',\
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', 'na_url':'baiduboxapp://asdasdnada',\
                'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        confdict = {
                "src_num":1,
                "src_id_0":1251,
                "req_num_0":3,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"fenrun_1251\", \"value_list\":["
                "{\"key\": \"app_sid\", \"value\": \"ffb03d14\"}]},"
                "{\"key\":\"min_cpm\", \"value\":\"50\"}]}",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
                }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        bes_deeplink_domain_to_apk_name_dict = BesDeeplinkDomainToApkNameDict()
        bes_deeplink_domain_to_apk_name_dict.append(**{"domain":"baiduboxapp://", "apk_name":"baiduboxapp_apk_name"})
        self.t.feedas.setReloadFile(BesDeeplinkDomainToApkNameDict, bes_deeplink_domain_to_apk_name_dict)

        self.t.feedas.ModifyConfByCfmod("style_plugin",
            "style_stage_desc[stage_name=adv_mt_json_process]."
            "style_strategy_desc[strategy_name=set_adv_status]."
            "style_plugin_desc[plugin_name=general_status_set]."
            "alive", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeplink_adv_fill_apk_name", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeplink_adv_fill_apk_name_v2", "1")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "do general_status_set in style process"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: bes deeplink adv fill apk_name through na_url[baiduboxapp://asdasdnada]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #exp_str = "feedas: string_split na_url_vector success"
        #AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: substr domain[baiduboxapp://] success"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: bes deeplink domain find apk name"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedas: bes deeplink domain[baiduboxapp://],find apk_name[baiduboxapp_apk_name]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_baidu_media_access(self):
        """test_bes_baidu_media_access"""
        feedbsdata = FeedAsFeedProxyStubData()
        
        update = [{"user_id": 32053449, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'width':370, 'height':245, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', 'na_url':'baiduboxapp://asdasdnada', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', 'na_url':'baiduboxapp://asdasdnada',\
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', 'na_url':'baiduboxapp://asdasdnada',\
                'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        confdict = {
                "src_num":1,
                "src_id_0":1251,
                "req_num_0":3,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"fenrun_1251\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"bdshouzhu11361517309857971\"}, "
                "{\"key\": \"app_sid\", \"value\": \"da58b4d9\"}]},"
                "{\"key\":\"min_cpm\", \"value\":\"0\"}]}",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
                }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("style_plugin",
            "style_stage_desc[stage_name=adv_mt_json_process]."
            "style_strategy_desc[strategy_name=set_adv_status]."
            "style_plugin_desc[plugin_name=general_status_set]."
            "alive", 1)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_baidu_media_access", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_proctect_ad_cpm", "1")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "besas: baidu media appsid[da58b4d9] " \
            "tu[bdshouzhu11361517309857971] access strategy, is_baidu_inter_media[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: baidu_inter_media set userid[32053449] adcpm=price[300]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

