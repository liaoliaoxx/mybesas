#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: liupeisen
@copyright: Baidu Inc
@date: 2021.04.07
"""

from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue, AssertFalse
from lib.feedasmodule.feedas_import import FeedAsXboxStubData
from lib.feedasmodule.reloadfile.bes_tu_to_min_cpm_dict import BesTuToMinCpmDict

class TestBesMinCpmByRatio(FeedAsCase):
    """
    bes splice open screen
    """
    OWNER = "liupeisen"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common configuration can be written here"""
        # switches
        confdict = {
            "DYNC_mt_mulit_size_info":"1",
            "DYNC_add_mt_whitelist_new":"1",
            "DYNC_enable_bes_adjust_mt_info":"1",
            "DYNC_component_mt":"1",
            "DYNC_bes_mt_transform_xbox":"1",
            "DYNC_magic_is_open":"1",
            "DYNC_pic3_transform_part_flow":"1",
            "DYNC_bes_mt_transform_type_flag":"1",
            "DYNC_bes_mt_transform_xbox_fix":"1",
            "DYNC_bes_vivo_mt_support":"1",
            "DYNC_bes_mt_trans_update":"1",
            "DYNC_bes_pic_size_fix":"1",
            "DYNC_oppo_mt_support":"1",
            "DYNC_enable_imageuserq":"1",
            "DYNC_bes_tu_request_userq":"1",
            "DYNC_get_pic_size_from_feedbs_res":"1",
            "DYNC_enable_bes_min_cpm_ratio":"1",
            "DYNC_enable_bes_tu_type_asp_log":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        confdict = {
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":3,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"min_cpm\", \"value\":\"50\"}]}",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", 5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=truncate]."
                "plugin_desc[plugin_name=default_show_control].alive", 1)


    def test_1(self):
        """min_cpm 使用字典 min_cpm"""

        bes_tu_to_min_cpm_dict = BesTuToMinCpmDict()
        bes_tu_to_min_cpm_dict.append(**{"tu": "1288_tu", "min_cpm":"100"})
        self.t.feedas.setReloadFile(BesTuToMinCpmDict, bes_tu_to_min_cpm_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes_tu_to_min_cpm_dict->min_cpm[100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "tu[1288_tu] corresponding flow_type[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "im_res_print:bes_tu_type[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_mincpm_adjust_ratio_dict_ptr->min_cpm[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "min_cpm[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
