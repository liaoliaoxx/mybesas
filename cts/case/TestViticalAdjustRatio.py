#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: chenzhen19
@copyright: Baidu Inc
@date: 2022.03.16
"""
from lib.feedasmodule.feedas_import import *
import time

class TestViticalAdjustRatioCase(FeedAsCase):
    """
    adjust vitical ratio
    """

    OWNER = "chenzhen19"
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
            }
        self.t.feedas.setConfsValue("switches", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":1, "unit_id": 11, "idea_id": 1, "ad_lib_src": 1},
                  {"user_id":2, "unit_id": 22, "idea_id": 2, "ad_lib_src": 2},
                  {"user_id":3, "unit_id": 33, "idea_id": 3, "ad_lib_src": 3},
                  {"user_id":4, "unit_id": 44, "idea_id": 4, "ad_lib_src": 4}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1]."\
                                        "stra_desc[name=data_prepare]."\
                                        "plugin_desc[plugin_name=set_status]."\
                                        "plugin_params.is_use_vitical_adjust_ratio_support_dict", 1)
       
    def test_vitical_adjust_ratio_by_userid_and_unitid(self):
        """use userid and unitid to search"""
           
        vitical_adjust_ratio_dict = ViticalAdjustRatioSupportDict()
        vitical_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":1, "ad_cpm_ratio": 3.0, 
                                        "adv_sort_ratio": 2.0, "adv_price_ratio": 2.1})
        vitical_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":22, "ad_cpm_ratio":3.1, 
                                        "adv_sort_ratio": 2.5, "adv_price_ratio": 2.4})
        vitical_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":4, "ad_cpm_ratio": 2.1, 
                                        "adv_sort_ratio": 1.5, "adv_price_ratio": 1.4})
        self.t.feedas.setReloadFile(ViticalAdjustRatioSupportDict, vitical_adjust_ratio_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        expstr = "Start setting vitical adjust support ratio"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "run vitical adjust ratio support"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], userid[1] in vitical_adjust_ratio_support_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], unitid[22] in vitical_adjust_ratio_support_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "find cmatch[700], userid[4] in vitical_adjust_ratio_support_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        expstr = "cpm_ratio[2.1], sort_ratio[1.5], price_ratio[1.4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(expstr))
        
