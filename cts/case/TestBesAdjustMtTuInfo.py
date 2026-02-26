#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: chendongdong02
@copyright: Baidu Inc
@date: 2020.03.05
"""

from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue, AssertFalse
from lib.feedasmodule.feedas_import import BesTuMtInfoDict
from lib.feedasmodule.feedas_import import BesTuImageTypeDict
from lib.feedasmodule.feedas_import import BesMtTransformTuBlackDict
from lib.feedasmodule.feedas_import import FeedAsXboxStubData

class TestBesSpliceOpenScreen(FeedAsCase):
    """
    bes splice open screen
    """
    OWNER = "chendongdong02"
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
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_mt_transform_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", 5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=truncate]."
                "plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=bes_mt_transform_prepare].alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=filter]."
                        "plugin_desc[plugin_name=bes_mt_transform_filter].alive", "1")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=user_embedding_phase].models[model_name=feeddnnimageq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=user_embedding_phase].models[model_name=feeddnnimageq]"
                ".predict_condition", "imageuserq_condition")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_tu_imageuserq_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "imageuserq_srcids", "1288,1251")

    def test_mt_group_is_empty(self):
        """mt group is empty"""
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"mt_group\", \"value\":\"\"}]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "mt group is empty"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_mt_info_1(self):
        """do not find in dict"""
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]},\
            {'mt':'3176','size_group':[{'width':'640','height':'320'}]},\
            {'mt':'3177','size_group':[{'width':'640','height':'320'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"1280\"},"
            "{\"key\":\"pic_height\", \"value\":\"720\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        bes_tu_mt_info_dict = BesTuMtInfoDict()
        bes_tu_mt_info_dict.append(**{"src_id":"1288", "tu": "test_tu", "mt_size_info":"[\t3176\t0\t0\t]"})
        self.t.feedas.setReloadFile(BesTuMtInfoDict, bes_tu_mt_info_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "do not find in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_mt_info_2(self):
        """find in dict"""
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]},\
            {'mt':'3176','size_group':[{'width':'640','height':'320'}]},\
            {'mt':'3177','size_group':[{'width':'640','height':'320'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"1280\"},"
            "{\"key\":\"pic_height\", \"value\":\"720\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        bes_tu_mt_info_dict = BesTuMtInfoDict()
        bes_tu_mt_info_dict.append(**{"src_id":"1288", "tu": "1288_tu", "mt_size_info":
            "[\t3176\t0\t0\t16515\t640\t960\t3177\t0\t0\t]"})
        self.t.feedas.setReloadFile(BesTuMtInfoDict, bes_tu_mt_info_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "add mt[3176] width[640], height[320]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "add mt[16515] width[640], height[960]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add mt[3177] width[640], height[320]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_wl_n=(3176|16515|3177|)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "mt_wl=(3176,16515,3177,)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "req_size=(3176|640|320,16515|640|960,3177|640|320,)"

    def test_mt_info_3(self):
        """part of mt_id find in dict"""
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]},\
            {'mt':'3176','size_group':[{'width':'640','height':'320'}]},\
            {'mt':'3177','size_group':[{'width':'640','height':'320'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"1280\"},"
            "{\"key\":\"pic_height\", \"value\":\"720\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_tu_imageuserq_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "imageuserq_srcids", "1288,1251")
        
        bes_tu_mt_info_dict = BesTuMtInfoDict()
        bes_tu_mt_info_dict.append(**{"src_id":"1288", "tu": "*", "mt_size_info":
            "[\t3176\t0\t0\t16515\t0\t0\t]"})
        self.t.feedas.setReloadFile(BesTuMtInfoDict, bes_tu_mt_info_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "add mt[3176] width[640], height[320]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "add mt[16515] width[640], height[320]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_wl_n=(3176|16515|)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "mt_wl=(3176,16515,)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "req_size=(3176|640|320,16515|640|320,)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "imageuserq_condition: imageuserq is need"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_mt_info_4(self):
        """mt in dict not in mt_group"""
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]},\
            {'mt':'3176','size_group':[{'width':'640','height':'320'}]},\
            {'mt':'3177','size_group':[{'width':'640','height':'320'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"1280\"},"
            "{\"key\":\"pic_height\", \"value\":\"720\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        bes_tu_mt_info_dict = BesTuMtInfoDict()
        bes_tu_mt_info_dict.append(**{"src_id":"1288", "tu": "*", "mt_size_info":
            "[\t3176\t600\t300\t16515\t600\t300\t16542\t0\t0\t]"})
        self.t.feedas.setReloadFile(BesTuMtInfoDict, bes_tu_mt_info_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "add mt[3176] width[600], height[300]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "add mt[16515] width[600], height[300]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "do not find mt[16542] in config"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_wl_n=(3176|16515|)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "mt_wl=(3176,16515,)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "req_size=(3176|600|300,16515|600|300,)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "src_id[1288] do not need to requset imageuserq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def test_mt_info_5(self):
        """test mt 18888 19888"""
        mt_group = "[{'mt':'16515','size_group':[{'width':'640','height':'320'}]},\
            {'mt':'3176','size_group':[{'width':'640','height':'320'}]},\
            {'mt':'3177','size_group':[{'width':'640','height':'320'}]}]"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"1280\"},"
            "{\"key\":\"pic_height\", \"value\":\"720\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        bes_tu_mt_info_dict = BesTuMtInfoDict()
        bes_tu_mt_info_dict.append(**{"src_id":"1288", "tu": "*", "mt_size_info":
            "[\t3176\t0\t0\t16515\t0\t0\t19888\t0\t0\t18888\t0\t0\t16515\t0\t0\t]"})
        self.t.feedas.setReloadFile(BesTuMtInfoDict, bes_tu_mt_info_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "program style mt[19888]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "program style mt[18888]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "add mt[19888] width[0], height[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add mt[18888] width[0], height[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_wl_n=(3176|16515|19888|18888|16515|)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "mt_wl=(3176,16515,19888,18888,16515,)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "req_size=(3176|640|320,16515|640|320,19888|0|0,18888|0|0,16515|640|320,)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "tu[1288_tu] request program idea"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "src_id[1288] need to requset imageuserq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
