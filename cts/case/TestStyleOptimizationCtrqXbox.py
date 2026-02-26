#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: gaoyuan28
@copyright: Baidu Inc
@date: 2022.06.29
"""
from lib.feedasmodule.feedas_import import *

class TestStyleOptimizationCtrqXbox(FeedAsCase):
    """
    test request style_optimizaiton_ctrq xbox
    """
    OWNER = "gaoyuan28"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common configuration can be written here"""

        confdict = {
                    "DYNC_component_mt":"1",
                    "DYNC_enable_novel_bid_layer":"1",
                    "DYNC_calc_ad_cpm": "1",
                    "DYNC_ad_cpm_layer_fix": "1",
                    "DYNC_novel_bid_layer_new": "1",
                    "DYNC_get_pic_size_from_feedbs_res":"1",
                    "DYNC_add_bes_ad_cpm_log":"1",
                    "DYNC_is_set_bes_ori_ad_cpm_asp":"1",
                    "DYNC_is_set_ad_cpm_ratio_notice":"1",
                    "DYNC_adjust_ad_cpm_cmatch_user_id":"1",
                    "DYNC_is_add_bes_novel_price_tag":"1",
                    "DYNC_add_style_candidates":"1",
                    "DYNC_enable_req_style_optimization_xbox":"1",
                    "DYNC_enable_style_optimization_log":"1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)


        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", 5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", \
                1288)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", \
                6)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                 "gid_conf[gid=43].stra_desc[name=data_prepare]" \
                 ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                 "gid_conf[gid=43].stra_desc[name=data_prepare]" \
                 ".plugin_desc[plugin_name=set_status].alive", 1)

    def test_style_optimization_ctrq_xbox(self):
        """test request style_optimization_ctrq xbox"""
        
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[180,200,300,400],'ratio':0.95}\"},"\
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3176"},' \
                             '{"key":"mt_id_2", "value":"3176"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'

        style_candidates = '{"template_candidates" : [{"template_id":"test_temp_id1",' \
                             '"template_type":1, "slot_candidates":[{"slot_id":"test_slot_id1",' \
                             '"plugin_candidates":[{"plugin_id": "test_plugin_id1",' \
                             '"plugin_param_candidates":[{"name":"param_name1", "val":["0.1","0.2","0.3"]},' \
                             '{"name":"param_name2", "val":["1","2","3"]}]}, {"plugin_id":"test_plugin_id2",' \
                             '"plugin_param_candidates":[{"name":"param_name1", "val":["0.01","0.02","0.03"]},' \
                             '{"name":"param_name2", "val":["10","20","30"]}]}]},{"slot_id":"test_slot_id2",' \
                             '"plugin_candidates":[{"plugin_id": "test_plugin_id3",' \
                             '"plugin_param_candidates":[{"name":"param_name3", "val":["0.1","0.2","0.3"]},' \
                             '{"name":"param_name4", "val":["1","2","3"]}]},{"plugin_id": "test_plugin_id4",' \
                             '"plugin_param_candidates":[{"name":"param_name5", "val":["0.01","0.02","0.03"]},' \
                             '{"name":"param_name6", "val":["10","20","30"]}]}]}]},{"template_id":"test_temp_id2",' \
                             '"template_type":2,"legal_plugins":[{"plugin_id":"test_legal_plugin_id1",' \
                             '"legal_params":[{"name":"legal_param1","val":["800"]},{"name":"legal_param2",' \
                             '"val":["300"]}]}], "slot_candidates":[{"slot_id":"test_slot_id1", ' \
                             '"plugin_candidates":[{"plugin_id": "test_plugin_id1", ' \
                             '"plugin_param_candidates":[{"name":"param_name1", "val":["0.1","0.2","0.3"]}, ' \
                             '{"name":"param_name2", "val":["1","2","3"]}]}, {"plugin_id":"test_plugin_id2",' \
                             '"plugin_param_candidates":[{"name":"param_name1", "val":["0.01","0.02","0.03"]}, ' \
                             '{"name":"param_name2", "val":["10","20","30"]}]}]},{"slot_id":"test_slot_id2", ' \
                             '"plugin_candidates":[{"plugin_id": "test_plugin_id3", ' \
                             '"plugin_param_candidates":[{"name":"param_name3", "val":["0.1","0.2","0.3"]},' \
                             '{"name":"param_name4", "val":["1","2","3"]}]},{"plugin_id": "test_plugin_id4", ' \
                             '"legal_params":[{"name":"legal_param3","val":["100","300"]},{"name":"legal_param4", ' \
                             '"val":["200"]}],"plugin_param_candidates":[{"name":"param_name5", ' \
                             '"val":["0.01","0.02","0.03"]},{"name":"param_name6", "val":["10","20","30"]}]}]}]}]}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16538\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[0,100,200,300],'ratio':0.55}\"},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "style_candidates":style_candidates,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'width':370, 'height':245, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16538, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 16538, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        style_optimization_ctrq_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.01"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.02"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.03"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.015"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "ctrq":"0.07"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "ctrq":"0.01"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "ctrq":"0.04"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "ctrq":"0.015"
                }
            }
        ]

        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setStyleOptimizaitonCtrq_MapperData(len(style_optimization_ctrq_data), style_optimization_ctrq_data)
        self.t.xboxstub.setMapper(mapperdata1)
        
        self.t.feedas.ModifyConfByCfmod("global_params", "enable_style_optimzation_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_style_optimzation_to_proxy", "1")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "tianlu style_candidates:"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "do req_style_optimization_xbox in style process"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "style_optimization_ctrq_xbox_table_name:style-optimization-ctrq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "CalStyleCombination limit size is [50], real output size is [4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad[1] add style_opti_ctrq_xbox_key success" \
                    "[1288_tu-1-test_temp_id1^Atest_plugin_id1^Btest_plugin_id3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad[2] add style_opti_ctrq_xbox_key success" \
                    "[1288_tu-2-test_temp_id2^Atest_plugin_id2^Btest_plugin_id4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ideaid[1] xbox get style_optimization_template_res" \
                    " is [test_temp_id1^Atest_plugin_id2^Btest_plugin_id3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ideaid[2] random get style_optimization_template_res is"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv idea_id[1] set_style_optimization_res is"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_extra_info_pb set template_optimize_result[test_temp_id1], adv[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_extra_info_pb set template_optimize_result[test_temp_id2], adv[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "as_general_trans_info add style_optimizaiton_template_video_candidates" \
                    " [test_temp_id2^Atest_plugin_id1^Btest_plugin_id3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "as_general_trans_info add style_optimizaiton_template_pic_candidates" \
                    " [test_temp_id1^Atest_plugin_id1^Btest_plugin_id3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans enable_style_optimzation_to_proxy [1] to feedproxy"

    def test_style_optimization_ctrq_xbox2(self):
        """test request style_optimization_ctrq xbox"""
        
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[180,200,300,400],'ratio':0.95}\"},"\
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3176"},' \
                             '{"key":"mt_id_2", "value":"3176"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'

        style_candidates = '{"template_candidates" : [{"template_id":"test_temp_id1",' \
                             '"template_type":1, "slot_candidates":[{"slot_id":"test_slot_id1",' \
                             '"plugin_candidates":[{"plugin_id": "test_plugin_id1",' \
                             '"plugin_param_candidates":[{"name":"param_name1", "val":["0.1","0.2","0.3"]},' \
                             '{"name":"param_name2", "val":["1","2","3"]}]}, {"plugin_id":"test_plugin_id2",' \
                             '"plugin_param_candidates":[{"name":"param_name1", "val":["0.01","0.02","0.03"]},' \
                             '{"name":"param_name2", "val":["10","20","30"]}]}]},{"slot_id":"test_slot_id2",' \
                             '"plugin_candidates":[{"plugin_id": "test_plugin_id3",' \
                             '"plugin_param_candidates":[{"name":"param_name3", "val":["0.1","0.2","0.3"]},' \
                             '{"name":"param_name4", "val":["1","2","3"]}]},{"plugin_id": "test_plugin_id4",' \
                             '"plugin_param_candidates":[{"name":"param_name5", "val":["0.01","0.02","0.03"]},' \
                             '{"name":"param_name6", "val":["10","20","30"]}]}]}]},{"template_id":"test_temp_id2",' \
                             '"template_type":2,"legal_plugins":[{"plugin_id":"test_legal_plugin_id1",' \
                             '"legal_params":[{"name":"legal_param1","val":["800"]},{"name":"legal_param2",' \
                             '"val":["300"]}]}], "slot_candidates":[{"slot_id":"test_slot_id1", ' \
                             '"plugin_candidates":[{"plugin_id": "test_plugin_id1", ' \
                             '"plugin_param_candidates":[{"name":"param_name1", "val":["0.1","0.2","0.3"]}, ' \
                             '{"name":"param_name2", "val":["1","2","3"]}]}, {"plugin_id":"test_plugin_id2",' \
                             '"plugin_param_candidates":[{"name":"param_name1", "val":["0.01","0.02","0.03"]}, ' \
                             '{"name":"param_name2", "val":["10","20","30"]}]}]},{"slot_id":"test_slot_id2", ' \
                             '"plugin_candidates":[{"plugin_id": "test_plugin_id3", ' \
                             '"plugin_param_candidates":[{"name":"param_name3", "val":["0.1","0.2","0.3"]},' \
                             '{"name":"param_name4", "val":["1","2","3"]}]},{"plugin_id": "test_plugin_id4", ' \
                             '"legal_params":[{"name":"legal_param3","val":["100","300"]},{"name":"legal_param4", ' \
                             '"val":["200"]}],"plugin_param_candidates":[{"name":"param_name5", ' \
                             '"val":["0.01","0.02","0.03"]},{"name":"param_name6", "val":["10","20","30"]}]}]}]}]}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16538\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[0,100,200,300],'ratio':0.55}\"},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "style_candidates":style_candidates,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'width':370, 'height':245, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16538, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 16538, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        style_optimization_ctrq_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.01"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.02"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.03"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.015"
                }
            }
        ]

        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setStyleOptimizaitonCtrq_MapperData(len(style_optimization_ctrq_data), style_optimization_ctrq_data)
        self.t.xboxstub.setMapper(mapperdata1)

        self.t.feedas.ModifyConfByCfmod("global_params", "style_optimization_candidates_max_nums", "3")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "tianlu style_candidates:"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "do req_style_optimization_xbox in style process"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "CalStyleCombination limit size is [3], real output size is [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "style_optimization_ctrq_xbox_table_name:style-optimization-ctrq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad[1] add style_opti_ctrq_xbox_key success" \
                    "[1288_tu-1-test_temp_id1^Atest_plugin_id1^B"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad[2] add style_opti_ctrq_xbox_key success" \
                    "[1288_tu-2-test_temp_id2^Atest_plugin_id2^B"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ideaid[1] xbox get style_optimization_template_res" \
                    " is [test_temp_id1^Atest_plugin_id2^B"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ideaid[2] xbox get style_optimization_template_res" \
                    " is [test_temp_id2^Atest_plugin_id1^B"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv idea_id[1] set_style_optimization_res is"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_extra_info_pb set template_optimize_result[test_temp_id1], adv[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_extra_info_pb set template_optimize_result[test_temp_id2], adv[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_style_optimization_ctrq_xbox3(self):
        """test request style_optimization_ctrq xbox"""
        
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[180,200,300,400],'ratio':0.95}\"},"\
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3176"},' \
                             '{"key":"mt_id_2", "value":"3176"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'

        style_candidates = '{"template_candidates" : [{"template_id":"test_temp_id2","child_template_groups":[{"child_template_group_id":"c_t_g1", "child_template_candidates":[{"child_template_id":"c_t_id1","slot_candidates":[{"slot_id":"s_id1","plugin_candidates":[{"plugin_id":"p_id1","plugin_param_candidates":[{"name":"name1","val":["7","8","9"]}]}]},{"slot_id":"s_id2","plugin_candidates":[{"plugin_id":"p_id2","plugin_param_candidates":[{"name":"name1","val":["4","5","6"]}]}]}]}]},{"child_template_group_id":"c_t_g2","child_template_candidates":[{"child_template_id":"c_t_id2","slot_candidates":[{"slot_id":"s_id1","plugin_candidates":[{"plugin_id":"p_id1","plugin_param_candidates":[{"name":"name1","val":["7","8","9"]}]}]}]},{"child_template_id":"c_t_id3","slot_candidates":[{"slot_id":"s_id1","plugin_candidates":[{"plugin_id":"p_id1","plugin_param_candidates":[{"name":"name1","val":["7","8","9"]}]}]}]}]}],"template_type":2, "slot_candidates":[{"slot_id":"test_slot_id1", "plugin_candidates":[{"plugin_id": "test_plugin_id1", "plugin_param_candidates":[{"name":"param_name1", "val":["0.1","0.2","0.3"]}]}]},{"slot_id":"test_slot_id2", "plugin_candidates":[{"plugin_id": "test_plugin_id3", "plugin_param_candidates":[{"name":"param_name3", "val":["0.1","0.2","0.3"]}]}]}]}]}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16538\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[0,100,200,300],'ratio':0.55}\"},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "style_candidates":style_candidates,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'width':370, 'height':245, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "general_trans_info":{'style_optimizaiton_result':1}, \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16538, \
                "general_trans_info":{'style_optimizaiton_result':0}, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 16538, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        style_optimization_ctrq_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.01"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.02"
                }
            },
        ]

        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setStyleOptimizaitonCtrq_MapperData(len(style_optimization_ctrq_data), style_optimization_ctrq_data)
        self.t.xboxstub.setMapper(mapperdata1)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_style_optimizaiton_support_rewardvideo", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "enable_style_optimzation_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "enable_style_optimizaiton_support_rewardvideo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_use_bs_style_optimize_result", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_style_optimzation_to_proxy", "1")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "style_optimizaiton_template_pic_vec add [2] candidates, template_type is [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "as_general_trans_info add style_optimizaiton_template_pic_candidates" \
            " [test_temp_id2^Ac_t_id1^Cp_id1^Dp_id2^Bc_t_id2^Cp_id1^Btest_plugin_id1^Btest_plugin_id3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "as_general_trans_info add style_optimization_template_typpe_total_vec [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur ideaid [1], style_optimization_template_res is" \
            " [test_temp_id2^Ac_t_id1^Cp_id1^Dp_id2^Bc_t_id3^Cp_id1^Btest_plugin_id1^Btest_plugin_id3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_style_optimization_ctrq_xbox4(self):
        """test request style_optimization_ctrq xbox"""
        
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[180,200,300,400],'ratio':0.95}\"},"\
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3176"},' \
                             '{"key":"mt_id_2", "value":"3176"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'

        style_candidates = '{"template_candidates" : [{"template_id":"test_temp_id1",' \
                             '"template_type":1, "slot_candidates":[{"slot_id":"test_slot_id1",' \
                             '"plugin_candidates":[{"plugin_id": "test_plugin_id1",' \
                             '"plugin_param_candidates":[{"name":"param_name1", "val":["0.1","0.2","0.3"]},' \
                             '{"name":"param_name2", "val":["1","2","3"]}]}, {"plugin_id":"test_plugin_id2",' \
                             '"plugin_param_candidates":[{"name":"param_name1", "val":["0.01","0.02","0.03"]},' \
                             '{"name":"param_name2", "val":["10","20","30"]}]}]},{"slot_id":"test_slot_id2",' \
                             '"plugin_candidates":[{"plugin_id": "test_plugin_id3",' \
                             '"plugin_param_candidates":[{"name":"param_name3", "val":["0.1","0.2","0.3"]},' \
                             '{"name":"param_name4", "val":["1","2","3"]}]},{"plugin_id": "test_plugin_id4",' \
                             '"plugin_param_candidates":[{"name":"param_name5", "val":["0.01","0.02","0.03"]},' \
                             '{"name":"param_name6", "val":["10","20","30"]}]}]}]},{"template_id":"test_temp_id2",' \
                             '"template_type":2,"legal_plugins":[{"plugin_id":"test_legal_plugin_id1",' \
                             '"legal_params":[{"name":"legal_param1","val":["800"]},{"name":"legal_param2",' \
                             '"val":["300"]}]}], "slot_candidates":[{"slot_id":"test_slot_id1", ' \
                             '"plugin_candidates":[{"plugin_id": "test_plugin_id1", ' \
                             '"plugin_param_candidates":[{"name":"param_name1", "val":["0.1","0.2","0.3"]}, ' \
                             '{"name":"param_name2", "val":["1","2","3"]}]}, {"plugin_id":"test_plugin_id2",' \
                             '"plugin_param_candidates":[{"name":"param_name1", "val":["0.01","0.02","0.03"]}, ' \
                             '{"name":"param_name2", "val":["10","20","30"]}]}]},{"slot_id":"test_slot_id2", ' \
                             '"plugin_candidates":[{"plugin_id": "test_plugin_id3", ' \
                             '"plugin_param_candidates":[{"name":"param_name3", "val":["0.1","0.2","0.3"]},' \
                             '{"name":"param_name4", "val":["1","2","3"]}]},{"plugin_id": "test_plugin_id4", ' \
                             '"legal_params":[{"name":"legal_param3","val":["100","300"]},{"name":"legal_param4", ' \
                             '"val":["200"]}],"plugin_param_candidates":[{"name":"param_name5", ' \
                             '"val":["0.01","0.02","0.03"]},{"name":"param_name6", "val":["10","20","30"]}]}]}]}]}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16538\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[0,100,200,300],'ratio':0.55}\"},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "style_candidates":style_candidates,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'width':370, 'height':245, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "general_trans_info":{'style_optimizaiton_result':1}, \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16538, \
                "general_trans_info":{'style_optimizaiton_result':0}, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 16538, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        style_optimization_ctrq_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.01"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.02"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.03"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.015"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "ctrq":"0.07"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "ctrq":"0.01"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "ctrq":"0.04"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "ctrq":"0.015"
                }
            }
        ]

        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setStyleOptimizaitonCtrq_MapperData(len(style_optimization_ctrq_data), style_optimization_ctrq_data)
        self.t.xboxstub.setMapper(mapperdata1)
        
        self.t.feedas.ModifyConfByCfmod("global_params", "enable_style_optimzation_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_use_bs_style_optimize_result", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_style_optimzation_to_proxy", "1")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "tianlu style_candidates:"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "do req_style_optimization_xbox in style process"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur pic ideaid [1]," \
            " style_optimization_template_res is [test_temp_id1^Atest_plugin_id1^Btest_plugin_id4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur video ideaid [2]," \
            " style_optimization_template_res is [test_temp_id2^Atest_plugin_id1^Btest_plugin_id3]"   
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_style_optimization_ctrq_xbox5(self):
        """test request style_optimization_ctrq xbox"""
        
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[180,200,300,400],'ratio':0.95}\"},"\
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3176"},' \
                             '{"key":"mt_id_2", "value":"3176"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'

        style_candidates = '{"template_candidates" : [{"template_id":"test_temp_id2","child_template_groups":[{"child_template_group_id":"c_t_g1", "child_template_candidates":[{"child_template_id":"c_t_id1","slot_candidates":[{"slot_id":"s_id1","plugin_candidates":[{"plugin_id":"p_id1","plugin_param_candidates":[{"name":"name1","val":["7","8","9"]}]}]},{"slot_id":"s_id2","plugin_candidates":[{"plugin_id":"p_id2","plugin_param_candidates":[{"name":"name1","val":["4","5","6"]}]}]}]}]},{"child_template_group_id":"c_t_g2","child_template_candidates":[{"child_template_id":"c_t_id2","slot_candidates":[{"slot_id":"s_id1","plugin_candidates":[{"plugin_id":"p_id1","plugin_param_candidates":[{"name":"name1","val":["7","8","9"]}]}]}]},{"child_template_id":"c_t_id3","slot_candidates":[{"slot_id":"s_id1","plugin_candidates":[{"plugin_id":"p_id1","plugin_param_candidates":[{"name":"name1","val":["7","8","9"]}]}]}]}]}],"template_type":2, "slot_candidates":[{"slot_id":"test_slot_id1", "plugin_candidates":[{"plugin_id": "test_plugin_id1", "plugin_param_candidates":[{"name":"param_name1", "val":["0.1","0.2","0.3"]}]}]},{"slot_id":"test_slot_id2", "plugin_candidates":[{"plugin_id": "test_plugin_id3", "plugin_param_candidates":[{"name":"param_name3", "val":["0.1","0.2","0.3"]}]}]}]}]}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16538\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[0,100,200,300],'ratio':0.55}\"},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "style_candidates":style_candidates,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'width':370, 'height':245, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "general_trans_info":{'style_optimizaiton_result':1}, \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16538, \
                "general_trans_info":{'style_optimizaiton_result':0}, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 16538, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        style_optimization_ctrq_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.01"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "ctrq":"0.02"
                }
            },
        ]

        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setStyleOptimizaitonCtrq_MapperData(len(style_optimization_ctrq_data), style_optimization_ctrq_data)
        self.t.xboxstub.setMapper(mapperdata1)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_style_optimizaiton_support_rewardvideo", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_style_optimizaiton_support_rewardvideo_feasign", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "enable_style_optimzation_to_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "enable_style_optimizaiton_support_rewardvideo", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "enable_style_optimizaiton_support_rewardvideo_feasign", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_use_bs_style_optimize_result", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_style_optimzation_to_proxy", "1")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "style_optimizaiton_template_pic_vec add [2] candidates, template_type is [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "as_general_trans_info add style_optimizaiton_template_pic_candidates" \
            " [test_temp_id2^Ac_t_id1^Cp_id1^Dp_id2^Bc_t_id2^Cp_id1^Btest_plugin_id1^Btest_plugin_id3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "as_general_trans_info add style_optimization_template_typpe_total_vec [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cur ideaid [1], style_optimization_template_res is" \
            " [test_temp_id2^Ac_t_id1^Cp_id1^Dp_id2^Bc_t_id3^Cp_id1^Btest_plugin_id1^Btest_plugin_id3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "as_general_trans_info add style_optimizaiton_template_pic_candidates" \
            " [test_temp_id2^Ac_t_id1^Cp_id1^Dp_id2^Bc_t_id3^Cp_id1^Btest_plugin_id1^Btest_plugin_id3],"\
            " as_general_trans_info add style_optimizaiton_template_pic_candidates_feasign"\
            " [10098209812622802131]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans enable_style_optimizaiton_support_rewardvideo_feasign [1] to feedproxy"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "slot_style_candidate_id [9999]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
