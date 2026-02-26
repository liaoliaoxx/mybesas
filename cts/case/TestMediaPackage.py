#!/usr/bin/env python
# -*- coding:gbk -*-
"""
@author: zhangying45
@copyright:Baidu Inc
@date: 2018.09.21
"""

from lib.feedasmodule.feedas_import import *


class TestMediaPackage(FeedAsCase):
    """
    test protect ad_cpm
    """
    OWNER = "zhangying45"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ conf """
        general_trans_data = '{"data_type":"feedas",' \
                              '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                  '{"key":"refresh_count","value":"5"},' \
                                  '{"key":"min_cpm", "value":"5100"},' \
                                  '{"key":"fc_mt_whitelist_new", "value_list":[' \
                                  '{"key":"mt_whitelist_id_1", "value":"3177"},' \
                                  '{"key":"mt_whitelist_id_1", "value":"3176"},' \
                                  '{"key":"mt_whitelist_id_2", "value":"16515"}]},' \
                                                 '{"key":"fenrun_1288","value_list":[' \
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
                                                     '{"key":"app_sid","value":"1288_appsid"}]}]}'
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
                    "DYNC_bes_media_package": "1",
                    "DYNC_add_appsid_into_bes_fenrun": "1",
                    "DYNC_multiadvlist_debugpf":"1",
                    "DYNC_multiadvlist_cpm_compare":"1",
                    "DYNC_calc_ad_cpm": "1",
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

    def test_bes_media_package_1(self):
        """
        test bes media package normal
        """
        bes_media_package_dict = BesMediaPackageDict()
        bes_media_package_dict.append(**{"media_package_key":"1111", "tag_version":"1|2,3|4"})
        bes_media_package_dict.append(**{"media_package_key":"1288_tu", "tag_version":"5|6,7|8,9|10"})
        self.t.feedas.setReloadFile(BesMediaPackageDict, bes_media_package_dict)

        # set bsstub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"general_trans_info": {"media_package_match": {"media_package_tag": 5,
                                                                  "media_package_tag_version": 6}}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "use tu[1288_tu] as media package key"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "media_package_tag[5] media_package_version[6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "media_package_tag[7] media_package_version[8]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "media_package_tag[9] media_package_version[10]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set tagid[5] and version[6] success."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set tagid[7] and version[8] success."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set tagid[9] and version[10] success."
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bs return media_package_tag[5] media_package_tag_version[6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_bes_media_package_2(self):
        """
        test bes media package num greater than limit
        """
        bes_media_package_dict = BesMediaPackageDict()
        bes_media_package_dict.append(**{"media_package_key":"1111", "tag_version":"1|2,3|4"})
        bes_media_package_dict.append(**{"media_package_key":"1288_tu", "tag_version":"5|6,7"})
        self.t.feedas.setReloadFile(BesMediaPackageDict, bes_media_package_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "use tu[1288_tu] as media package key"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "media_package_tag[5] media_package_version[6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "tag_version's size not equal 2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set tagid[5] and version[6] success."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "tagid and version is empty."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_media_package_3(self):
        """
        test bes media package tu is empty.
        """
        bes_media_package_dict = BesMediaPackageDict()
        bes_media_package_dict.append(**{"media_package_key":"1111", "tag_version":"1|2,3|4"})
        bes_media_package_dict.append(**{"media_package_key":"1288_tu", "tag_version":""})
        self.t.feedas.setReloadFile(BesMediaPackageDict, bes_media_package_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "use tu[1288_tu] as media package key"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_media_package_tag_version] tu:[1288_tu] tagid and version is empty."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set tagid[0] and version[0] success."
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_feedproxy_response] tagid and version is empty"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_media_package_4(self):
        """
        test bes media package tu not in dict.
        """
        bes_media_package_dict = BesMediaPackageDict()
        bes_media_package_dict.append(**{"media_package_key":"1111", "tag_version":"1|2,3|4"})
        bes_media_package_dict.append(**{"media_package_key":"1287_tu", "tag_version":""})
        self.t.feedas.setReloadFile(BesMediaPackageDict, bes_media_package_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "use tu[1288_tu] as media package key"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "tu:[1288_tu] not in bes_media_package_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set tagid[0] and version[0] success."
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_feedproxy_response] tagid and version is empty"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_media_package_use_mediaid_1(self):
        """
        test bes media package use mediaid
        """
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_media_package_key_fix", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_monitor_url_add_media_id", "1")

        bes_media_package_use_media_id_dict = BesMediaPackageDict()
        bes_media_package_use_media_id_dict.append(**{"media_package_key":"1111", "tag_version":"1|2,3|4"})
        bes_media_package_use_media_id_dict.append(**{"media_package_key":"1288", "tag_version":"5|6,7|8,9|10"})
        self.t.feedas.setReloadFile(BesMediaPackageDict, bes_media_package_use_media_id_dict)

        tu_to_media_id_dict = TuMappingMediaId()
        tu_to_media_id_dict.append(**{"tu": "test_tu", "media_id": 1000})
        tu_to_media_id_dict.append(**{"tu": "1288_tu", "media_id": 1288})
        tu_to_media_id_dict.append(**{"tu": "*", "media_id": 0})
        self.t.feedas.setReloadFile(TuMappingMediaId, tu_to_media_id_dict)

        # set bsstub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"general_trans_info": {"media_package_match": {"media_package_tag": 5,
                                                                  "media_package_tag_version": 6}}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "use mediaid[1288] as media package key"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_media_package_tag_version_use_mediaid] use mediaid[1288] as media package key"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_media_package_use_mediaid_2(self):
        """
        test bes media package use media id but media id is 0
        """
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_media_package_key_fix", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_monitor_url_add_media_id", "1")

        bes_media_package_use_media_id_dict = BesMediaPackageDict()
        bes_media_package_use_media_id_dict.append(**{"media_package_key":"1111", "tag_version":"1|2,3|4"})
        bes_media_package_use_media_id_dict.append(**{"media_package_key":"1288_tu", "tag_version":"5|6,7|8,9|10"})
        self.t.feedas.setReloadFile(BesMediaPackageDict, bes_media_package_use_media_id_dict)

        tu_to_media_id_dict = TuMappingMediaId()
        tu_to_media_id_dict.append(**{"tu": "test_tu", "media_id": 1000})
        tu_to_media_id_dict.append(**{"tu": "1288", "media_id": 1288})
        tu_to_media_id_dict.append(**{"tu": "*", "media_id": 0})
        self.t.feedas.setReloadFile(TuMappingMediaId, tu_to_media_id_dict)

        # set bsstub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"general_trans_info": {"media_package_match": {"media_package_tag": 5,
                                                                  "media_package_tag_version": 6}}}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "use mediaid[0] as media package key"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "media id is 0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
