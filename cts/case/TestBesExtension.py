#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: mengxianggen
@copyright: Baidu Inc
@date: 2021.03.16
"""
from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import AssertTrue
from lib.feedasmodule.feedas_import import AssertFalse

class TestBesExtension(FeedAsCase):
    """
    TestBesExtension
    """
    OWNER = "mengxianggen"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ set up """
        confdict = {
            "DYNC_add_adx_trans":"1",
            "DYNC_enable_parse_extension":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
    
    def testSdkV(self):
        """testSdkV"""
        # switches
        confdict = {
            "DYNC_enable_parse_extension_sdk_v":"1",
            "DYNC_enable_parse_extension_content_field":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # conf
        self.t.feedas.InsertConfByCfmod("global_params", "parse_extension_srcids", "1249")

        
        # android req
        confdict = {
            "src_id_0":"1249",
            "adx_req_trans":"{\"id\":\"333333\", \"extension\":\"{'sdk_v':'android_8.8098'}\"}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "set sdk_v[1] by extension"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # ios req
        confdict = {
            "src_id_0":"1249",
            "adx_req_trans":"{\"id\":\"444444\", \"extension\":\"{'sdk_v':'ios_8.8098'}\"}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "set sdk_v[2] by extension"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # api req1
        confdict = {
            "src_id_0":"1249",
            "adx_req_trans":"{\"id\":\"111111\"}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "set sdk_v[4] by extension"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # api req2
        confdict = {
            "src_id_0":"1249",
            "adx_req_trans":"{\"id\":\"222222\", \"extension\":\"{}\"}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "set sdk_v[4] by extension"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        #  req with content field
        confdict = {
            "src_id_0":"1249",
            "adx_req_trans":"{\"id\":\"333333\", \"extension\":\"{'sdk_v':'android_8.8098',\
                    'accessPattern':'1','lockScreen':'0','flowFrom':'1'}\"}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "get and set access_pattern[1] from extension"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get and set lock_screen[0] from extension"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get and set flow_from[1] from extension"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
