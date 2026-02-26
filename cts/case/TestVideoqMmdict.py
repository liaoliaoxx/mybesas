#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhuxiaojin
@copyright:Baidu Inc
@date: 2021.06.01
"""
from lib.feedasmodule.feedas_import import *
import time

class TestVideoqMmdictCase(FeedAsCase):
    """
    test videoq mmdict module
    """
    OWNER = "zhuxiaojin"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['testVideoqMmdict', 'testVideoqMmdictMaxnum']

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}"
                    "]}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"
            }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                "DYNC_enable_intentservice":"1",
                "DYNC_intentservice_entity":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        # tuappsid whitelist
        tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        tuappsid_whitelist_dict.append(**{"cmatch":700, "tu":"[\ttu1\ttu2\t]", "appsid": "[\tappdis1\tappsid2\t]"})
        self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)

    def testVideoqMmdict(self):
        """test VideoqMmdict"""
        curr_time = int(time.time()) - 20
        confdict = {
            "src_num": 1, "src_id_0": 1306, "req_num_0": 3, "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":[{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}]}]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
       
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].gid", 51)
        confdict = {"DYNC_enable_videoq_title_emb": "1",
                    "DYNC_move_videofeedasq": "1",
                    "DYNC_move_feedeplayq": "1",
                    "DYNC_enable_videofeedasq_feedeplayq": "1",
                    "DYNC_enable_videoq_mmdict": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", 
            "intentservice_realtime_ad_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params", 
            "realtime_ad_cmatch_whitelist", "669,687,675,689,545,719")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=videofeedasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=" \
                "videofeedasq].predict_condition", "default_no_condition")
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=videofeedasq].adv_list_name", "videoq")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=only_videofeedasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=videofeedasq_feedeplayq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=smallvideoasq_eplayq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=only_smallvideoasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "videofeedasq_srcids", "1244,1306")
        self.t.feedas.ModifyConfByCfmod("global_params", "smallvideoasq_srcids", "1306")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedeplayq_srcids", "1306")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=51].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=51].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_before_predictor].plugin_params.is_needed_eplayq", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=51].stra_desc[name=prepare].plugin_desc[plugin_name=" \
                "transfer_ratio].plugin_params.is_ctrq_as_eplayq", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=51].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=51].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=process_xbox_before_predictor]"
                ".alive", 1)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"ad_expose_list": [
                    {"cmatch": 719, "advs": [
                        {"ideaid": 9111, "unitid": 111, "is_click": True, 
                            "is_eplay": True, "play_time": 10, "video_time": 30,
                            "show_time": curr_time, "is_ctr_eplay": True},
                        {"ideaid": 9222, "unitid": 222, "is_click": False, 
                            "is_eplay": True, "play_time": 0, "video_time": 0,
                            "show_time": curr_time - 40, "is_ctr_eplay": True},
                        {"ideaid": 9223, "unitid": 333, "is_click": True, 
                            "is_eplay": True, "play_time": 0, "video_time": 0,
                            "show_time": curr_time, "is_ctr_eplay": False},
                        {"ideaid": 9225, "unitid": 444, "is_click": True, 
                            "is_eplay": True, "play_time": 0, "video_time": 0,
                            "show_time": 0, "is_ctr_eplay": True}
                    ], "pvs": []},
                    {"cmatch": 546, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True, 
                            "is_eplay": True, "play_time": 10, "video_time": 30}
                    ], "pvs": []},
                    {"cmatch": 669, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True, 
                            "is_eplay": False, "play_time": 0, "video_time": 30},
                        {"ideaid": 9555, "unitid": 555, "is_click": False, 
                            "is_eplay": True, "play_time": 10, "video_time": 30}
                    ], "pvs": []}]},
                    "intent_response": {"intent_vec_list": [
                        {"src_value_int": 9111, "vector": [1.0, 1.0, 1.0, 1.0, 1.0, 1.0]},
                        {"src_value_int": 9223, "vector": [2.0, 2.0, 2.0, 2.0, 2.0, 2.0]},
                        {"src_value_int": 9225, "vector": [3.0, 3.0, 3.0, 3.0, 3.0, 3.0]},
                    ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":666, "bid":4200, "ad_type":4, "mt_id": 123}]
        feedbsdata.setAd(len(update), update)
        results = [{"instance_error_no": 0, "instance_results": [
                        {"q_error_no": 0, "q_name": "videofeedasq",
                        "q": 0.5, "pv": 1, "is_pv_conf": False}]}]
        eplayq_results = [{"instance_error_no": 0, "instance_results": [
                     {"q_error_no": 0, "q_name": "feedeplayq", "q": 0.111, 
                      "pv": 1, "is_pv_conf": False}]}]
        xboxData1 = {
                "status": "0",
                "result_status": "0",
                "result": {
                    "title_mmdict": "123,333",
                    "video_mmdict": "444,333"}
                }
        xboxData2 = {
                "status": "0",
                "result_status": "0",
                "result": {
                    "title_mmdict": "123,333",
                    "video_mmdict": "444,333"}
                }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2, xboxData1, xboxData2, xboxData2]
        mapperdata.setVideoqMmdict_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
        self.t.new_predictor_stub.setOnlySmallvideoasqData(results)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()    
        exp_str = "parse videoq_embdict, dict nums[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse_videoq_advs success  clknum[2] eplaynum[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse videoq emb_response clknums[2] eplaynums[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "videoq user title embedding:[embedding: 2 embedding: 1 embedding: 3 embedding:"\
            " 3 embedding: 3 embedding: 3 embedding: 3 embedding: 3 embedding: 1 embedding: 1 embedding:"\
                " 1 embedding: 1 embedding: 1 embedding: 1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "videoq mmdict add ad xbox key [666] sucess"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "videoq mmdict add mmdict[444] to mmdict_eplayfeas"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "videoq_mmdict ideaid[666] extract title_mmdict result[123,333] sucess"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "videoq_mmdict ideaid[666] extract video_mmdict result[444,333] sucess"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_clk_mmdict [444,333]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_eplay_mmdict [444,333]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_video_mmdict[444,333]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "title_mmdict[123,333]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "predictor get_brand_clk_seq[9111,9223]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "predictor get_word_clk_seq[9111,9222]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    def testVideoqMmdictMaxnum(self):
        """test VideoqMmdict Maxnums"""
        curr_time = int(time.time()) - 20
        confdict = {
            "src_num": 1, "src_id_0": 1306, "req_num_0": 3, "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":[{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}]}]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
       
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].gid", 51)
        confdict = {"DYNC_enable_videoq_title_emb": "1",
                    "DYNC_move_videofeedasq": "1",
                    "DYNC_move_feedeplayq": "1",
                    "DYNC_enable_videofeedasq_feedeplayq": "1",
                    "DYNC_enable_videoq_mmdict": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", 
            "intentservice_realtime_ad_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params", 
            "realtime_ad_cmatch_whitelist", "669,687,675,689,545,719")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=videofeedasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=" \
                "videofeedasq].predict_condition", "default_no_condition")
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=videofeedasq].adv_list_name", "videoq")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=only_videofeedasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=videofeedasq_feedeplayq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=smallvideoasq_eplayq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=only_smallvideoasq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "videofeedasq_srcids", "1244,1306")
        self.t.feedas.ModifyConfByCfmod("global_params", "smallvideoasq_srcids", "1306")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedeplayq_srcids", "1306")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=51].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=51].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_before_predictor].plugin_params.is_needed_eplayq", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=51].stra_desc[name=prepare].plugin_desc[plugin_name=" \
                "transfer_ratio].plugin_params.is_ctrq_as_eplayq", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=51].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=51].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=process_xbox_before_predictor]"
                ".alive", 1)
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"ad_expose_list": [
                    {"cmatch": 719, "advs": [
                        {"ideaid": 9111, "unitid": 111, "is_click": True, 
                            "is_eplay": True, "play_time": 10, "video_time": 30,
                            "show_time": curr_time, "is_ctr_eplay": True},
                        {"ideaid": 9222, "unitid": 222, "is_click": False, 
                            "is_eplay": True, "play_time": 0, "video_time": 0,
                            "show_time": curr_time - 40, "is_ctr_eplay": True},
                        {"ideaid": 9223, "unitid": 333, "is_click": True, 
                            "is_eplay": True, "play_time": 0, "video_time": 0,
                            "show_time": curr_time, "is_ctr_eplay": False},
                        {"ideaid": 9225, "unitid": 444, "is_click": True, 
                            "is_eplay": True, "play_time": 0, "video_time": 0,
                            "show_time": 0, "is_ctr_eplay": True}
                    ], "pvs": []},
                    {"cmatch": 546, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True, 
                            "is_eplay": True, "play_time": 10, "video_time": 30}
                    ], "pvs": []},
                    {"cmatch": 669, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True, 
                            "is_eplay": False, "play_time": 0, "video_time": 30},
                        {"ideaid": 9555, "unitid": 555, "is_click": False, 
                            "is_eplay": True, "play_time": 10, "video_time": 30}
                    ], "pvs": []}]},
                    "intent_response": {"intent_vec_list": [
                        {"src_value_int": 9111, "vector": [1.0, 1.0, 1.0, 1.0, 1.0, 1.0]},
                        {"src_value_int": 9223, "vector": [2.0, 2.0, 2.0, 2.0, 2.0, 2.0]},
                        {"src_value_int": 9225, "vector": [3.0, 3.0, 3.0, 3.0, 3.0, 3.0]},
                    ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":666, "bid":4200, "ad_type":4, "mt_id": 123}]
        feedbsdata.setAd(len(update), update)
        results = [{"instance_error_no": 0, "instance_results": [
                        {"q_error_no": 0, "q_name": "videofeedasq",
                        "q": 0.5, "pv": 1, "is_pv_conf": False}]}]
        eplayq_results = [{"instance_error_no": 0, "instance_results": [
                     {"q_error_no": 0, "q_name": "feedeplayq", "q": 0.111, 
                      "pv": 1, "is_pv_conf": False}]}]
        xboxData1 = {
                "status": "0",
                "result_status": "0",
                "result": {
                    "title_mmdict": "123,333",
                    "video_mmdict": "444,333,1,2,3,4,5,6,7,8,9"}
                }
        xboxData2 = {
                "status": "0",
                "result_status": "0",
                "result": {
                    "title_mmdict": "123,333",
                    "video_mmdict": "221,444,333,1,2,3,4,5,6,7,8,9"}
                }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2, xboxData1, xboxData2, xboxData2]
        mapperdata.setVideoqMmdict_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)
        self.t.new_predictor_stub.setOnlySmallvideoasqData(results)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()    
        exp_str = "parse videoq_embdict, dict nums[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse_videoq_advs success  clknum[2] eplaynum[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse videoq emb_response clknums[2] eplaynums[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "videoq user title embedding:[embedding: 2 embedding: 1 embedding: 3 embedding:"\
            " 3 embedding: 3 embedding: 3 embedding: 3 embedding: 3 embedding: 1 embedding: 1 embedding:"\
                " 1 embedding: 1 embedding: 1 embedding: 1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_clk_mmdict [444,333,1,2,3,4,5,6,7,8,9]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get_eplay_mmdict [444,333,1,2,3,4,5,6,7,8,9]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

