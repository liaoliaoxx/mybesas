#!/usr/bin/env python
# -*- coding: gbk -*-
"""
测试：使用adx通过intent_all_response.user_profile_response下发的uas数据
"""
from lib.feedasmodule.feedas_import import *
import time
import json
import sys

class TestAdxUasInfoCase(FeedAsCase):
    """
    test intentservice module
    """
    OWNER = "huxin10"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ 全局配置
        """
        switches = {
                "DYNC_notice_add_tu_appsid_fix":"1",
                "DYNC_add_adx_trans": "1",
                "DYNC_enable_uas":"1",
                "DYNC_tianlu_ignore_req":"1",
                "DYNC_use_intent_pid_cid":"1",
                "DYNC_set_no_upin_srcids":"1",
                "DYNC_fix_use_intent_pid_cid":"1",
                "DYNC_adx_uas_info":"1",
                "DYNC_parse_gs_feed_idsg": "1",
                "DYNC_enable_uas_house_car_profile": "1"
        }

        self.t.feedas.setGflag("bda_test")
        self.t.feedas.setConfsValue("switches", **switches)

        self.t.feedas.ModifyConfByCfmod("global_params", "usercenter_srcids", "1301,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "no_upin_srcids", "1301,1251")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besannq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besscvrannq].enabled", 1)

        # 请求

        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":3,
            "ignore_kaiwu":1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"location_type\",\"value\":\"0\"},"
                "{\"key\":\"tu\",\"value\":\"tu1\"},"
                "{\"key\":\"app_sid\",\"value\":\"appsid1\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"tu\",\"value\":\"tu2\"},"
                    "{\"key\":\"app_sid\",\"value\":\"appsid2\"}"
                "]}"
            "]}",
            "adx_req_trans":"{\"id\":\"123\","
                "\"is_intent_feature\":true,"
                "\"is_intent_prefetch\":false,"
                + "\"intent_all_response\":%s" % (
                    json.dumps(self._get_intentservice_data(), ensure_ascii=False)).replace(" ", "") \
            + "}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def test_NonPrefetchFlow(self):
        """概述：非厂商流量
           预期：使用adx下发uas数据，ignore UasProcessModule
        """
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "DYNC_add_adx_trans and DYNC_adx_uas_info on."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse_adx_uas_info res[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_high_consumer: 50.000000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_job_stable: 10.000000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info car_level_id: 70130305"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info house_level_code: 88"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info house_level_rank: 77"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        # exp_str = "get car_level_id: 70130305"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "get house_level_code: 88"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "get house_level_rank: 77"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_guanxing(self):
        """概述：非厂商流量
           预期：使用adx下发uas数据，ignore UasProcessModule
        """
        self.t.feedas.setGflag("enable_feed_user_xbox_center", "yes")
        self.t.feedas.setGflag("enable_feeduserq")
        self.t.feedas.setGflag("use_user_embedding")
        
        confdict = {
                 "DYNC_ums_srcids":"1",
                 "DYNC_add_user_xbox_center": "1",
                 
                 "DYNC_add_adplus_trans_info":"1",
                 "DYNC_enable_besannq": "1",
                 "DYNC_add_bes_related_field": "1",


                "DYNC_url_willcard_original_oaid": 1,
                "DYNC_url_wildcard_oaid": 1,
                "DYNC_enable_uas": 1,
                "DYNC_uas_bes_oaid": 1,
                "DYNC_enable_bes_device_id_info": 1,
                "DYNC_enable_clique_graph_use_new_devid": 1,
                "DYNC_enable_clique_graph_use_similar_users": 1,
                "DYNC_enable_device_id_ori_type": 1,
                "DYNC_enable_clique_graph_queryq": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_user_vec_srcids", "1288,1301,1501")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_user_vec_xbox_tag", "")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_userkey_random_size", "16")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_user_vec_xbox_key_list", 
            "{imei},{imei_md5},{oaid},{oaid_md5},{mob_cuid},{idfa},{idfa_md5},[oaid_first]," \
            "{ctm},{cmtu},{scene},{scene_clk},{scene_conv},{scene_deepconv},{cuid},{caid},{caid_md5}")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_shangdian_queryq_tu_list", 
            "b796c8553e,6141075,19e08f6c9")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besannq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besscvrannq].enabled", 1) 
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
        self.t.tester.setQuery('cgquery')

        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "flow_type": 1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"9EE5CDEAA29D10B31F940C434A447B9D", "type":8, "crypto":3, "source":1},' # baidu_id
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
                
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"dc_cuid\",\"value\":\"cuid_123\"},"
                "{\"key\":\"os_id\",\"value\":\"2\"},"
                "{\"key\":\"wosid\",\"value\":\"2\"},"
                "{\"key\":\"device_id\",\"value\":\"imei_123\"},"
                "{\"key\":\"imei_md5\",\"value\":\"imei_md5_123\"},"
                "{\"key\":\"oaid_v\",\"value\":\"oaid_123\"},"
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"passport_user_id_ums\",\"value\":\"987654321\"},"
                "{\"key\":\"dev_tp\",\"value\":\"test_bes_brand\"},"
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"wi\", \"value\":\"1251_wi\"}," \
                    "{\"key\":\"fn\", \"value\":\"1251_fn\"}," \
                    "{\"key\":\"ctk\", \"value\":\"1251_ctk\"}," \
                    "{\"key\":\"tu\", \"value\":\"6141075\"}," \
                    "{\"key\":\"tm\", \"value\":\"1251_tm\"}," \
                    "{\"key\":\"acid\", \"value\":\"1251_acid\"}," \
                    "{\"key\":\"sdk_v\", \"value\":\"1251_sdkv\"}," \
                    "{\"key\":\"ssp\", \"value\":\"1251_ssp\"}," \
                    "{\"key\":\"td\", \"value\":\"1251_td\"}," \
                    "{\"key\":\"ch\", \"value\":\"1251_ch\"}," \
                    "{\"key\":\"nttp\", \"value\":\"1251_nttp\"}," \
                    "{\"key\":\"app_sid\", \"value\":\"1251_appsid\"}"
                    "]}"
            "]}",
            "adx_req_trans":"{\"id\":\"123\","
                "\"is_intent_feature\":true,"
                "\"is_intent_prefetch\":false,"
                + "\"intent_all_response\":%s" % (
                    json.dumps(self._get_intentservice_data(), ensure_ascii=False)).replace(" ", "") \
            + "}",
            "req_print":"wuid:wiaui_1309841333_7833;wosid:2;wosver:windows;wbwsid:800;"\
                    "wpt:2;cuid:cuid_A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "DYNC_add_adx_trans and DYNC_adx_uas_info on."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse_adx_uas_info res[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_high_consumer: 50.000000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info acg_v2_job_stable: 10.000000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info car_level_id: 70130305"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info house_level_code: 88"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "upin wise_dt_attr_info house_level_rank: 77"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[get_bes_device_id_v2] get_bes_device_id_v2 [8a1234cc-abcd-efgh-b913-cc33dd77c5d6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[get_bes_cuid_v2] get_bes_cuid_v2 [A377367517B4C7570DE8A5B1EB191DD2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[get_bes_baidu_id_v2] get_bes_baidu_id_v2 [9EE5CDEAA29D10B31F940C434A447B9D]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "huxin10"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get car_level_id: 70130305"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get house_level_code: 88"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get house_level_rank: 77"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_udwid(self):
        """
        test udwid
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
                                                     '{"key":"nttp","value":"1250_nttp"},' \
                                                     '{"key":"app_sid","value":"1250_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":1,
            "passport":987654321,
            "screen_width":920,
            "screen_height":660,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "adx_req_trans":"{\"id\":\"123\",\"mobile\": {"
                    "\"pure_mode\": 1, \"carrier_id\":\"46001\",\"udwid\":\"xxxxxxxxxx\","
                    "\"total_device_memory_mb\": 30000, \"device_memory_size\": 15000,"
                    "\"screen_element_density\": 2.8}}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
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
                    "DYNC_tu_ignore_feedas_module": "1",
                    "DYNC_enable_pa_mixer": "1",
                    "DYNC_enable_feedannq": "1",
                    "DYNC_enable_feedbesq": "1",
                    "DYNC_enable_feedbeslq": "1",
                    "DYNC_feedproxy_switch": "1",
                    "DYNC_add_new_intent":"1",
                    "DYNC_fix_looklike":"1",
                    "DYNC_enable_getui_add_active_from_intent":"1",
                    "DYNC_add_adx_trans": "1",
                    "DYNC_parse_sdk_fields_to_asplog": "1",
                    "DYNC_udwid_pass_intent": "1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
    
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

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str_list = [
            "parse aspreq_data udwid"
        ]
        for exp_str in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 

    def _get_intentservice_data(self):
        return {
            "user_profile_response":{
                "basic_profile":{
                    "age_stage":2,
                    "age_v2_stage":2,
                    "gender":1,
                    "age_point":26,
                    "trade":70111500,
                    "asset":70130202,
                    "job":70120200,
                    "marriage":70010200,
                    "income_level":70280001,
                    "consumption_level":70050200,
                    "age_stage_weight":40,
                    "gender_weight":30,
                    "constellation":70301200,
                    "life_stage":70111700,
                    "education":4,
                    "consume_intent":[
                        70240100,
                        70240300
                    ],
                    "life_stage_weight":95,
                    "education_weight":83,
                    "car_level":[
                        {
                            "id":70130305,
                            "weight":99
                        }
                    ],
                    "house_level":[
                        {
                            "id":50060100,
                            "weight":88
                        },
                        {
                            "id":50060200,
                            "weight":77
                        },
                        {
                            "id":50060100,
                            "weight":66
                        },
                        {
                            "id":50060200,
                            "weight":55
                        }
                    ]
                },
                "devices":[
                    {
                        "brand":"vivo",
                        "series":"Y70s",
                        "os_version":"10"
                    },
                    {
                        "brand":"oppo",
                        "series":"reno7",
                        "os_version":"10"
                    }
                ],
                "financial_profile":[
                    {
                        "id":50010100,
                        "weight":50
                    },
                    {
                        "id":50010300,
                        "weight":10
                    }
                ]
            }
        }


    def _setup_intentservice_stub(self):
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_stubdata.setData(self._get_intentservice_data())
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
