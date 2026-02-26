#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: chendongdong02
@copyright: Baidu Inc
@date: 2019.04.24
"""
from lib.feedasmodule.feedas_import import *
import time

FTYPE_FOR_ALL = 65535

class TestBesAdjustRatioCase(FeedAsCase):
    """
    adjust bes ratio
    """

    OWNER = "chendongdong02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []


    def setUp(self):
        """common settings"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu_id"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "bes_level":4,
            "req_num_0":4,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_notice_add_tu_appsid_fix": "1",
            "DYNC_asp_bes_level":1,
            "DYNC_adjust_ratio_mingtou_dangxuan":"0",
            "DYNC_bes_mingtou_adjust_ratio":"1",
            "DYNC_bes_antou_adjust_ratio":"1",
            }
        self.t.feedas.setConfsValue("switches", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":1, "unit_id": 11, "idea_id": 1, "ad_lib_src": 1},
                  {"user_id":2, "unit_id": 22, "idea_id": 2, "ad_lib_src": 2},
                  {"user_id":3, "unit_id": 33, "idea_id": 3, "ad_lib_src": 3},
                  {"user_id":4, "unit_id": 44, "idea_id": 4, "ad_lib_src": 4}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

    def test_bes_adjust_ratio_3_dim(self):
        """use 3 dim to search"""

        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":1, "key_2":"1288_tu_id", "ad_lib_src":1,
            "ad_cpm_ratio": 3.0, "adv_sort_ratio": 2.0, "adv_price_ratio": 2.1})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":2, "key_2":"1288_appsid", "ad_lib_src":2,
            "ad_cpm_ratio": 3.1, "adv_sort_ratio": 2.5, "adv_price_ratio": 2.4})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":4, "key_2":"4", "ad_lib_src":4,
            "ad_cpm_ratio": 2.1, "adv_sort_ratio": 1.5, "adv_price_ratio": 1.4})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        expstr = "run bes adjust ratio support"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], userid[1], tu[1288_tu_id], ftype[1] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], userid[2], app_sid[1288_appsid], ftype[2] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], userid[4], bes_level[4], ftype[4] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "cpm_ratio[2.1], sort_ratio[1.5], price_ratio[1.4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

    def test_bes_adjust_ratio_2_dim_1(self):
        """use 2 dim to search"""

        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":11, "key_2":"1288_tu_id",
            "ad_lib_src":FTYPE_FOR_ALL, "ad_cpm_ratio": 3.0,
            "adv_sort_ratio": 2.0, "adv_price_ratio": 2.1})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":22, "key_2":"1288_appsid",
            "ad_lib_src":FTYPE_FOR_ALL, "ad_cpm_ratio":3.1,
            "adv_sort_ratio": 2.5, "adv_price_ratio": 2.4})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":44, "key_2":"4",
            "ad_lib_src":FTYPE_FOR_ALL, "ad_cpm_ratio": 2.1,
            "adv_sort_ratio": 1.5, "adv_price_ratio": 1.4})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        expstr = "find cmatch[700], unitid[11], tu[1288_tu_id], ftype[65535] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], unitid[22], app_sid[1288_appsid], ftype[65535] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], unitid[44], bes_level[4], ftype[65535] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "cpm_ratio[2.1], sort_ratio[1.5], price_ratio[1.4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

    def test_bes_adjust_ratio_2_dim_2(self):
        """use 2 dim to search"""

        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":1, "key_2":"1288_tu_id",
            "ad_lib_src":FTYPE_FOR_ALL, "ad_cpm_ratio": 3.0,
            "adv_sort_ratio": 2.0, "adv_price_ratio": 2.1})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":2, "key_2":"1288_appsid",
            "ad_lib_src":FTYPE_FOR_ALL, "ad_cpm_ratio":3.1,
            "adv_sort_ratio": 2.5, "adv_price_ratio": 2.4})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":4, "key_2":"4",
            "ad_lib_src":FTYPE_FOR_ALL, "ad_cpm_ratio": 2.1,
            "adv_sort_ratio": 1.5, "adv_price_ratio": 1.4})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":3, "key_2":"*",
            "ad_lib_src":3, "ad_cpm_ratio": 1.1,
            "adv_sort_ratio": 1.1, "adv_price_ratio": 1.2})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        expstr = "find cmatch[700], userid[1], tu[1288_tu_id], ftype[65535] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], userid[2], app_sid[1288_appsid], ftype[65535] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], userid[4], bes_level[4], ftype[65535] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "cpm_ratio[2.1], sort_ratio[1.5], price_ratio[1.4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        # use userid + ftype
        expstr = "find cmatch[700], userid[3], all_key_cl[*], ftype[3] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "cpm_ratio[1.1], sort_ratio[1.1], price_ratio[1.2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))


    def test_bes_adjust_ratio_2_dim_3(self):
        """use 2 dim to search"""

        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"1288_tu_id",
            "ad_lib_src":1, "ad_cpm_ratio": 3.0,
            "adv_sort_ratio": 2.0, "adv_price_ratio": 2.1})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"1288_appsid",
            "ad_lib_src":2, "ad_cpm_ratio":3.1,
            "adv_sort_ratio": 2.5, "adv_price_ratio": 2.4})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"4",
            "ad_lib_src":4, "ad_cpm_ratio": 2.1,
            "adv_sort_ratio": 1.5, "adv_price_ratio": 1.4})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        expstr = "find cmatch[700], all_key_ad[0], tu[1288_tu_id], ftype[1] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], all_key_ad[0], app_sid[1288_appsid], ftype[2] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], all_key_ad[0], bes_level[4], ftype[4] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "cpm_ratio[2.1], sort_ratio[1.5], price_ratio[1.4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

    def test_bes_adjust_ratio_1_dim(self):
        """use 1 dim to search"""

        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":11, "key_2":"*",
            "ad_lib_src":FTYPE_FOR_ALL, "ad_cpm_ratio": 3.0,
            "adv_sort_ratio": 2.0, "adv_price_ratio": 2.1})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":3, "key_2":"*",
            "ad_lib_src":FTYPE_FOR_ALL, "ad_cpm_ratio":3.1,
            "adv_sort_ratio": 2.5, "adv_price_ratio": 2.4})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"*",
            "ad_lib_src":4, "ad_cpm_ratio": 2.1,
            "adv_sort_ratio": 1.5, "adv_price_ratio": 1.4})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        expstr = "find cmatch[700], unitid[11], all_key_cl[*], ftype[65535] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], userid[3], all_key_cl[*], ftype[65535] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], all_key_ad[0], all_key_cl[*], ftype[4] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "cpm_ratio[2.1], sort_ratio[1.5], price_ratio[1.4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

    def test_bes_adjust_prioity(self):
        """test search prioity"""

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":1, "unit_id": 11, "idea_id": 1, "ad_lib_src": 1}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"*",
            "ad_lib_src":1, "ad_cpm_ratio": 3.0,
            "adv_sort_ratio": 2.0, "adv_price_ratio": 2.1})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":11, "key_2":"1288_tu_id",
            "ad_lib_src":FTYPE_FOR_ALL, "ad_cpm_ratio":3.1,
            "adv_sort_ratio": 2.5, "adv_price_ratio": 2.4})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":1, "key_2":"*",
            "ad_lib_src":FTYPE_FOR_ALL, "ad_cpm_ratio": 2.1,
            "adv_sort_ratio": 1.5, "adv_price_ratio": 1.4})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        expstr = "find cmatch[700], unitid[11], tu[1288_tu_id], ftype[65535] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], userid[1], all_key_cl[*], ftype[65535] in dict"
        AssertFalse(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], all_key_ad[0], all_key_cl[*], ftype[1] in dict"
        AssertFalse(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "cpm_ratio[3.1], sort_ratio[2.5], price_ratio[2.4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

    def test_bes_antou_adjust_ratio_3dim(self):
        """test_bes_antou_adjust_ratio"""
        bes_antou_adjust_ratio_dict = BesAntouAdjustRatioDict()
        bes_antou_adjust_ratio_dict.append(**{"cmatch":700, "key_media":"1288_tu_id", "ad_lib_src":1,
            "ad_cpm_ratio": 3.0, "adv_price_ratio": 2.1})
        bes_antou_adjust_ratio_dict.append(**{"cmatch":700, "key_media":"1288_appsid", "ad_lib_src":2,
            "ad_cpm_ratio": 3.0, "adv_price_ratio": 2.1})
        bes_antou_adjust_ratio_dict.append(**{"cmatch":700, "key_media":"1288_appsid", "ad_lib_src":3,
            "ad_cpm_ratio": 3.0, "adv_price_ratio": -2.1})

        self.t.feedas.setReloadFile(BesAntouAdjustRatioDict, bes_antou_adjust_ratio_dict)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        expstr = "Adv[1] hit the BesAntouAdjustRatio dict: cmatch[700], f_type[1]. "\
                "Change to ad_cpm_ratio[3.00], adv_price_ratio[2.10]."
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

        expstr = "Now_adv[1]: ad_cpm_ratio[3.00], adv_price_ratio[2.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

        expstr = "Adv[2] hit the BesAntouAdjustRatio dict: cmatch[700], f_type[2]. "\
                "Change to ad_cpm_ratio[3.00], adv_price_ratio[2.10]."
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

        expstr = "Now_adv[2]: ad_cpm_ratio[3.00], adv_price_ratio[2.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

        expstr = "Now_adv[3]: ad_cpm_ratio[1.00], adv_price_ratio[1.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

    def test_bes_antou_adjust_ratio_2dim(self):
        """test_bes_antou_adjust_ratio 2dim"""
        bes_antou_adjust_ratio_dict = BesAntouAdjustRatioDict()
        bes_antou_adjust_ratio_dict.append(**{"cmatch":700, "key_media":"1288_tu_id", "ad_lib_src":65535,
            "ad_cpm_ratio": 3.0, "adv_price_ratio": -2.1})
        bes_antou_adjust_ratio_dict.append(**{"cmatch":700, "key_media":"1288_appsid", "ad_lib_src":65535,
            "ad_cpm_ratio": 3.0, "adv_price_ratio": 2.1})

        self.t.feedas.setReloadFile(BesAntouAdjustRatioDict, bes_antou_adjust_ratio_dict)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        expstr = "Adv[1] hit the BesAntouAdjustRatio dict: cmatch[700], f_type[1]. "\
                "Change to ad_cpm_ratio[3.00], adv_price_ratio[2.10]."
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

        expstr = "Now_adv[1]: ad_cpm_ratio[3.00], adv_price_ratio[2.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

    def test_bes_antou_adjust_ratio_whitelist(self):
        """test_bes_antou_adjust_ratio whitelist"""

        confdict = {
            "DYNC_bes_antou_adjust_whitelist":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        bes_antou_adjust_white_dict = BesAntouAdjustWhiteDict()
        bes_antou_adjust_white_dict.append(**{"user_id":1})
        bes_antou_adjust_white_dict.append(**{"user_id":3})
        self.t.feedas.setReloadFile(BesAntouAdjustWhiteDict, bes_antou_adjust_white_dict)

        bes_antou_adjust_ratio_dict = BesAntouAdjustRatioDict()
        bes_antou_adjust_ratio_dict.append(**{"cmatch":700, "key_media":"1288_tu_id", "ad_lib_src":1,
            "ad_cpm_ratio": 3.0, "adv_price_ratio": 2.1})
        bes_antou_adjust_ratio_dict.append(**{"cmatch":700, "key_media":"1288_appsid", "ad_lib_src":2,
            "ad_cpm_ratio": 3.0, "adv_price_ratio": 2.1})
        bes_antou_adjust_ratio_dict.append(**{"cmatch":700, "key_media":"1288_appsid", "ad_lib_src":3,
            "ad_cpm_ratio": 3.0, "adv_price_ratio": -2.1})

        self.t.feedas.setReloadFile(BesAntouAdjustRatioDict, bes_antou_adjust_ratio_dict)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        expstr = "user_id[1] hit bes_antou_adjust_white_dict to hold no change."
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

        expstr = "Adv[2] hit the BesAntouAdjustRatio dict: cmatch[700], f_type[2]. "\
                "Change to ad_cpm_ratio[3.00], adv_price_ratio[2.10]."
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

        expstr = "Now_adv[2]: ad_cpm_ratio[3.00], adv_price_ratio[2.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

        expstr = "user_id[3] hit bes_antou_adjust_white_dict to hold no change."
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))

    def test_bes_adjust_ratio_3_dim_with_fast(self):
        """use 3 dim to search with fast"""
        confdict = {
            "DYNC_bes_adjust_ratio_support_fast":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":1, "key_2":"1288_tu_id", "ad_lib_src":1,
            "ad_cpm_ratio": 3.0, "adv_sort_ratio": 2.0, "adv_price_ratio": 2.1})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":2, "key_2":"1288_appsid", "ad_lib_src":2,
            "ad_cpm_ratio": 3.1, "adv_sort_ratio": 2.5, "adv_price_ratio": 2.4})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":4, "key_2":"4", "ad_lib_src":4,
            "ad_cpm_ratio": 2.1, "adv_sort_ratio": 1.5, "adv_price_ratio": 1.4})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)
        
        bes_adjust_ratio_fast = BesAdjustRatioSupportFastDict()
        bes_adjust_ratio_fast.append(**{"cmatch": 700, "key_1":1, "key_2":"1288_tu_id", "ad_lib_src":1,
            "ad_cpm_ratio": 4.0, "adv_sort_ratio": 3.0, "adv_price_ratio": 3.1})
        bes_adjust_ratio_fast.append(**{"cmatch": 700, "key_1":2, "key_2":"1288_appsid", "ad_lib_src":2,
            "ad_cpm_ratio": 4.1, "adv_sort_ratio": 3.5, "adv_price_ratio": 3.4})
        bes_adjust_ratio_fast.append(**{"cmatch": 700, "key_1":4, "key_2":"4", "ad_lib_src":4,
             "ad_cpm_ratio": 3.1, "adv_sort_ratio": 2.5, "adv_price_ratio": 2.4})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportFastDict, bes_adjust_ratio_fast)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        expstr = "run bes adjust ratio support"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        
        expstr = "find cmatch[700], userid[1], tu[1288_tu_id], ftype[1] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "cpm_ratio[4.0], sort_ratio[3.0], price_ratio[3.1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        
        expstr = "find cmatch[700], userid[2], app_sid[1288_appsid], ftype[2] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "cpm_ratio[4.1], sort_ratio[3.5], price_ratio[3.4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        
        expstr = "find cmatch[700], userid[4], bes_level[4], ftype[4] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "cpm_ratio[3.1], sort_ratio[2.5], price_ratio[2.4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        
    def test_bes_adjust_ratio_3_dim_with_fast_change(self):
        """use 3 dim to search with fast change"""
        confdict = {
            "DYNC_bes_adjust_ratio_support_fast_change":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":1, "key_2":"1288_tu_id", "ad_lib_src":1,
            "ad_cpm_ratio": 3.0, "adv_sort_ratio": 2.0, "adv_price_ratio": 2.1})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":2, "key_2":"1288_appsid", "ad_lib_src":2,
            "ad_cpm_ratio": 3.1, "adv_sort_ratio": 2.5, "adv_price_ratio": 2.4})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":4, "key_2":"4", "ad_lib_src":4,
            "ad_cpm_ratio": 2.1, "adv_sort_ratio": 1.5, "adv_price_ratio": 1.4})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)
        
        bes_adjust_ratio_fast = BesAdjustRatioSupportFastDict()
        bes_adjust_ratio_fast.append(**{"cmatch": 700, "key_1":1, "key_2":"1288_tu_id", "ad_lib_src":1,
            "ad_cpm_ratio": 4.0, "adv_sort_ratio": 3.0, "adv_price_ratio": 3.1})
        bes_adjust_ratio_fast.append(**{"cmatch": 700, "key_1":2, "key_2":"1288_appsid", "ad_lib_src":2,
            "ad_cpm_ratio": 4.1, "adv_sort_ratio": 3.5, "adv_price_ratio": 3.4})
        bes_adjust_ratio_fast.append(**{"cmatch": 700, "key_1":4, "key_2":"4", "ad_lib_src":4,
             "ad_cpm_ratio": 3.1, "adv_sort_ratio": 2.5, "adv_price_ratio": 2.4})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportFastDict, bes_adjust_ratio_fast)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        expstr = "run bes adjust ratio support"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        
        expstr = "find cmatch[700], userid[1], tu[1288_tu_id], ftype[1] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "cpm_ratio[4.0], sort_ratio[3.0], price_ratio[3.1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        
        expstr = "find cmatch[700], userid[2], app_sid[1288_appsid], ftype[2] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "cpm_ratio[4.1], sort_ratio[3.5], price_ratio[3.4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        
        expstr = "find cmatch[700], userid[4], bes_level[4], ftype[4] in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "cpm_ratio[3.1], sort_ratio[2.5], price_ratio[2.4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
