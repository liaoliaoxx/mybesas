#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: chendongdong02
@copyright: Baidu Inc
@date: 2019.066.26
"""
from lib.feedasmodule.feedas_import import *

class TestBesMtMultiSizeInfo(FeedAsCase):
    """
    Test mt multi size info
    """
    OWNER = "chendongdong02"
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

    def test_parse_res_empty(self):
        """empty json"""
	
        mt_group = ""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"mt_group","value":"%s"} ]}' % (mt_group)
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
        confdict = {"DYNC_mt_mulit_size_info":"1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "parse mt mulit size info is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse res is empty"

    def test_mt_without_size(self):
        """test no size info"""
        mt_group = "[{'mt':'16515','size_group':[]}, \
                {'mt':'3177','size_group':[]}]"
	general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"mt_group","value":"%s"} ]}' % (mt_group)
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
        confdict = {"DYNC_mt_mulit_size_info":"1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "parse mt mulit size info is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "size info is empty"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_mt_size_in_config(self):
        """test size info in dict"""

        mt_group = "[{'mt':'16515','size_group':[{'width':'1140','height':'640'}, \
                {'width':'960','height':'640'}]}, \
                {'mt':'3177','size_group':[{'width':'960','height':'640'},\
                {'width':'600','height':'500'}]}, \
                {'mt':'3176','size_group':[{'width':'300','height':'200'},\
                {'width':'200','height':'100'}]} ]"
	general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"mt_group","value":"%s"} ]}' % (mt_group)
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
        confdict = {"DYNC_mt_mulit_size_info":"1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict)

        mt_group_size_info_dict = MtGroupSizeInfo()
        mt_group_size_info_dict.append(**{"mt_id":"16515", "pic_info":"[\t1140\t640\t960\t640\t]"})
        mt_group_size_info_dict.append(**{"mt_id":"3177", "pic_info":"[\t600\t300\t960\t640\t]"})
        mt_group_size_info_dict.append(**{"mt_id":"3176", "pic_info":"[\t200\t100\t]"})
        self.t.feedas.setReloadFile(MtGroupSizeInfo, mt_group_size_info_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "parse mt mulit size info is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "found mt_id[16515] pic size info in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[16515], width[1140], height[640]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[16515], width[960], height[640]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set mt_id[16515] width[1140] height[640]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[3177], width[960], height[640]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[3177], width[600], height[500]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set mt_id[3177] width[960] height[640]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[3176], width[200], height[100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set mt_id[3176] width[200] height[100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_mt_size_not_in_config(self):
        """test size info in dict"""

        mt_group = "[{'mt':'16515','size_group':[{'width':'1140','height':'640'}, \
                {'width':'960','height':'640'}]}, \
                {'mt':'3176','size_group':[{'width':'300','height':'200'},\
                {'width':'200','height':'100'}]}, \
                {'mt':'3177','size_group':[{'width':'300','height':'200'},\
                {'width':'200','height':'100'}]} ]"
	general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"mt_group","value":"%s"} ]}' % (mt_group)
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
        confdict = {"DYNC_mt_mulit_size_info":"1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict)

        mt_group_size_info_dict = MtGroupSizeInfo()
        mt_group_size_info_dict.append(**{"mt_id":"3176", "pic_info":"[\t600\t300\t400\t200\t]"})
        mt_group_size_info_dict.append(**{"mt_id":"16515", "pic_info":"[\t200\t100\t300\t200\t]"})
        self.t.feedas.setReloadFile(MtGroupSizeInfo, mt_group_size_info_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "parse mt mulit size info is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "found mt_id[16515] pic size info in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[16515] size is not in config"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[16515], width[1140], height[640]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set mt_id[16515] width[1140] height[640]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "found mt_id[3176] pic size info in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[3176] size is not in config"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[3176], width[300], height[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set mt_id[3176] width[300] height[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "find mt_id[3177] dict error"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[3177], width[300], height[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set mt_id[3177] width[300] height[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_mt_size_mix(self):
        """test size info in dict"""

        mt_group = "[{'mt':'16515','size_group':[{'width':'1140','height':'640'}, \
                {'width':'960','height':'640'}]}, \
                {'mt':'3176','size_group':[{'width':'300','height':'200'},\
                {'width':'200','height':'100'}]}, \
                {'mt':'3177','size_group':[{'width':'300','height':'200'},\
                {'width':'200','height':'100'}]} ]"
	general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"mt_group","value":"%s"} ]}' % (mt_group)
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
        confdict = {"DYNC_mt_mulit_size_info":"1",
                    "DYNC_add_mt_whitelist_new":"1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict)

        mt_group_size_info_dict = MtGroupSizeInfo()
        mt_group_size_info_dict.append(**{"mt_id":"16515", "pic_info":"[\t1140\t640\t400\t200\t]"})
        mt_group_size_info_dict.append(**{"mt_id":"3177", "pic_info":"[\t600\t300\t400\t200\t]"})
        self.t.feedas.setReloadFile(MtGroupSizeInfo, mt_group_size_info_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "parse mt mulit size info is on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add mt_whitelist mt_id[16515]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add mt_whitelist_new mt_id[16515]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "found mt_id[16515] pic size info in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[16515], width[1140], height[640]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set mt_id[16515] width[1140] height[640]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add mt_whitelist mt_id[3176]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add mt_whitelist_new mt_id[3176]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "find mt_id[3176] dict error"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[3176], width[300], height[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set mt_id[3176] width[300] height[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add mt_whitelist mt_id[3177]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add mt_whitelist_new mt_id[3177]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "found mt_id[3177] pic size info in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[3177] size is not in config"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_id[3177], width[300], height[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set mt_id[3177] width[300] height[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
