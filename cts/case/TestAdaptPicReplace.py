#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: youtao
@copyright: Baidu Inc
@date: 2018.08.28
"""
from lib.feedasmodule.feedas_import import *
import time

class TestAdaptPicReplace(FeedAsCase):
    """
    Test Adapt Picture Replace
    """
    OWNER = "youtao"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist\", \"value_list\":["
			    "{\"key\":\"mt_whitelist_id_1\", \"value\":\"3177\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_3\", \"value\":\"3176\"}]},"
                            "{\"key\":\"pic_width\",\"value\":\"640\"},"
                            "{\"key\":\"pic_height\", \"value\":\"270\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }

        #self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_status_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_status_before_predictor]."
            "plugin_params.replace_picture_in_cmatch", 1) 
        
    def testAdaptPicReplacePriority(self):
        """test highest priority"""
        confdict = {"DYNC_parse_pic_size":"1",
                    "DYNC_adapt_picture_replace":"1"}

        self.t.feedas.setConfsValue("switches", **confdict)
        
        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1},
                  {"idea_id":2},
                  {"idea_id":3},
                  {"idea_id":4}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feed dict stub
        adapt_pic_image_type_dict = AdaptPicImageTypeDict()
        adapt_pic_image_type_dict.append(**{"cmatch": 700, "adapt_pic_width": "640",
                                            "adapt_pic_height": "270", "image_type": 1})
        adapt_pic_image_type_dict.append(**{"cmatch":0, "adapt_pic_width":"640",
                                            "adapt_pic_height": "270", "image_type": 2})
        self.t.feedas.setReloadFile(AdaptPicImageTypeDict, adapt_pic_image_type_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
               
        exp_str = "image_type seek cmatch[700] adpt_width[640] adapt_heigt[270] image_type[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAdaptPicReplacePriority1(self):
        """test highest priority"""
        confdict = {"DYNC_parse_pic_size":"1",
                    "DYNC_adapt_picture_replace":"1"}

        self.t.feedas.setConfsValue("switches", **confdict)

        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1},
                  {"idea_id":2},
                  {"idea_id":3},
                  {"idea_id":4}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feed dict stub
        adapt_pic_image_type_dict = AdaptPicImageTypeDict()
        adapt_pic_image_type_dict.append(**{"cmatch": 700, "adapt_pic_width": "640",
                                            "adapt_pic_height": "270", "image_type": 1})
        adapt_pic_image_type_dict.append(**{"cmatch":0, "adapt_pic_width":"370",
                                            "adapt_pic_height": "245", "image_type": 2})
        self.t.feedas.setReloadFile(AdaptPicImageTypeDict, adapt_pic_image_type_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "image_type seek cmatch[700] adpt_width[640] adapt_heigt[270] image_type[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAdaptPicReplacePriority2(self):
        """test priority2"""
        confdict = {"DYNC_parse_pic_size":"1",
                    "DYNC_adapt_picture_replace":"1"}

        self.t.feedas.setConfsValue("switches", **confdict)

        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1},
                  {"idea_id":2},
                  {"idea_id":3},
                  {"idea_id":4}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feed dict stub
        adapt_pic_image_type_dict = AdaptPicImageTypeDict()
        adapt_pic_image_type_dict.append(**{"cmatch": 700, "adapt_pic_width": "370",
                                            "adapt_pic_height": "245", "image_type": 1})
        adapt_pic_image_type_dict.append(**{"cmatch": 0, "adapt_pic_width": "640",
                                            "adapt_pic_height": "270", "image_type": 2})
        self.t.feedas.setReloadFile(AdaptPicImageTypeDict, adapt_pic_image_type_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()
 
        exp_str = "image_type seek adpt_width[640] adapt_heigt[270] image_type[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAdaptPicReplaceNotInDict(self):
        """test not in dict"""
        confdict = {"DYNC_parse_pic_size":"1",
                    "DYNC_adapt_picture_replace":"1"}

        self.t.feedas.setConfsValue("switches", **confdict)

        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1},
                  {"idea_id":2},
                  {"idea_id":3},
                  {"idea_id":4}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feed dict stub
        adapt_pic_image_type_dict = AdaptPicImageTypeDict()
        adapt_pic_image_type_dict.append(**{"cmatch": 545, "adapt_pic_width": "640",
                                            "adapt_pic_height": "270", "image_type": 1})
        adapt_pic_image_type_dict.append(**{"cmatch": 0, "adapt_pic_width": "370",
                                            "adapt_pic_height": "245", "image_type": 2})
        self.t.feedas.setReloadFile(AdaptPicImageTypeDict, adapt_pic_image_type_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "do not get the corresponding image_type"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAdaptPicReplaceNotSwitch(self):
        """test not open switch"""
        confdict = {"DYNC_parse_pic_size":"1",
                    "DYNC_adapt_picture_replace":"0"}

        self.t.feedas.setConfsValue("switches", **confdict)

        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1},
                  {"idea_id":2},
                  {"idea_id":3},
                  {"idea_id":4}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feed dict stub
        adapt_pic_image_type_dict = AdaptPicImageTypeDict()
        adapt_pic_image_type_dict.append(**{"cmatch": 700, "adapt_pic_width": "640",
                                            "adapt_pic_height": "270", "image_type": 1})
        adapt_pic_image_type_dict.append(**{"cmatch": 0, "adapt_pic_width": "640",
                                            "adapt_pic_height": "270", "image_type": 2})
        self.t.feedas.setReloadFile(AdaptPicImageTypeDict, adapt_pic_image_type_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "not open the switch:image_type"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAdaptPicReplaceNotParamsSwitch(self):
        """test not open params switch"""

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]."
            "plugin_desc[plugin_name=set_status_before_predictor]."
            "plugin_params.replace_picture_in_cmatch", 0)

        confdict = {"DYNC_parse_pic_size":"1",
                    "DYNC_adapt_picture_replace":"1"}

        self.t.feedas.setConfsValue("switches", **confdict)

        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1},
                  {"idea_id":2},
                  {"idea_id":3},
                  {"idea_id":4}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feed dict stub
        adapt_pic_image_type_dict = AdaptPicImageTypeDict()
        adapt_pic_image_type_dict.append(**{"cmatch": 700, "adapt_pic_width": "640",
                                            "adapt_pic_height": "270", "image_type": 1})
        adapt_pic_image_type_dict.append(**{"cmatch": 0, "adapt_pic_width": "640",
                                            "adapt_pic_height": "270", "image_type": 2})
        self.t.feedas.setReloadFile(AdaptPicImageTypeDict, adapt_pic_image_type_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "not open the switch:image_type"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

