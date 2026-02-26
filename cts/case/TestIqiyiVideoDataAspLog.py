#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: liupeisen
@copyright: Baidu Inc
@date: 2019.7.9
"""
from lib.feedasmodule.feedas_import import *
import time

class TestIqiyiVideoDataAspLog(FeedAsCase):
    """
    TestIqiyiVideoDataAspLog
    """
    OWNER = "liupeisen"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """公用配置等可在这里写"""
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info",
               "src_infos[src_id=1288].product_type",
               "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1288].gid",
                "43")
        confdict = {"search_id":"1234567"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
    def testTuToMeitiIdPriority_cuid(self):
        """test cuid"""
        iqiyi_video_data = "{'album_id':10,'channel_id':30001,'len':54000}"
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"video","value":"%s"},' \
                '{"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"}]} ]}' % (iqiyi_video_data)
        #'{"key":"video","value":"{"album_id":10,"channel_id":30001,"len":54000}"},' \
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_monitor_url_add_media_id":"1",
                    "DYNC_tu_to_media_id_update":"1",
                    "DYNC_fill_option_media_id":"1",
                    "DYNC_is_set_iqiyi_data": "1",
                    "DYNC_enable_parse_iqiyi_data": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        tu_to_media_id_dict = TuMappingMediaIdUpdate()
        tu_to_media_id_dict.append(**{"src_id": 1288, "tu": "test_tu", "media_id": "[\t10002\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1288, "tu": "1288_tu", "media_id":
                                    "[\t12880\t12881\t12882\t12883\t12884\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1301, "tu": "*", "media_id": "[\t10001\t]"})
        self.t.feedas.setReloadFile(TuMappingMediaIdUpdate, tu_to_media_id_dict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "iqiyi video album_id:10"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "iqiyi video channel_id:30001"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "iqiyi video video_len:54000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_res_print:iqiyi_album_id[10] iqiyi_channel_id[30001] iqiyi_video_len[54000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
