#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wangjingwen02
@copyright: Baidu Inc
@date: 2017.11.08
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesSkipAddWd(FeedAsCase):
    """
    测试bes流量跳过添加并行计费标识
    """
    OWNER = "wangjingwen02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        confdict = {
                    "DYNC_use_adrest":"1",
                    "DYNC_adrest_log":"1",
                    "DYNC_move_downgrade_to_filter":"0",
                    "DYNC_component_mt": "1",
                    "DYNC_feedproxy_switch": "1",
                    "DYNC_update_newstyle_mt_filter":"1",
                    "DYNC_add_mt_whitelist_new":"0"}
        self.t.feedas.setConfsValue("switches", **confdict)

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"cpc_anti_ck\",\"value\":\"1\"},"
                "{\"key\":\"fc_mt_whitelist_new\",\"value_list\":["
                "{\"key\":\"mt_id_1\",\"value\":\"3176,16548\"},"
                "{\"key\":\"mt_id_2\",\"value\":\"16548\"}"
            "]}]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
                        "wbwsver:IE_explorer;wosver:windows;wbwsid:800;"
                        "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set strategy_plugin.conf
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1288].stra_desc[name=dedup].plugin_desc[plugin_name=dedup_proc].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1288].stra_desc[name=filter].plugin_desc[plugin_name=thr_filter].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1288].stra_desc[name=filter].plugin_desc[plugin_name=blacklist_status_filter].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"
            ".plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
            "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 7)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=43].stra_desc[name=filter].plugin_desc[plugin_name=newstyle_mt_filter].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1288].stra_desc[name=truncate]"
            ".plugin_desc[plugin_name=default_show_control].alive", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "newstyle_solutionid_srcids", 1288)
        self.t.feedas.ModifyConfByCfmod("global_params", "newstyle_from_dict_srcids", 1288)
        mt_group_size_info_dict = MtGroupSizeInfo()
        mt_group_size_info_dict.append(**{"mt_id":"16548", "pic_info":"[\t1140\t640\t400\t200\t]"})
        mt_group_size_info_dict.append(**{"mt_id":"3176", "pic_info":"[\t600\t300\t400\t200\t]"})
        self.t.feedas.setReloadFile(MtGroupSizeInfo, mt_group_size_info_dict)
