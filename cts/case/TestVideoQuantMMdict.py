#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yanjunqi
@copyright:Baidu Inc
@date: 2022.01.23
"""
from lib.feedasmodule.feedas_import import *
import time

class TestVideoQuantMmdictCase(FeedAsCase):
    """
    test videoq qaunt id module
    """
    OWNER = "yanjunqi"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['testVideoMmdict', 'testVideoQuantMmdict']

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

    def testVideoQuantMmdict(self):
        """test testVideoQuantMmdict"""
        curr_time = int(time.time()) - 20
        confdict = {
            "src_num": 1, "src_id_0": 1244, "req_num_0": 3, "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":[{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}]}]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
       
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].gid", 33)
        confdict = {"DYNC_enable_videoq_title_emb": "1",
                    "DYNC_move_videofeedasq": "1",
                    "DYNC_move_feedeplayq": "1",
                    "DYNC_enable_videofeedasq_feedeplayq": "1",
                    "DYNC_enable_videoq_mmdict": "1",
                    "DYNC_enable_quant_mmdict": "1",
                    "DYNC_enable_xboxcenter": "1",
                    "DYNC_prog_super_framework": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", 
            "intentservice_realtime_ad_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params", "quant_mmdict_srcids", "1262,1263,1211,1244,1306")
        self.t.feedas.ModifyConfByCfmod("global_params", 
            "realtime_ad_cmatch_whitelist", "669,687,675,689,545,719")
        self.t.feedas.ModifyConfByCfmod("global_params", "videoq_max_quantid_num", 3)
        self.t.feedas.ModifyConfByCfmod("global_params", "max_last30days_eplay_num", 3)
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_ideaid_30days_xbox_name", "videoasq-for-exp")
        self.t.feedas.ModifyConfByCfmod("global_params", "ideaid_quant_mmdict_xbox_name", "video-simple")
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
        "gid_conf[gid=33].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=33].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_before_predictor].plugin_params.is_needed_eplayq", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=33].stra_desc[name=prepare].plugin_desc[plugin_name=" \
                "transfer_ratio].plugin_params.is_ctrq_as_eplayq", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=33].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=33].stra_desc[name=data_prepare]"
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
                        {"ideaid": 7899, "unitid": 555, "is_click": False, 
                            "is_ctr_eplay": True, "play_time": 11, "video_time": 30},
                        {"ideaid": 7899, "unitid": 555, "is_click": False, 
                            "is_ctr_eplay": True, "play_time": 13, "video_time": 30}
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
        update = [{"idea_id":169, "com_idea_id":7899, "bid":4200, "ad_type":4, "mt_id": 123}]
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
        
        xboxData30daysEplayIdeaid = {
                "status": "0",
                "result_status": "0",
                "result": {
                    "ideaid_list_30days": [123333, 456666]}
                }
        xboxDataIdeaidQuantMMdict1 = {
                "status": "0",
                "result_status": "0",
                "result": {"quant_category": "377",
                    "recent24h_quantid": "377|0#178,377|1#0,377|2#206,377|3#168",
                    "title_category": "256",
                    "recent30d_title_mmdict": "256|0#179,256|1#1,256|2#207,256|3#169",
                    "url_category": "345",
                    "recent30d_url_mmdict": "345|0#180,345|1#2,345|2#208,345|3#170"}
                }
        xboxDataIdeaidQuantMMdict2 = {
                "status": "0",
                "result_status": "0",
                "result": {"quant_category": "699",
                    "recent24h_quantid": "699|0#179,699|1#1,699|2#207,699|3#169",
                    "title_category": "897",
                    "recent30d_title_mmdict": "897|0#179,897|1#1,897|2#207,897|3#169",
                    "url_category": "687",
                    "recent30d_url_mmdict": "687|0#180,687|1#2,687|2#208,687|3#170"}
                }
        xboxDataIdeaidQuantMMdict3 = {
                "status": "0",
                "result_status": "0",
                "result": {"quant_category": "6993",
                    "recent24h_quantid": "6993|0#179,6993|1#1,6993|2#207,6993|3#169",
                    "title_category": "8973",
                    "recent30d_title_mmdict": "8973|0#179,8973|1#1,8973|2#207,8973|3#169",
                    "url_category": "6873",
                    "recent30d_url_mmdict": "6873|0#180,6873|1#2,6873|2#208,6873|3#170"}
                }
        xboxDataIdeaidQuantMMdict4 = {
                "status": "0",
                "result_status": "-1",
                "result": {"quant_category": "6994",
                    "recent24h_quantid": "6994,6994|0#179,6994|1#1,6994|2#207,6994|3#169",
                    "title_category": "8974",
                    "recent30d_title_mmdict": "8974|0#179,8974|1#1,8974|2#207,8974|3#169",
                    "url_category": "6874",
                    "recent30d_url_mmdict": "6874|0#180,6874|1#2,6874|2#208,6874|3#170"}
                }
        xboxDataIdeaidQuantMMdict5 = {
                "status": "0",
                "result_status": "0",
                "result": {"quant_category": "6995",
                    "recent24h_quantid": "6995|0#179,6995|1#1,6995|2#207,6995|3#169",
                    "title_category": "8975",
                    "recent30d_title_mmdict": "8975|0#179,8975|1#1,8975|2#207,8975|3#169",
                    "url_category": "6875",
                    "recent30d_url_mmdict": "6875|0#180,6875|1#2,6875|2#208,6875|3#170"}
                }
        
        xboxInfo = [xboxData30daysEplayIdeaid]
        mapperdata.setEplayIdeaid30days_MapperData(len(xboxInfo), xboxInfo)

        xboxInfo = [xboxDataIdeaidQuantMMdict1, xboxDataIdeaidQuantMMdict2, xboxDataIdeaidQuantMMdict3,
                    xboxDataIdeaidQuantMMdict4, xboxDataIdeaidQuantMMdict5]
        mapperdata.setVideoIdeaidQuantMmdict_MapperData(len(xboxInfo), xboxInfo)
        
        self.t.xboxstub.setMapper(mapperdata)
        
        self.t.new_predictor_stub.setOnlySmallvideoasqData(results)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "add last30days_eplay xbox key. cuid [A377367517B4C7570DE8A5B1EB191DD2] cmatch [669]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "last 30 days eplay, max length in conf [3], current 30days eplay length [2], finally length [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add eplay_30days_ideaid_len__e30days_ideaid_num monitor: [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add 24h_eplay xbox key from _videoq_eplay_advs. ideaid [7899]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add 24h_eplay xbox key from _videoq_eplay_advs. ideaid [7899]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add VideoIdeaidQuantMmdictParllelRequest xbox key from profile. ideaid [123333]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add VideoIdeaidQuantMmdictParllelRequest xbox key from profile. ideaid [456666]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add VideoIdeaidQuantMmdictParllelRequest xbox key from adv_list. com_idea_id [7899]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "td rec24h_quant_cluster_list is [377|0#178,377|1#0,377|2#206]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "rec24h_quant id result, rec24h_quant_category [377,699], rec24h_quant_cluster1 "\
                    "[377|0#178,699|0#179], rec24h_quant_cluster2 [377|1#0,699|1#1], "\
                    "rec24h_quant_cluster3 [377|2#206,699|2#207], "\
                    "rec24h_quant_cluster4 [377|3#168,699|3#169]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "td eplay_30d_title_coa_mmdict is [8973]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "td eplay_30d_title_coa_wcnt_mmdict is [8973-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "td eplay_30d_title_fine_mmdict is [8973"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "td eplay_30d_title_fine_wcnt_mmdict is [8973"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "td eplay_30d_url_coa_mmdict is [6873]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "td eplay_30d_url_coa_wcnt_mmdict is [6873-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "td eplay_30d_url_fine_mmdict is [6873"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "td eplay_30d_url_fine_wcnt_mmdict is [6873"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "video_quant parse_response adv_list result, com_idea_id [7899], "\
                    "title_quant_cluster_list [6995|0#179,6995|1#1,6995|2#207,6995|3#169]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testVideoMmdict(self):
        """testVideoMmdict"""
        curr_time = int(time.time()) - 20
        confdict = {
            "src_num": 1, "src_id_0": 1244, "req_num_0": 3, "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":[{\"key\":\"tu\",\"value\":\"tu1\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid1\"}]}]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;"\
                    "wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;wnettype:1;"\
                    "wgtag:3;gps:gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
       
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].gid", 33)
        confdict = {"DYNC_enable_videoq_title_emb": "1",
                    "DYNC_move_videofeedasq": "1",
                    "DYNC_move_feedeplayq": "1",
                    "DYNC_enable_videofeedasq_feedeplayq": "1",
                    "DYNC_enable_videoq_mmdict": "1",
                    "DYNC_enable_quant_mmdict": "1",
                    "DYNC_enable_xboxcenter": "1",
                    "DYNC_prog_super_framework": "1",
                    "DYNC_mmdict_cluster": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", 
            "intentservice_realtime_ad_srcids", "1092,1244,1253,1262,1263,1306")
        self.t.feedas.ModifyConfByCfmod("global_params", "quant_mmdict_srcids", "1262,1263,1211,1244,1306")
        self.t.feedas.ModifyConfByCfmod("global_params", 
            "realtime_ad_cmatch_whitelist", "669,687,675,689,545,719")
        self.t.feedas.ModifyConfByCfmod("global_params", "videoq_max_quantid_num", 3)
        self.t.feedas.ModifyConfByCfmod("global_params", "max_last30days_eplay_num", 3)
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_ideaid_30days_xbox_name", "videoasq-for-exp")
        self.t.feedas.ModifyConfByCfmod("global_params", "ideaid_quant_mmdict_xbox_name", "video-simple")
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
        "gid_conf[gid=33].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=33].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_before_predictor].plugin_params.is_needed_eplayq", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
        "gid_conf[gid=33].stra_desc[name=prepare].plugin_desc[plugin_name=" \
                "transfer_ratio].plugin_params.is_ctrq_as_eplayq", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=33].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=33].stra_desc[name=data_prepare]"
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
                        {"ideaid": 7899, "unitid": 555, "is_click": False, 
                            "is_ctr_eplay": True, "play_time": 11, "video_time": 30},
                        {"ideaid": 7899, "unitid": 555, "is_click": False, 
                            "is_ctr_eplay": True, "play_time": 13, "video_time": 30}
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
        update = [{"idea_id":169, "com_idea_id":7899, "unit_id":12344, "plan_id":44, "user_id":4111, "bid":4000, 
                    "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "subject": "111111",
                    "target_url": "https://www.loving-2.com", "trans_type":3, "mt_id": 16518,
                    "pay_type":1, "general_trans_info":{"add_time":"2021-10-25 10:00:00"}}]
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
        
        xboxData30daysEplayIdeaid = {
                "status": "0",
                "result_status": "0",
                "result": {
                    "ideaid_list_30days": [123333, 456666]}
                }
        xboxDataIdeaidQuantMMdict1 = {
                "status": "0",
                "result_status": "0",
                "result": {"quant_category": "377",
                    "recent24h_quantid": "377|0#178,377|1#0,377|2#206,377|3#168",
                    "title_category": "256",
                    "recent30d_title_mmdict": "256|0#179,256|1#1,256|2#207,256|3#169",
                    "url_category": "345",
                    "recent30d_url_mmdict": "345|0#180,345|1#2,345|2#208,345|3#170"}
                }
        xboxDataIdeaidQuantMMdict2 = {
                "status": "0",
                "result_status": "0",
                "result": {"quant_category": "699",
                    "recent24h_quantid": "699|0#179,699|1#1,699|2#207,699|3#169",
                    "title_category": "897",
                    "recent30d_title_mmdict": "897|0#179,897|1#1,897|2#207,897|3#169",
                    "url_category": "687",
                    "recent30d_url_mmdict": "687|0#180,687|1#2,687|2#208,687|3#170"}
                }
        xboxDataIdeaidQuantMMdict3 = {
                "status": "0",
                "result_status": "0",
                "result": {"quant_category": "6993",
                    "recent24h_quantid": "6993|0#179,6993|1#1,6993|2#207,6993|3#169",
                    "title_category": "8973",
                    "recent30d_title_mmdict": "8973|0#179,8973|1#1,8973|2#207,8973|3#169",
                    "url_category": "6873",
                    "recent30d_url_mmdict": "6873|0#180,6873|1#2,6873|2#208,6873|3#170"}
                }
        xboxDataIdeaidQuantMMdict4 = {
                "status": "0",
                "result_status": "-1",
                "result": {"quant_category": "6994",
                    "recent24h_quantid": "6994,6994|0#179,6994|1#1,6994|2#207,6994|3#169",
                    "title_category": "8974",
                    "recent30d_title_mmdict": "8974|0#179,8974|1#1,8974|2#207,8974|3#169",
                    "url_category": "6874",
                    "recent30d_url_mmdict": "6874|0#180,6874|1#2,6874|2#208,6874|3#170"}
                }
        xboxDataIdeaidQuantMMdict5 = {
                "status": "0",
                "result_status": "0",
                "result": {"quant_category": "6995",
                    "recent24h_quantid": "6995|0#179,6995|1#1,6995|2#207,6995|3#169",
                    "title_category": "8975",
                    "recent30d_title_mmdict": "8975|0#179,8975|1#1,8975|2#207,8975|3#169",
                    "url_category": "6875",
                    "recent30d_url_mmdict": "6875|0#180,6875|1#2,6875|2#208,6875|3#170"}
                }
        
        xboxInfo = [xboxData30daysEplayIdeaid]
        mapperdata.setEplayIdeaid30days_MapperData(len(xboxInfo), xboxInfo)

        xboxInfo = [xboxDataIdeaidQuantMMdict1, xboxDataIdeaidQuantMMdict2, xboxDataIdeaidQuantMMdict3,
                    xboxDataIdeaidQuantMMdict4, xboxDataIdeaidQuantMMdict5]
        mapperdata.setVideoIdeaidQuantMmdict_MapperData(len(xboxInfo), xboxInfo)
        
        self.t.xboxstub.setMapper(mapperdata)
        
        self.t.new_predictor_stub.setOnlySmallvideoasqData(results)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "video_quant parse_response adv_list result, com_idea_id"\
            " [7899], title_mmdict_cluster [8975|0#179,8975|1#1,8975|2#207,8975|3#169]"\
            ", url_mmdict_cluster [6875|0#180,6875|1#2,6875|2#208,6875|3#170]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
