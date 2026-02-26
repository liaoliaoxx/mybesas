#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: chendongdong02
@copyright: Baidu Inc
@date: 2019.05.08
"""
from lib.feedasmodule.feedas_import import *
import time

class TestTuToMediaIdUpdate(FeedAsCase):
    """
    Test tu to media_id
    """
    OWNER = "chendongdong02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['testShoubaiNovelTuToMeitid']

    def setUp(self):
        """case setup"""
        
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
	general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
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
                    '{"key":"app_sid","value":"1288_appsid"}]} ]}'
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
                    "DYNC_fill_option_media_id":"1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        tu_to_media_id_dict = TuMappingMediaIdUpdate()
        tu_to_media_id_dict.append(**{"src_id": 1288, "tu": "test_tu", "media_id": "[\t10002\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1288, "tu": "1288_tu", "media_id":
                                    "[\t12880\t12881\t12882\t12883\t12884\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1301, "tu": "*", "media_id": "[\t10001\t]"})
        self.t.feedas.setReloadFile(TuMappingMediaIdUpdate, tu_to_media_id_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "DYNC_monitor_url_add_media_id is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu_to_media_id_update: tu[1288_tu] to media_id[12882]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testTuToMeitiIdPriority_baiduid(self):
        """test baiduid"""
        
	general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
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
                    '{"key":"app_sid","value":"1288_appsid"}]} ]}'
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
                    "wpt:2;cuid:"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {"DYNC_monitor_url_add_media_id":"1",
                    "DYNC_tu_to_media_id_update":"1",
                    "DYNC_fill_option_media_id":"1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        tu_to_media_id_dict = TuMappingMediaIdUpdate()
        tu_to_media_id_dict.append(**{"src_id": 1288, "tu": "test_tu", "media_id": "[\t10002\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1288, "tu": "1288_tu", "media_id":
                                    "[\t12880\t12881\t12882\t12883\t12884\t]"})
        self.t.feedas.setReloadFile(TuMappingMediaId, tu_to_media_id_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "DYNC_monitor_url_add_media_id is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu_to_media_id_update: tu[1288_tu] to media_id[12884]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set URL_WILDCARD_MEDIA_ID with aspreq_data.media_id[12884]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
      
    def testTuToMeitiIdPriority_searchid(self):
        """test search_id"""
        
	general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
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
                    '{"key":"app_sid","value":"1288_appsid"}]} ]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_monitor_url_add_media_id":"1",
                    "DYNC_tu_to_media_id_update":"1",
                    "DYNC_fill_option_media_id":"1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        tu_to_media_id_dict = TuMappingMediaIdUpdate()
        tu_to_media_id_dict.append(**{"src_id": 1288, "tu": "test_tu", "media_id": "[\t10001\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1288, "tu": "1288_tu_no", "media_id": "[\t1288\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1288, "tu": "*", "media_id": "[\t2019\t]"})
        self.t.feedas.setReloadFile(TuMappingMediaId, tu_to_media_id_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "DYNC_monitor_url_add_media_id is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu_to_media_id_update: default tu[*] to media_id[2019]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set URL_WILDCARD_MEDIA_ID with aspreq_data.media_id[2019]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testTuToMeitiIdPriority_error(self):
        """test find dict error"""
        
	general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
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
                    '{"key":"app_sid","value":"1288_appsid"}]} ]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {"DYNC_monitor_url_add_media_id":"1",
                    "DYNC_tu_to_media_id_update":"1",
                    "DYNC_fill_option_media_id":"1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        tu_to_media_id_dict = TuMappingMediaIdUpdate()
        tu_to_media_id_dict.append(**{"src_id": 1288, "tu": "test_tu", "media_id": "[\t10001\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1288, "tu": "1288_tu_no", "media_id": "[\t1288\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1301, "tu": "*", "media_id": "[\t100\t]"})
        self.t.feedas.setReloadFile(TuMappingMediaId, tu_to_media_id_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "DYNC_monitor_url_add_media_id is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu_to_media_id_update: dict error!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testTuToMeitiIdPriority_fill_url(self):
        """test cuid"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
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
                    '{"key":"app_sid","value":"1288_appsid"}]} ]}'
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
                    "DYNC_adv_wildcard_url_replace":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "aspreq_wildcards", 
                "{{OS}},{{IP}},{{IDFA}},{{ANDROID_ID}},{{MEDIA_ID}}")
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":1, "ad_lib_src":4,
                "title":"test_name",
                "desc":"aaa", 
                "target_url":"", 
                "show_url":"",
                "mt_id": 16511, 
                "mt_json": "{'title':'test_name','pictures':\
                [{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'}],\
                'brand':'game',\
                'monitor_url':'http://www.monitor.com/?idfa={{IDFA}}&android_id={{ANDROID_ID}}&media_id={{MEDIA_ID}}',\
                'app_url':'http://www.app.com/1','url_type':2}"},
                {"user_id":2, "ad_lib_src":0,
                "title":"test_name",
                "desc":"aaa", 
                "target_url":"", 
                "show_url":"",
                "mt_id": 16511, 
                "mt_json": "{'title':'test_name','pictures':\
                [{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'}],\
                'brand':'game',\
                'monitor_url':'http://www.monitor.com/?idfa={{IDFA}}&os={{OS}}&media_id={{MEDIA_ID}}',\
                'app_url':'http://www.app.com/1','url_type':2}"}
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        tu_to_media_id_dict = TuMappingMediaIdUpdate()
        tu_to_media_id_dict.append(**{"src_id": 1288, "tu": "test_tu", "media_id": "[\t10002\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1288, "tu": "*", "media_id": "[\t0\t]"})
        self.t.feedas.setReloadFile(TuMappingMediaIdUpdate, tu_to_media_id_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # TODO: need fix
        # exp_str = "input_url has been changed to http://www.monitor.com/?" \
        #         "idfa=NULL&android_id=NULL&media_id=0 after replace"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "use feault media_id 0 for f_type[0]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "input_url has been changed to http://www.monitor.com/?" \
        #         "idfa=NULL&os=1&media_id=0 after replace"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testShoubaiNovelTuToMeitid(self):
        """test shoubai novel"""
	general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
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
                    '{"key":"app_sid","value":"1288_appsid"}]} ]}'
        confdict = {
            "src_num":1,
            "src_id_0":1308,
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
                    "DYNC_shoubai_novel_add_virtual_tu":"1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 0)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1308].is_set_virtual_tu", 1)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1308].ios_virtual_tu", "123")
        tu_to_media_id_dict = TuMappingMediaIdUpdate()
        tu_to_media_id_dict.append(**{"src_id": 1288, "tu": "test_tu", "media_id": "[\t10002\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1288, "tu": "1288_tu", "media_id":
                                    "[\t12880\t12881\t12882\t12883\t12884\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1308, "tu": "123", "media_id":
                                    "[\t12880\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1301, "tu": "*", "media_id": "[\t10001\t]"})
        self.t.feedas.setReloadFile(TuMappingMediaIdUpdate, tu_to_media_id_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "virtual_tu_to_media_id_update: virtual_tu[123] to media_id[12880]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
