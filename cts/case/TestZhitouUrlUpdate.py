#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wangjingwen02
@copyright: Baidu Inc
@date: 2017.03.06
"""
from control.globals import Global
from lib.feedasmodule.feedas_import import *
import time
import datetime

class TestZhitouUrlWhitelistCase(FeedAsCase):
    """
     feedas process case
    """
    OWNER = "wangjingwen02"
    RESTART = False
    quick = []
    slow = []
    daily = []
    ignorelist = ["ALL"] # TODO: need fix

    def setUp(self):
        """test zhitou_url"""

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"fc_mt_whitelist_new","value_list":[{"key":"mt_id_1", "value":"16511"}]},' \
                '{"key":"dev_tp","value":"xiaomi-mi6"}' \
                ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:"
                "IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }

        
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=labels]."\
                "style_plugin_desc[plugin_name=set_whitelist_zhitou_url].alive", 1)
        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=labels]."\
                "style_plugin_desc[plugin_name=add_zhitou_url].alive", 1)

        self.t.feedas.ModifyConfByCfmod("global_params", "ssp_app_download_mts", 16511)
        self.t.feedas.ModifyConfByCfmod("global_params", "default_zhitou_prefix", "market://details?id=")

        confdict = {
            "DYNC_zhitou_url_whitelist":"1",
            "DYNC_bes_zhitou_url":"1",
            "DYNC_add_bes_related_field":"1",
            "DYNC_component_mt":"1"
            }
        self.t.feedas.setConfsValue("switches", **confdict) 

        ##暗投直投白名单
        zhitou_url_whitelist_dict = ZhitouUrlWhitelistDict() 
        zhitou_url_whitelist_dict.append(**{"user_id":11111111,
                "url_prefix":"market://details?id=",
                "apk_name":"com.test1.baidu"})
        zhitou_url_whitelist_dict.append(**{"user_id":22222222, 
                "url_prefix":"market://details?id=", 
                "apk_name":"com.test2.baidu"})
        zhitou_url_whitelist_dict.append(**{"user_id":44444444, 
                "url_prefix":"market://details?id=", 
                "apk_name":"com.test4.baidu"})
        self.t.feedas.setReloadFile(ZhitouUrlWhitelistDict, zhitou_url_whitelist_dict)

        #白名单词典
        userid_list = XiaomiDeeplinkUseridDict()
        userid_list.append(**{"user_id":11111111})
        self.t.feedas.setReloadFile(XiaomiDeeplinkUseridDict, userid_list)

        ###机型名单
        zhitou_device_url_dict = ZhitouDeviceUrlDict()
        zhitou_device_url_dict.append(**{"device_brand": "xiaomi", "url_prefix": "mimarket://details?id="})
        zhitou_device_url_dict.append(**{"device_brand": "huawei", "url_prefix": "appmarket://details?id="})
        self.t.feedas.setReloadFile(ZhitouDeviceUrlDict, zhitou_device_url_dict)


    
    def testZhitouUrl1(self):
        """
        非下载类、非单选百青藤
        """

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 111, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 0,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'',"
                "'apk_name':'','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 222, "plan_id": 2, "unit_id": 2, 
                "winfo_id": 2, "idea_id": 2, "ad_lib_src": 4,
                "mt_id": 22222, "mt_json": "{'zhitou_url':'',"
                "'apk_name':'com.searchbox.baidu2','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                ]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[1] has not bes or ftype[0] not bes ftype or mt[16511] not download"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] has not bes or ftype[4] not bes ftype or mt[22222] not download"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    
    def testZhitouUrl2(self):
        """
        1. zhitou_url = 1， 开启直投， 包名和前缀都不为空
        """

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11111111, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'1', '':'', "
                "'apk_name':'com.test1111.baidu','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 22222222, "plan_id": 2, "unit_id": 2, 
                "winfo_id": 2, "idea_id": 2, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'1',"
                "'apk_name':'','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                ]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes_zhitou_update is on!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv userid[11111111] unit_id[1] ideaid[1] zhitou_url[1] open zhitou"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1], use apkname[com.test1111.baidu] and prefix[market://details?id=]"\
                " set zhitou_url[market://details?id=com.test1111.baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set zhitou url wildcard [market://details?id=] with [mimarket://details?id=]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[1], replace zhitou_url[mimarket://details?id=com.test1111.baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testZhitouUrl3(self):
        """
        1. zhitou_url = 1， 开启直投， 包名为空, 没有命中直投暗投白名单
        2. zhitou_url = 1， 开启直投， 包名为空, 命中直投暗投白名单
        """

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1111, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'1', '':'', "
                "'apk_name':'','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 22222222, "plan_id": 2, "unit_id": 2, 
                "winfo_id": 2, "idea_id": 2, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'1',"
                "'apk_name':'','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                ]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes_zhitou_update is on!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1] no apk_name[] or no zhitou_prefix[market://details?id=] set null"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "idea_id[1] has no zhitou_url or not bes"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[2] no apk_name[] or no zhitou_prefix[market://details?id=] set null"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[2], set zhitou_url[market://details?id=com.test2.baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set zhitou url wildcard [market://details?id=] with [mimarket://details?id=]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[2], replace zhitou_url[mimarket://details?id=com.test2.baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testZhitouUrl4(self):
        """
        zhitou_url 为直投链接，走默认直投逻辑
        """
       
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11111111, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'market://details?id=com.test333.baidu',"
                "'apk_name':'com.searchbox.baidu','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"}
                ]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "adv userid[11111111] unit_id[1] ideaid[1] zhitou url[market://details?"\
                "id=com.test333.baidu] already exists, skip"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set zhitou url wildcard [market://details?id=] with [mimarket://details?id=]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[1], replace zhitou_url[mimarket://details?id=com.test333.baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testZhitouUrl5(self):
        """
        1. zhitou_url 为0， 未开启直投， 未命中直投暗投白名单
        2. zhitou_url 为0， 未开启直投， 命中直投暗投白名单
        3. zhitou_url 为空，未开启直投，未命中直投暗投白名单
        3. zhitou_url 为空，未开启直投，命中直投暗投白名单

        """
       
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11111, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'0',"
                "'apk_name':'', 'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 22222222, "plan_id": 2, "unit_id": 2, 
                "winfo_id": 2, "idea_id": 2, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'0',"
                "'apk_name':'com.searchbox.baidu2',"
                "'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 33333333, "plan_id": 3, "unit_id": 3, 
                "winfo_id": 1, "idea_id": 3, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'',"
                "'apk_name':'', 'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 44444444, "plan_id": 4, "unit_id": 4, 
                "winfo_id": 1, "idea_id": 4, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'',"
                "'apk_name':'', 'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv userid[11111] unit_id[1] ideaid[1] not open zhitou, set null[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "idea_id[1] has no zhitou_url or not bes"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv userid[22222222] unit_id[2] ideaid[2] not open zhitou, set null[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[2], set zhitou_url[market://details?id=com.searchbox.baidu2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set zhitou url wildcard [market://details?id=] with [mimarket://details?id=]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[2], replace zhitou_url[mimarket://details?id=com.searchbox.baidu2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "idea_id[3] has no zhitou_url or not bes"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv userid[44444444] unit_id[4] ideaid[4] no zhitou_url[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[4], set zhitou_url[market://details?id=com.test4.baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set zhitou url wildcard [market://details?id=] with [mimarket://details?id=]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[4], replace zhitou_url[mimarket://details?id=com.test4.baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testZhitouUrl6(self):
        """
        1. zhitou_url 为空， 未开启直投， 未命中直投暗投白名单
        2. zhitou_url 为空， 未开启直投， 命中直投暗投白名单
        3. 没有zhitou_url，未开启直投，未命中直投暗投白名单
        3. 没有zhitou_url，未开启直投，命中直投暗投白名单

        """
       
        confdict = {
            "DYNC_bes_zhitou_null_fix":"1",
            }
        self.t.feedas.setConfsValue("switches", **confdict) 


        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11111, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'',"
                "'apk_name':'', 'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 22222222, "plan_id": 2, "unit_id": 2, 
                "winfo_id": 2, "idea_id": 2, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'',"
                "'apk_name':'com.searchbox.baidu2',"
                "'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 33333333, "plan_id": 3, "unit_id": 3, 
                "winfo_id": 1, "idea_id": 3, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'apk_name':'', 'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 44444444, "plan_id": 4, "unit_id": 4, 
                "winfo_id": 1, "idea_id": 4, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'apk_name':'', 'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 555555, "plan_id": 5, "unit_id": 5, 
                "winfo_id": 1, "idea_id": 5, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'market://details?id=com.test333.baidu',"
                "'apk_name':'com.searchbox.baidu','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 666666, "plan_id": 6, "unit_id": 6, 
                "winfo_id": 1, "idea_id": 6, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'1',"
                "'apk_name':'com.searchbox.baidu','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                ]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        #adv1 zhitou_url为空
        exp_str = "adv[11111] plan_id[1] has no zhitou_url and set 0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv userid[11111] unit_id[1] ideaid[1] not open zhitou, set null[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "idea_id[1] has no zhitou_url or not bes"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #adv2 zhitou_url为空
        exp_str = "adv[22222222] plan_id[2] has no zhitou_url and set 0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv userid[22222222] unit_id[2] ideaid[2] not open zhitou, set null[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[2], set zhitou_url[market://details?id=com.searchbox.baidu2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set zhitou url wildcard [market://details?id=] with [mimarket://details?id=]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[2], replace zhitou_url[mimarket://details?id=com.searchbox.baidu2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #adv3 没有zhitou_url
        exp_str = "adv[33333333] plan_id[3] has no zhitou_url and set 0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "idea_id[3] has no zhitou_url or not bes"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #ADV4 没有zhitou_url
        exp_str = "adv[44444444] plan_id[4] has no zhitou_url and set 0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv userid[44444444] unit_id[4] ideaid[4] not open zhitou, set null[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[4], set zhitou_url[market://details?id=com.test4.baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set zhitou url wildcard [market://details?id=] with [mimarket://details?id=]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[4], replace zhitou_url[mimarket://details?id=com.test4.baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #adv5 有zhitou链接
        exp_str = "parse zhitou url:adv[555555] plan_id[5] get "\
                "zhitou_url[market://details?id=com.test333.baidu]"    
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv userid[555555] unit_id[5] ideaid[5] zhitou url[market://details?"\
                "id=com.test333.baidu] already exists, skip"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #adv6 有zhitou_url=1
        exp_str = "parse zhitou url:adv[666666] plan_id[6] get zhitou_url[1]"    
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv userid[666666] unit_id[6] ideaid[6] zhitou_url[1] open zhitou"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[6], use apkname[com.searchbox.baidu] and prefix[market://details?id=]"\
                " set zhitou_url[market://details?id=com.searchbox.baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testZhitouUrl7(self):
        """
        xiaomi机型处理
        """
        
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"fc_mt_whitelist_new","value_list":[{"key":"mt_id_1", "value":"16511"}]},' \
                '{"key":"dev_tp","value":"xiaomi-mi6"},' \
                '{"key":"app_version","value":"4.2.0"},' \
                '{"key":"app_pkg_name","value":"com.baidu.mobads.demo.main"}' \
                ']}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "adx_req_trans":"{\"id\":\"123\", \"mobile\":{\"app_identifier\":\"com.baidu.mobads.demo.main\"}}",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:"
                "IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=labels]."\
                "style_plugin_desc[plugin_name=xiaomi_zhitou_url_process].alive", 1)
        confdict = {
            "DYNC_update_xiaomi_deeplink_url":"1",
            "DYNC_add_adx_trans":"1",
            "DYNC_bes_xiaomi_package_name":"1",
            }
        self.t.feedas.setConfsValue("switches", **confdict) 
        self.t.feedas.setGflag("bda_test")
        self.t.feedas.ModifyConfByCfmod("global_params", "deeplink_detail_style", "3")
        self.t.feedas.ModifyConfByCfmod("global_params", "xiaomi_dmcode", "baiduunion")
        self.t.feedas.ModifyConfByCfmod("global_params", "xiaomi_dev_type", "xiaomi,XIAOMI,Xiaomi")
        self.t.feedas.ModifyConfByCfmod("global_params", "xiaomi_prefix", "mimarket://details?")

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11111111, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'apk_name':'com.baidu.searchbox',"
                "'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"}
                ]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        ##验证加密和编码结果

        exp_str = "find xiaomi dev[xiaomi] in aspreq_data dev_tp[xiaomi-mi6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse is xiaomi devicei[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "res1 append xiaomi_prefix[mimarket://details?]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "res1 res2 append detailStyle[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "res1 res2 append dmCode[baiduunion]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "res1 res2 append id[com.baidu.searchbox]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "res2 append new senderPackageName[com.baidu.mobads.demo.main]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "res1 res2 timeStamp[1616730343807]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "res1 res2 append sdkversion[4.2.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "generate res_url_1:[mimarket://details?detailStyle=3&dmCode=baiduunion&id="\
                "com.baidu.searchbox&sdkVersion=4.2.0&timeStamp=1616730343807] res_url_2:"\
                "[detailStyle=3&dmCode=baiduunion&id=com.baidu.searchbox&sdkVersion=4.2.0&"\
                "senderPackageName=com.baidu.mobads.demo.main&timeStamp=1616730343807]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get xiaomi_key_a[xbmXZ0L93WRh+Xb0a+mceg==]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "gen sha256 res:[620afb1cdbbed9beec250f9c0916bcb9b93ad3e1969fd86b998650fb18bea1d4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get XIAOMI_RSA_PRIVATE_KEY[-----BEGIN RSA PRIVATE KEY-----"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "gen rsa res:[K/maP+DOF6bsiqaJ1gB3cu6HeZuSZd0ZAciFnB5Ox73dwJ4w9Dm60XGSKbl71oejJ/"\
                "284vKf9+gr2qBXe5t+k9mXsOVbw6J+rvbbLTpdNnGg/IyviJZXe6BOjp3MjYzxKLPwP5xEPVXgo8ddUg2"\
                "WxQ4T0VOTWHXe8NCyO29Cf8vMQvlqQ3A2n6UOnpDAl3hLpDPmpvhKAEFTCXTRaCfmmATNrrgnVx+0Yqdg"\
                "xNlOmDr0LkHozdrHPVj3OpiluXYj4qsadJd3CaHUcs0n3Rwk6FSqhx0FKBEj/ATnD78Uc7tGli2Xr0YaS"\
                "p677kRerEn39s1hQTYSA0ExzQUMJemAwg==]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "gen url_encode res:[K%2FmaP%2BDOF6bsiqaJ1gB3cu6HeZuSZd0ZAciFnB5Ox73dwJ4w9Dm60XGS"\
                "Kbl71oejJ%2F284vKf9%2Bgr2qBXe5t%2Bk9mXsOVbw6J%2BrvbbLTpdNnGg%2FIyviJZXe6BOjp3MjYzx"\
                "KLPwP5xEPVXgo8ddUg2WxQ4T0VOTWHXe8NCyO29Cf8vMQvlqQ3A2n6UOnpDAl3hLpDPmpvhKAEFTCXTRaC"\
                "fmmATNrrgnVx%2B0YqdgxNlOmDr0LkHozdrHPVj3OpiluXYj4qsadJd3CaHUcs0n3Rwk6FSqhx0FKBEj%2"\
                "FATnD78Uc7tGli2Xr0YaSp677kRerEn39s1hQTYSA0ExzQUMJemAwg%3D%3D]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set adv[1] final zhitou_url:[mimarket://details?detailStyle=3&dmCode=baiduunion&"\
                "id=com.baidu.searchbox&sdkVersion=4.2.0&timeStamp=1616730343807&sign=K%2FmaP%2BDOF"\
                "6bsiqaJ1gB3cu6HeZuSZd0ZAciFnB5Ox73dwJ4w9Dm60XGSKbl71oejJ%2F284vKf9%2Bgr2qBXe5t%2Bk"\
                "9mXsOVbw6J%2BrvbbLTpdNnGg%2FIyviJZXe6BOjp3MjYzxKLPwP5xEPVXgo8ddUg2WxQ4T0VOTWHXe8NC"\
                "yO29Cf8vMQvlqQ3A2n6UOnpDAl3hLpDPmpvhKAEFTCXTRaCfmmATNrrgnVx%2B0YqdgxNlOmDr0LkHozdr"\
                "HPVj3OpiluXYj4qsadJd3CaHUcs0n3Rwk6FSqhx0FKBEj%2FATnD78Uc7tGli2Xr0YaSp677kRerEn39s1"\
                "hQTYSA0ExzQUMJemAwg%3D%3D]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testZhitouUrl8(self):
        """
        非小米机型
        """  
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"fc_mt_whitelist_new","value_list":[{"key":"mt_id_1", "value":"16511"}]},' \
                '{"key":"dev_tp","value":"huawei"}' \
                ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:"
                "IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=labels]."\
                "style_plugin_desc[plugin_name=xiaomi_zhitou_url_process].alive", 1)
        confdict = {
            "DYNC_update_xiaomi_deeplink_url":"1",
            }
        self.t.feedas.setConfsValue("switches", **confdict) 
        self.t.feedas.setGflag("bda_test")
        self.t.feedas.ModifyConfByCfmod("global_params", "deeplink_detail_style", "3")
        self.t.feedas.ModifyConfByCfmod("global_params", "xiaomi_dmcode", "baiduunion")
        self.t.feedas.ModifyConfByCfmod("global_params", "xiaomi_dev_type", "xiaomi,XIAOMI,Xiaomi")
        self.t.feedas.ModifyConfByCfmod("global_params", "xiaomi_prefix", "mimarket://details?")

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11111111, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'market://details?id=com.test333.baidu',"
                "'apk_name':'com.baidu.searchbox','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"}
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "no find dev[xiaomi] in aspreq_data dev_tp[huawei]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse is xiaomi devicei[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pv not use xiaomi brand"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testZhitouUrl9(self):
        """
        非下载类广告
        """  
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"fc_mt_whitelist_new","value_list":[{"key":"mt_id_1", "value":"16511"}]},' \
                '{"key":"dev_tp","value":"xiaomi"}' \
                ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:"
                "IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=labels]."\
                "style_plugin_desc[plugin_name=xiaomi_zhitou_url_process].alive", 1)
        confdict = {
            "DYNC_update_xiaomi_deeplink_url":"1",
            }
        self.t.feedas.setConfsValue("switches", **confdict) 
        self.t.feedas.setGflag("bda_test")
        self.t.feedas.ModifyConfByCfmod("global_params", "deeplink_detail_style", "3")
        self.t.feedas.ModifyConfByCfmod("global_params", "xiaomi_dmcode", "baiduunion")
        self.t.feedas.ModifyConfByCfmod("global_params", "xiaomi_dev_type", "xiaomi,XIAOMI,Xiaomi")
        self.t.feedas.ModifyConfByCfmod("global_params", "xiaomi_prefix", "mimarket://details?")

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11111111, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 4,
                "mt_id": 18888, "mt_json": "{'zhitou_url':'market://details?id=com.test333.baidu',"
                "'apk_name':'com.baidu.searchbox','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"}
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "find xiaomi dev[xiaomi] in aspreq_data dev_tp[xiaomi]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse is xiaomi devicei[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "update_xiaomi_deeplink_url not open or not bes or mt not download"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testZhitouUrl11(self):
        """
        暗投直投白名单
        """
        confdict = {
            "DYNC_zhitou_update_v1":"1",
            }
        self.t.feedas.setConfsValue("switches", **confdict) 


        self.general_trans_data = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "device_id", "value": "0000955C-35B0-405F-884A-6E136FBA506E"},
                    {"key": "fc_mt_whitelist_new", "value_list": [{"key": "mt_id_1", "value": "16511"}]},
                    {"key": "dev_tp", "value": "huawei"},
                    {"key": "device_id_encrypt_type", "value": "0"},
                    {"key": "device_id_type", "value": "0"},
                    {"key": "device_id_is_use_oaid", "value": "false"}
                ]
        }

        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 2,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data),
            "shown_info": "",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:"
                "IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11111, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'0',"
                "'apk_name':'', 'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 22222222, "plan_id": 2, "unit_id": 2, 
                "winfo_id": 2, "idea_id": 2, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'0',"
                "'apk_name':'com.searchbox.baidu2',"
                "'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 33333333, "plan_id": 3, "unit_id": 3, 
                "winfo_id": 1, "idea_id": 3, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'',"
                "'apk_name':'', 'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 44444444, "plan_id": 4, "unit_id": 4, 
                "winfo_id": 1, "idea_id": 4, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'',"
                "'apk_name':'', 'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # 白名单
        dict1 = ZhitouMediaBlacklist()
        dict1.append(**{"cmatch":0, "appsid":"*", "tu":"*", "userid":11111, "mode": 0, "brands": "[\t]"})
        dict1.append(**{"cmatch":0, "appsid":"*", "tu":"*", "userid":22222222, "mode": 1, "brands": "[\thuawei\t]"})
        dict1.append(**{"cmatch":0, "appsid":"*", "tu":"*", "userid":33333333, "mode": 2, "brands": "[\thuawei\t]"})
        dict1.append(**{"cmatch":700, "appsid":"*", "tu":"*", "userid":0, "mode": 2, "brands": "[\txiaomi\t]"})
        self.t.feedas.setReloadFile(ZhitouMediaBlacklist, dict1)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "cmatch[700] appsid[] tu[] userid[11111] hit zhitou_media_blakclist[0]",
            "cmatch[700] appsid[] tu[] userid[11111] disable zhitou",
            "cmatch[700] appsid[] tu[] userid[22222222] hit zhitou_media_blakclist[1]",
            "adv[22222222] brand[huawei] hit brands",
            "cmatch[700] appsid[] tu[] userid[22222222] disable zhitou",
            "cmatch[700] appsid[] tu[] userid[33333333] hit zhitou_media_blakclist[2]",
            "adv[33333333] brand[huawei] hit brands",
            "cmatch[700] appsid[] tu[] userid[33333333] enable zhitou",
            "cmatch[700] appsid[] tu[] userid[44444444] hit zhitou_media_blakclist[2]",
            "cmatch[700] appsid[] tu[] userid[44444444] disable zhitou",
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testZhitouUrl_storetag(self):
        """
        testZhitouUrl_storetag
        """

        confdict = {
            "DYNC_enable_storetag":"1",
            }
        self.t.feedas.setConfsValue("switches", **confdict) 

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 11111111, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'1', '':'', "
                "'apk_name':'','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}",
                "general_trans_info":{"on_store_tag": 1}},
                {"user_id": 22222222, "plan_id": 2, "unit_id": 2, 
                "winfo_id": 2, "idea_id": 2, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'1',"
                "'apk_name':'','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}",
                "general_trans_info":{"on_store_tag": 3}},
                ]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        store_tag_dict = StoreTagDict()
        store_tag_dict.append(**{"device_brand":"VIVO", "onstoretag": 1})
        store_tag_dict.append(**{"device_brand":"xiaomi", "onstoretag": 2})
        self.t.feedas.setReloadFile(StoreTagDict, store_tag_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes_zhitou_update is on!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1] no apk_name[] or no zhitou_prefix[market://details?id=] set null"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[1] has no storetag on brand[xiaomi], delete zhitou_url"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[1], replace zhitou_url[mimarket://details?id=com.test1.baidu]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[2] no apk_name[] or no zhitou_prefix[market://details?id=] set null"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[2], set zhitou_url[market://details?id=com.test2.baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set zhitou url wildcard [market://details?id=] with [mimarket://details?id=]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[2] has storetag on brand[xiaomi], storetag [2] from dict, storetag [3] from adv"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[2], replace zhitou_url[mimarket://details?id=com.test2.baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
