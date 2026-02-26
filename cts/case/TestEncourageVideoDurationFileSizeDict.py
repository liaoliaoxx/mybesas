#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: hubinfeng
@copyright: Baidu Inc
@date: 2018.11.22
"""
from lib.feedasmodule.feedas_import import *
import time

class TestEncourageVideoDurationFileSizeDict(FeedAsCase):
    """
    testEncourageVideoDurationFileSizeDict
    """

    OWNER = "hubinfeng"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 72)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1408].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", "1408")
        self.t.feedas.InsertConfByCfmod("global_params", "encourage_video_inside_srcids", 1408)


    def testEncourageVideoDurationFileSizeDict(self):
        """testEncourageVideoDurationFileSizeDict"""
        
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"max_video_duration","value":"15"},' \
                '{"key":"video_file_size","value":"1024001"},' \
                '{"key":"idfa_md5","value":"123456789ABCD"},' \
                '{"key":"app_sid", "value":"1408_app_test"},' \
                '{"key":"tu", "value":"test_tu"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1408,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "target_url":"www.baidu.com",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
         # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 30000,
                "title":"篮球", "mt_id": 3, 
                "mt_json": "{'title':'篮球','brand':'弘成学历机构-哈里魔法科学-3-3-4',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"}]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesq].enabled",
            1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_asplog_add_tu_appsid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_notice_add_tu_appsid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_notice_add_tu_appsid_fix", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_feedbesq", "1")
        self.t.feedas.setGflag("enable_feedbesq")

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        # 请求
        exp_str = "encourage_video_req app_sid: 1408_app_test"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "encourage_video max_duration: 15"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hit encourage_video_duration_file_dict appsid[1408_app_test], src_id[1408], duration[30], file_size[102400]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "max_video_duration override is 30"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "video_file_size override is 102400"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


