#!/usr/bin/env python
# -*- coding: utf-8 -*-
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
        """case setup"""

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"mt_group\", \"value\":\"\"}]}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        # self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
 
        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=labels]."\
                "style_plugin_desc[plugin_name=set_whitelist_zhitou_url].alive", 1)


        zhitou_url_whitelist_dict = ZhitouUrlWhitelistDict() 
        zhitou_url_whitelist_dict.append(**{"user_id":29331133,
                "url_prefix":"market://details?id=",
                "apk_name":"com.searchbox.baidu"})
        zhitou_url_whitelist_dict.append(**{"user_id":29331100, 
                "url_prefix":"market://details?id=", 
                "apk_name":"com.searchbox.baidu2"})
        zhitou_url_whitelist_dict.append(**{"user_id":29331122, 
                "url_prefix":"market://details?id=", 
                "apk_name":""})
        zhitou_url_whitelist_dict.append(**{"user_id":29331144, 
                "url_prefix":"", 
                "apk_name":""})
        zhitou_url_whitelist_dict.append(**{"user_id":29331155, 
                "url_prefix":"", 
                "apk_name":"com.searchbox.baidu5"})
        
        
        self.t.feedas.setReloadFile(ZhitouUrlWhitelistDict, zhitou_url_whitelist_dict)
    
    def testStyleZhitouUrlWhitelistSwitchIsOnAndMatch(self):
        """style switch on and match"""

        confdict = {
            "DYNC_zhitou_url_whitelist":"1",
            }
                
        self.t.feedas.setConfsValue("switches", **confdict) 
       
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 29331133, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'',"
                "'apk_name':'','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 29331100, "plan_id": 2, "unit_id": 2, 
                "winfo_id": 2, "idea_id": 2, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'',"
                "'apk_name':'com.searchbox.baidu2','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                ]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "the adv[1], set zhitou_url[market://details?id=com.searchbox.baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[2], set zhitou_url[market://details?id=com.searchbox.baidu2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
     
    def testStyleZhitouUrlWhitelistNotMatch(self):
        """style switch on and not match"""
        confdict = {
            "DYNC_zhitou_url_whitelist":"1",
            }

        self.t.feedas.setConfsValue("switches", **confdict) 
       
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 29331144, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 1,
                "mt_id": 16599, "mt_json": "{'zhitou_url':'',"
                "'apk_name':'com.searchbox.baidu','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 29331100, "plan_id": 2, "unit_id": 2, 
                "winfo_id": 2, "idea_id": 2, "ad_lib_src": 0,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'',"
                "'apk_name':'com.searchbox.baidu2','url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                ]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "adv[1] has not bes or ftype[1] not bes ftype or mt[16599] not download"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] has not bes or ftype[0] not bes ftype or mt[16511] not download"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testStyleZhitouUrlWhitelistSkip(self):
        """style switch on and skip"""

        confdict = {
            "DYNC_zhitou_url_whitelist":"1",
            }
                
        self.t.feedas.setConfsValue("switches", **confdict) 
       
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 29331133, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'market://details?"
                "id=com.searchbox.baidu','apk_name':'',"
                "'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},

                {"user_id": 29331100, "plan_id": 2, "unit_id": 2, 
                "winfo_id": 2, "idea_id": 2, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'market://details?"
                "id=com.searchbox.baidu2','apk_name':'com.searchbox.baidu2',"
                "'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                ]
        
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv userid[29331100] unit_id[2] ideaid[2] zhitou url"\
                "[market://details?id=com.searchbox.baidu2] already exists, skip"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testStyleDictNoPrefix(self):
        """style no prefix in dict"""

        confdict = {
            "DYNC_zhitou_url_whitelist":"1",
            }
        self.t.feedas.setConfsValue("switches", **confdict) 
       
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 29331144, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'',"
                "'apk_name':'com.searchbox.baidu',"
                "'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                {"user_id": 29331155, "plan_id": 2, "unit_id": 2, 
                "winfo_id": 2, "idea_id": 2, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'',"
                "'apk_name':'com.searchbox.baidu2',"
                "'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                ]
        
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "userid[29331144] has not url_prefix"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "userid[29331155] has not url_prefix"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testStyleDictNoApkname(self):
        """post no prefix in dict"""

        confdict = {
            "DYNC_zhitou_url_whitelist":"1",
            }
                
        self.t.feedas.setConfsValue("switches", **confdict) 
       
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 29331122, "plan_id": 1, "unit_id": 1, 
                "winfo_id": 1, "idea_id": 1, "ad_lib_src": 4,
                "mt_id": 16511, "mt_json": "{'zhitou_url':'',"
                "'apk_name':'',"
                "'url':'http://m.zhenai.com/from.do?"
                "channelId\u003d903251\u0026subChannelId\u003d258914'}"},
                ]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "userid[29331122] has not apk_name"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
