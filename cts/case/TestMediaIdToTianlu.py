#!/usr/bin/env python
# -*- coding:gbk -*-
"""
@author: youtao
@copyright:Baidu Inc
@date: 2019.05.14
"""

from lib.feedasmodule.feedas_import import *


class TestMediaIdToTianlu(FeedAsCase):
    """test media_id to tianlu"""

    OWNER = "youtao"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ conf """
        confdict = {
                    "DYNC_calc_ad_cpm": "1",
                    "DYNC_ignore_provider":"1",
                    "DYNC_component_mt": "1",
                    "DYNC_monitor_url_add_media_id":"1",
                    "DYNC_media_id_to_tianlu": "1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5") 

        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", \
                6)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                 "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                 ".plugin_desc[plugin_name=set_status].alive",
                 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                ".plugin_desc[plugin_name=set_status].plugin_params.is_set_src_id_priority", \
                1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                ".plugin_desc[plugin_name=set_status].plugin_params.src_id_priority_list", \
                '1288')
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", \
                1)

    def test_media_id_to_tianlu(self):
        """test media_id to tianlu"""

        general_trans_data = '{"data_type":"feedas",' \
                              '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"0.003"},' \
                                                 '{"key":"fenrun_1288","value_list":[' \
                                                     '{"key":"tu","value":"1288_tu"},' \
                                                     '{"key":"wi","value":"1288_wi"},' \
                                                     '{"key":"fn","value":"1288_fn"},' \
                                                     '{"key":"ctk","value":"1288_ctk"},' \
                                                     '{"key":"tu","value":"1288_tu"},' \
                                                     '{"key":"adclass","value":"1288_adclass"},' \
                                                     '{"key":"tm","value":"1288_tm"},' \
                                                     '{"key":"acid","value":"1288_acid"},' \
                                                     '{"key":"sdk_v","value":"1288_sdkv"},' \
                                                     '{"key":"ssp","value":"1288_ssp"},' \
                                                     '{"key":"td","value":"1288_td"},' \
                                                     '{"key":"ch","value":"1288_ch"},' \
                                                     '{"key":"nttp","value":"1288_nttp"},' \
                                                     '{"key":"app_sid","value":"1288_appsid"}]},' \
                                                     '{"key":"fc_mt_whitelist_new","value_list":[' \
                                                     '{"key":"mt_id_1", "value":"3177"},' \
                                                     '{"key":"mt_id_2", "value":"3177,3177"}]}]}'

        confdict = {"src_num":1,
                    "src_id_0":1288,
                    "req_num_0":3,
                    "passport":987654321,
                    "refer":"https://xianzhao.refer",
                    "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                    "general_trans_data":general_trans_data,
                    "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                "wnettype:2;ua:hewu_ua_11;" \
                                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set bsstub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":31, "winfo_id":31, "user_id":31, 
                    "general_trans_info": {"media_package_match": {"media_package_tag": 5,
                    "media_package_tag_version": 6}}},
                    {"idea_id":32, "winfo_id":32, "user_id":32,
                     "general_trans_info": {"media_package_match": {"media_package_tag": 5,
                     "media_package_tag_version": 6}}},
                    {"idea_id":33, "winfo_id":33, "user_id":33,
                     "general_trans_info": {"media_package_match": {"media_package_tag": 5,
                     "media_package_tag_version": 6}}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feed dict stub
        tu_to_media_id_dict = TuMappingMediaId()
        tu_to_media_id_dict.append(**{"tu": "test_tu", "media_id": 1000})
        tu_to_media_id_dict.append(**{"tu": "1288_tu", "media_id": 1288})
        tu_to_media_id_dict.append(**{"tu": "*", "media_id": 0})
        self.t.feedas.setReloadFile(TuMappingMediaId, tu_to_media_id_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "media_id to tianlu is [1288]"
        #exp_str = "media_id to tianlu is [12]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_replaced_media_id_to_tianlu(self):
        """test replaced media_id to tianlu"""

        general_trans_data = '{"data_type":"feedas",' \
                              '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"0.003"},' \
                                                 '{"key":"fenrun_1288","value_list":[' \
                                                     '{"key":"tu","value":"1288_tu"},' \
                                                     '{"key":"wi","value":"1288_wi"},' \
                                                     '{"key":"fn","value":"1288_fn"},' \
                                                     '{"key":"ctk","value":"1288_ctk"},' \
                                                     '{"key":"tu","value":"1288_tu"},' \
                                                     '{"key":"adclass","value":"1288_adclass"},' \
                                                     '{"key":"tm","value":"1288_tm"},' \
                                                     '{"key":"acid","value":"1288_acid"},' \
                                                     '{"key":"sdk_v","value":"1288_sdkv"},' \
                                                     '{"key":"ssp","value":"1288_ssp"},' \
                                                     '{"key":"td","value":"1288_td"},' \
                                                     '{"key":"ch","value":"1288_ch"},' \
                                                     '{"key":"nttp","value":"1288_nttp"},' \
                                                     '{"key":"app_sid","value":"1288_appsid"}]},' \
                                                     '{"key":"fc_mt_whitelist_new","value_list":[' \
                                                     '{"key":"mt_id_1", "value":"3177"},' \
                                                     '{"key":"mt_id_2", "value":"3177,3177"}]}]}'

        confdict = {"src_num":1,
                    "src_id_0":1288,
                    "req_num_0":3,
                    "passport":987654321,
                    "refer":"https://xianzhao.refer",
                    "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                    "general_trans_data":general_trans_data,
                    "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                "wnettype:2;ua:hewu_ua_11;" \
                                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_calc_ad_cpm": "1",
                    "DYNC_ignore_provider":"1",
                    "DYNC_component_mt": "1",
                    "DYNC_monitor_url_add_media_id":"1",
                    "DYNC_media_id_to_tianlu": "1",
                    "DYNC_media_id_mapping_by_userid": "1",
                    "DYNC_media_id_update_in_als": "1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)


        # set bsstub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1, "winfo_id":1, "user_id":1, 
                    "general_trans_info": {"media_package_match": {"media_package_tag": 5,
                    "media_package_tag_version": 6}}},
                    {"idea_id":32, "winfo_id":32, "user_id":32,
                     "general_trans_info": {"media_package_match": {"media_package_tag": 5,
                     "media_package_tag_version": 6}}},
                    {"idea_id":33, "winfo_id":33, "user_id":33,
                     "general_trans_info": {"media_package_match": {"media_package_tag": 5,
                     "media_package_tag_version": 6}}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feed dict stub
        tu_to_media_id_dict = TuMappingMediaId()
        tu_to_media_id_dict.append(**{"tu": "test_tu", "media_id": 1000})
        tu_to_media_id_dict.append(**{"tu": "1288_tu", "media_id": 1288})
        tu_to_media_id_dict.append(**{"tu": "*", "media_id": 0})
        self.t.feedas.setReloadFile(TuMappingMediaId, tu_to_media_id_dict)

        media_id_mapping_dict = MediaIdMappingDict()
        media_id_mapping_dict.append(**{"wosid":0, "userid": 1, "cur_media_id": 1288, \
                                    "tu": "*", "media_id_list": "1000,1001,1002,1003,1004,1005", \
                                                        "probability": "0.0,0.0,0.0,0.0,0.0,1.0"})
        self.t.feedas.setReloadFile(MediaIdMappingDict, media_id_mapping_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "replaceed_media_id to tianlu is [1005]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
