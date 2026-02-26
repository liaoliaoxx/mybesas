#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wangyabin01
@copyright: Baidu Inc
@date: 2021.10.27
"""
from lib.feedasmodule.feedas_import import *
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
import time

class TestXboxBesInterestTransToAs(FeedAsCase):
    """
    XboxCenter module
    """
    OWNER = "menjunyi"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""


    def test_interest_multi_key(self):
        """测试xbox attention to conv"""

        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "flow_type": 1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"dc_cuid\",\"value\":\"cuid_123\"},"
                "{\"key\":\"os_id\",\"value\":\"2\"},"
                "{\"key\":\"wosid\",\"value\":\"2\"},"
                "{\"key\":\"imei_md5\",\"value\":\"imei_md5_123\"},"
                "{\"key\":\"oaid_v\",\"value\":\"oaid_123\"},"
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"device_id\",\"value\":\"deviceid_value_123\"},"
                "{\"key\":\"passport_user_id_ums\",\"value\":\"987654321\"}"
            "]}",
            "req_print":"wuid:wiaui_1309841333_7833;wosid:2;wosver:windows;wbwsid:800;"\
                    "wpt:2;cuid:cuid_A377367517B4C7570DE8A5B1EB191DD2"
        }

        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.setGflag("enable_feed_user_xbox_center", "yes")
        
        confdict = {
                 "DYNC_ums_srcids":"1",
                 "DYNC_add_user_xbox_center": "1",
                 "DYNC_add_adplus_trans_info":"1",
                 "DYNC_add_adplus_trans_info":"1",
                 "DYNC_enable_bes_ann_dt_fc_interests_id":"1",
                 "DYNC_enable_bes_interest_not_visit_goldengate":"1",
                 "DYNC_enable_bes_gt_rec_query_not_visit_goldengate":"1",
                "DYNC_url_willcard_original_oaid": 1,
                "DYNC_url_wildcard_oaid": 1,
                "DYNC_enable_uas": 1,
                "DYNC_uas_bes_oaid": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")

        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500504, "weight": 4975, "source": 4}]}
        }
        xboxData2 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 2222, "weight": 2, "source": 2}]}
        }
        xboxInfo = [xboxData1, xboxData2]
        mapperdata.setBesInterestTransToAs_MapperData(len(xboxInfo), xboxInfo)

        self.t.xboxstub.setMapper(mapperdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "transas user2interest xbox deviceid req key[deviceid_value_123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas user2interest xbox key: cuid_A377367517B4C7570DE8A5B1EB191DD2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas BesInterestParallelRequest user2interest interest id[500504]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas BesInterestParallelRequest user2interest interest id[2222]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas user2interest interest xbox_source[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas user2interest interest xbox_source[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas user2interest interest length[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_interest_single_key(self):
        """测试xbox attention to conv"""

        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "flow_type": 1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"os_id\",\"value\":\"2\"},"
                "{\"key\":\"wosid\",\"value\":\"2\"},"
                "{\"key\":\"imei_md5\",\"value\":\"imei_md5_123\"},"
                "{\"key\":\"oaid_v\",\"value\":\"oaid_123\"},"
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"device_id\",\"value\":\"deviceid_value_123\"},"
                "{\"key\":\"passport_user_id_ums\",\"value\":\"987654321\"}"
            "]}",
            "req_print":"wuid:wiaui_1309841333_7833;wosid:2;wosver:windows;wbwsid:800;"\
                    "wpt:2;"
        }

        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.setGflag("enable_feed_user_xbox_center", "yes")
        
        confdict = {
                 "DYNC_ums_srcids":"1",
                 "DYNC_add_user_xbox_center": "1",
                 "DYNC_add_adplus_trans_info":"1",
                 "DYNC_add_adplus_trans_info":"1",
                 "DYNC_enable_bes_ann_dt_fc_interests_id":"1",
                 "DYNC_enable_bes_interest_not_visit_goldengate":"1",
                 "DYNC_enable_bes_gt_rec_query_not_visit_goldengate":"1",
                "DYNC_url_willcard_original_oaid": 1,
                "DYNC_url_wildcard_oaid": 1,
                "DYNC_enable_uas": 1,
                "DYNC_uas_bes_oaid": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")

        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500504, "weight": 4975, "source": 4}]}
        }
        xboxData2 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500504, "weight": 4975, "source": 4}]}
        }
        xboxInfo = [xboxData1]
        mapperdata.setBesInterestTransToAs_MapperData(len(xboxInfo), xboxInfo)

        self.t.xboxstub.setMapper(mapperdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "transas user2interest xbox deviceid req key[deviceid_value_123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas BesInterestParallelRequest user2interest interest id[500504]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas user2interest interest xbox_source[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas user2interest interest length[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_rec_query(self):
        """测试xbox attention to conv"""

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "adx_req_trans": "{\"id\":\"123\",\"intent_all_response\": {\"intent_response\":" \
                                "{\"search_query_rewrite_feedbw_list\": " \
                                "[{\"rewrite_intent\": \"ad_intent1\", \"timestamp\": 1635060569, \"predict_cpm\": 1.0}," \
                                "{\"rewrite_intent\": \"ad_intent2\", \"timestamp\": 1635060560, \"predict_cpm\": 1.0}," \
                                "{\"rewrite_intent\": \"ad_intent3\", \"timestamp\": 1634542169, \"predict_cpm\": 1.0}]," \
                                "\"title_rewrite_bidword_list\": " \
                                "[{\"rewrite_intent\": \"ad_intent1\", \"timestamp\": 1635060569, \"predict_cpm\": 1.0}," \
                                "{\"rewrite_intent\": \"ad_intent2\", \"timestamp\": 1635060560, \"predict_cpm\": 1.0}," \
                                "{\"rewrite_intent\": \"ad_intent3\", \"timestamp\": 1634542169, \"predict_cpm\": 1.0}]}" \
                                "}}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        #self.t.feedas.setGflag("enable_feed_user_xbox_center", "yes")

        confdict = {
            "DYNC_enable_bes_gt_rec_query_not_visit_goldengate":"1",
            "DYNC_enable_uas":"1",
            "DYNC_lite_module_parallel":"1",
            "DYNC_proxy_add_query_profile":"1",
            "DYNC_new_branch_info":"1",
            "DYNC_feedbs_query_select":"1",
            "DYNC_add_intent_query_bidword":"1",
            "DYNC_enable_intentservice":"1",
            "DYNC_intentservice_entity":"1",
            "DYNC_enable_intent_bidword_to_rec_query":"1",
            "DYNC_add_adx_trans": "1",
            "DYNC_move_search_keyword_to_as": "1",
            "DYNC_adx_dmp_info": "1",
            "DYNC_close_old_dmp": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "transas outer intent query bidword"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas make user intention query bidword item rewrite_intent[ad_intent1] "\
        "timestamp[1635060569] predict_cpm[1.000000], tag_ids[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas make user intention query bidword item rewrite_intent[ad_intent2]"\
        " timestamp[1635060560] predict_cpm[1.000000], tag_ids[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas make user intention query bidword item rewrite_intent[ad_intent3]"\
        " timestamp[1634542169] predict_cpm[1.000000], tag_ids[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas outer intent title bidword"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas make user intention title bidword item rewrite_intent[ad_intent1]"\
        " timestamp[1635060569] predict_cpm[1.000000], source[0] tag_ids[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas make user intention title bidword item rewrite_intent[ad_intent2]"\
        " timestamp[1635060560] predict_cpm[1.000000], source[0] tag_ids[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas make user intention title bidword item rewrite_intent[ad_intent3] timestamp[1634542169]"\
        " predict_cpm[1.000000], source[0] tag_ids[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testbesannq(self):
        """
        testApplistActiveClusters
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1250","value_list":[' \
                                                     '{"key":"wi","value":"1250_wi"},' \
                                                     '{"key":"fn","value":"1250_fn"},' \
                                                     '{"key":"ctk","value":"1250_ctk"},' \
                                                     '{"key":"tu","value":"5555555"},' \
                                                     '{"key":"tm","value":"1250_tm"},' \
                                                     '{"key":"acid","value":"1250_acid"},' \
                                                     '{"key":"sdk_v","value":"1250_sdkv"},' \
                                                     '{"key":"ssp","value":"1250_ssp"},' \
                                                     '{"key":"td","value":"1250_td"},' \
                                                     '{"key":"ch","value":"1250_ch"},' \
                                                     '{"key":"device_id","value":"deviceid_value_123"},' \
                                                     '{"key":"nttp","value":"1250_nttp"},' \
                                                     '{"key":"app_sid","value":"1250_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "adx_req_trans": "{\"id\":\"123\",\"intent_all_response\": {\"intent_response\":" \
                                "{\"search_query_rewrite_feedbw_list\": " \
                                "[{\"rewrite_intent\": \"ad_intent_query_1\", \"timestamp\": 1635060569, \"predict_cpm\": 1.0}," \
                                "{\"rewrite_intent\": \"ad_intent_query_2\", \"timestamp\": 1635060560, \"predict_cpm\": 1.0}," \
                                "{\"rewrite_intent\": \"ad_intent_query_3\", \"timestamp\": 1634542169, \"predict_cpm\": 1.0}]," \
                                "\"title_rewrite_bidword_list\": " \
                                "[{\"rewrite_intent\": \"ad_intent_title_1\", \"timestamp\": 1635060569, \"predict_cpm\": 1.0}," \
                                "{\"rewrite_intent\": \"ad_intent_title_2\", \"timestamp\": 1635060560, \"predict_cpm\": 1.0}," \
                                "{\"rewrite_intent\": \"ad_intent_title_3\", \"timestamp\": 1634542169, \"predict_cpm\": 1.0}]}" \
                                "}}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.setGflag("enable_feed_user_xbox_center", "yes")

        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase].models[model_name=feedwconvq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase].models[model_name=feedbeslq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_annq_active_app_cluster_num", "5")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_annq_app_max_num", "2")
        self.t.feedas.ModifyConfByCfmod("global_params", 
                "bes_annq_active_app_score_weigths", "2.9167,2.5,0.7833,0.4167,0.05")

        confdict = {
                    "DYNC_enable_bes_ann_dt_fc_interests_id":"1",
                    "DYNC_enable_bes_interest_not_visit_goldengate":"1",
                    "DYNC_enable_bes_gt_rec_query_not_visit_goldengate":"1",
                    "DYNC_tu_ignore_feedas_module": "1",
                    "DYNC_enable_pa_mixer": "1",
                    "DYNC_enable_feedannq": "1",
                    "DYNC_enable_feedbesq": "1",
                    "DYNC_enable_feedbeslq": "1",
                    "DYNC_feedproxy_switch": "1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_fix_looklike":"1",
                    "DYNC_enable_getui_add_active_from_intent":"1",
                    "DYNC_enable_uas":"1",
                    "DYNC_lite_module_parallel":"1",
                    "DYNC_proxy_add_query_profile":"1",
                    "DYNC_new_branch_info":"1",
                    "DYNC_feedbs_query_select":"1",
                    "DYNC_add_intent_query_bidword":"1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_intentservice_entity":"1",
                    "DYNC_enable_intent_bidword_to_rec_query":"1",
                    "DYNC_add_adx_trans": "1",
                    "DYNC_move_search_keyword_to_as": "1",
                    "DYNC_adx_dmp_info": "1",
                    "DYNC_close_old_dmp": "1",

                    "DYNC_ums_srcids":"1",
                    "DYNC_add_user_xbox_center": "1",
                    "DYNC_add_adplus_trans_info":"1",
                    "DYNC_add_adplus_trans_info":"1",
                    "DYNC_url_willcard_original_oaid": 1,
                    "DYNC_url_wildcard_oaid": 1,
                    "DYNC_enable_uas": 1,
                    "DYNC_uas_bes_oaid": 1,
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")

        tu_bes_level_dict = TuBesLevelDict()
        tu_bes_level_dict.append(**{"tu":"5555555", "bes_level":"6"})
        self.t.feedas.setReloadFile(TuBesLevelDict, tu_bes_level_dict)


        # test besannq valid for bes level 6
        self.t.feedas.setGflag("enable_feeduserq")
        self.t.feedas.setGflag("use_user_embedding")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besannq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besscvrannq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ann_search", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_adplus_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besannq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besscvrannq].enabled", 1) 
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")



        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500501, "weight": 4975, "source": 4}]}
        }
        xboxData2 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500502, "weight": 4975, "source": 4}]}
        }
        xboxData3 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500503, "weight": 4975, "source": 4}]}
        }
        xboxData4 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500504, "weight": 4975, "source": 4}]}
        }
        xboxData5 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500505, "weight": 4975, "source": 4}]}
        }
        xboxData6 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500506, "weight": 4975, "source": 4}]}
        }
        xboxData7 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500506, "weight": 4975, "source": 4}]}
        }
        xboxInfo = [xboxData1, xboxData2, xboxData3, xboxData4, xboxData5, xboxData6, xboxData7]
        mapperdata.setBesInterestTransToAs_MapperData(len(xboxInfo), xboxInfo)

        self.t.xboxstub.setMapper(mapperdata)




        # 聚成5类，特征抽取appid，app截断数2
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "transas get_bes_dt_fc_interest_id begin"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas get_bes_dt_fc_interest_id add new_interest_list[500501|500502|500503|500504|500505|500506]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas get_bes_dt_fc_interest_id check interet_id[500501] source[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas get_bes_dt_fc_interest_id check interet_id[500502] source[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas get_bes_dt_fc_interest_id check interet_id[500503] source[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "transas get_bes_dt_fc_interest_id check interet_id[500504] source[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testbesannq_empty(self):
        """
        testApplistActiveClusters
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1250","value_list":[' \
                                                     '{"key":"wi","value":"1250_wi"},' \
                                                     '{"key":"fn","value":"1250_fn"},' \
                                                     '{"key":"ctk","value":"1250_ctk"},' \
                                                     '{"key":"tu","value":"5555555"},' \
                                                     '{"key":"tm","value":"1250_tm"},' \
                                                     '{"key":"acid","value":"1250_acid"},' \
                                                     '{"key":"sdk_v","value":"1250_sdkv"},' \
                                                     '{"key":"ssp","value":"1250_ssp"},' \
                                                     '{"key":"td","value":"1250_td"},' \
                                                     '{"key":"ch","value":"1250_ch"},' \
                                                     '{"key":"device_id","value":"deviceid_value_123"},' \
                                                     '{"key":"nttp","value":"1250_nttp"},' \
                                                     '{"key":"app_sid","value":"1250_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":1,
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
        self.t.feedas.setGflag("enable_feed_user_xbox_center", "yes")

        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase].models[model_name=feedwconvq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase].models[model_name=feedbeslq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_annq_active_app_cluster_num", "5")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_annq_app_max_num", "2")
        self.t.feedas.ModifyConfByCfmod("global_params", 
                "bes_annq_active_app_score_weigths", "2.9167,2.5,0.7833,0.4167,0.05")

        confdict = {
                    "DYNC_enable_bes_ann_dt_fc_interests_id":"1",
                    "DYNC_enable_bes_interest_not_visit_goldengate":"0",
                    "DYNC_enable_bes_gt_rec_query_not_visit_goldengate":"0",
                    "DYNC_tu_ignore_feedas_module": "1",
                    "DYNC_enable_pa_mixer": "1",
                    "DYNC_enable_feedannq": "1",
                    "DYNC_enable_feedbesq": "1",
                    "DYNC_enable_feedbeslq": "1",
                    "DYNC_feedproxy_switch": "1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_fix_looklike":"1",
                    "DYNC_enable_getui_add_active_from_intent":"1",
                    "DYNC_enable_uas":"1",
                    "DYNC_lite_module_parallel":"1",
                    "DYNC_proxy_add_query_profile":"1",
                    "DYNC_new_branch_info":"1",
                    "DYNC_feedbs_query_select":"1",
                    "DYNC_add_intent_query_bidword":"1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_intentservice_entity":"1",
                    "DYNC_enable_intent_bidword_to_rec_query":"1",
                    "DYNC_add_adx_trans": "1",
                    "DYNC_move_search_keyword_to_as": "1",
                    "DYNC_adx_dmp_info": "1",
                    "DYNC_close_old_dmp": "1",

                    "DYNC_ums_srcids":"1",
                    "DYNC_add_user_xbox_center": "1",
                    "DYNC_add_adplus_trans_info":"1",
                    "DYNC_add_adplus_trans_info":"1",
                    "DYNC_url_willcard_original_oaid": 1,
                    "DYNC_url_wildcard_oaid": 1,
                    "DYNC_enable_uas": 1,
                    "DYNC_uas_bes_oaid": 1,
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")

        tu_bes_level_dict = TuBesLevelDict()
        tu_bes_level_dict.append(**{"tu":"5555555", "bes_level":"6"})
        self.t.feedas.setReloadFile(TuBesLevelDict, tu_bes_level_dict)


        # test besannq valid for bes level 6
        self.t.feedas.setGflag("enable_feeduserq")
        self.t.feedas.setGflag("use_user_embedding")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besannq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besscvrannq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ann_search", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_adplus_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besannq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besscvrannq].enabled", 1) 
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")



        mapperdata = FeedAsXboxStubData()
        xboxData1 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500501, "weight": 4975, "source": 4}]}
        }
        xboxData2 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500502, "weight": 4975, "source": 4}]}
        }
        xboxData3 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500503, "weight": 4975, "source": 4}]}
        }
        xboxData4 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500504, "weight": 4975, "source": 4}]}
        }
        xboxData5 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500505, "weight": 4975, "source": 4}]}
        }
        xboxData6 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500506, "weight": 4975, "source": 4}]}
        }
        xboxData7 = {
            "status": "0",
            "result_status": "0",
            "result": {"interest_ids": [{"id": 500506, "weight": 4975, "source": 4}]}
        }
        xboxInfo = [xboxData1, xboxData2, xboxData3, xboxData4, xboxData5, xboxData6, xboxData7]
        mapperdata.setBesInterestTransToAs_MapperData(len(xboxInfo), xboxInfo)

        self.t.xboxstub.setMapper(mapperdata)

        # 聚成5类，特征抽取appid，app截断数2
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "transas get_bes_dt_fc_interest_id add new_interest_list[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
