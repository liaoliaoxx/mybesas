#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wangyabin01
@copyright: Baidu Inc
@date: 2020.05.09
"""
from lib.feedasmodule.feedas_import import *
import time

class TestNovalProfileCase(FeedAsCase):
    """
    test noval profile
    """
    OWNER = "wangyabin01"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        
        confdict = {
            "src_num":1, 
            "src_id_0":1251,
            "req_num_0":1,
            "passport":987654321,
            "bes_arti_title":123461,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D"
        }    
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 0)
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def testNovelProfile(self):
        """测试"""
        confdict = {
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"bes_arti_title\",\"value\":\"zuiqiangkuangbing\"},"
                "{\"key\":\"bes_arti_category\",\"value\":\"dir1,dir2\"},"
                "{\"key\":\"bes_arti_id\",\"value\":\"12145\"}"
            "]}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_novel_forum_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_novel_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_user_search_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "bes novel req add novel_title[zuiqiangkuangbing] to user_info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes novel req add novel_arti_category[dir1] to user_info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes novel req add novel_arti_category[dir2] to user_info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "novel req add article_id[12145] to user_info"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testNovelProfile2(self):
        """测试目录字段格式错误"""
        confdict = {
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"bes_arti_title\",\"value\":\"zuiqiangkuangbing\"},"
                "{\"key\":\"bes_arti_category\",\"value\":\"dir1,dir2,dir3\"},"
                "{\"key\":\"bes_arti_id\",\"value\":\"12145\"}"
            "]}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_novel_forum_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_novel_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_user_search_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "bes novel req add info to user_info, split arti_category[dir1,dir2,dir3] to vector failed"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
 
    def testNovelProfile3(self):
        """测试相关字段为空的情况"""
        confdict = {
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"bes_arti_title\",\"value\":\"\"},"
                "{\"key\":\"bes_arti_category\",\"value\":\"\"},"
                "{\"key\":\"bes_arti_id\",\"value\":\"\"}"
            "]}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_novel_forum_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_novel_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_user_search_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_page_attention", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "bes novel req add info to user_info, split arti_category[] to vector failed"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse_string_into_string_set : "
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes novel req article_id is empty"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes novel req novel_title is empty"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
              

