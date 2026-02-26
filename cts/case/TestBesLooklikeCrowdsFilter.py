#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: miaohaiwei
@copyright: Baidu Inc
@date: 2019.10.22
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesLooklikeCrowdsFilter(FeedAsCase):
    """
    TestBesDtapplistAddAppInfo
    """

    OWNER = "miaohaiwei"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """
        testTransTypeSize
        """
        """公用配置等可在这里写"""

        confdict = {
            "DYNC_notice_add_tu_appsid_fix": "1",
            "DYNC_adx_dmp_info":"1",
            "DYNC_use_dmp_user_profile":"1",
            "DYNC_looklike_merge_strategy":"1",
            "DYNC_lookalike_merge_strategy_new":"1",
        }

        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adx_dmp_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_dmp_user_profile", "1")

        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("global_params", "no_kaiwu_srcids", "1288")

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"app"},' \
                '{"key":"tu", "value":"700_tu"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"4"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"app"}]}]}'

        confdict = {
            'src_num': 1,
            'src_id_0': 1288,
            'req_num_0': 4,
            'passport': 987654321,
            'ei_query_num':1,
            'ei_query_0':413113245,
            'edu':571,
            'refer': "https://xianzhao.refer",
            'baidu_id': "9EE5CDEAA29D10B31F940C434A447B9D",
            'general_trans_data': general_trans_data,
            'req_print': "wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }

        self.t.feedas.setConfsValue("imas_tester", **confdict)


    def test_in_dict_filter(self):
        """
        test_in_dict_filter
        """
        bes_looklike_crowds_dict = BesLooklieCrowdsDict()
        bes_looklike_crowds_dict.append(**{"crowd_id": 1123})
        bes_looklike_crowds_dict.append(**{"crowd_id": 111})
        bes_looklike_crowds_dict.append(**{"crowd_id": 222})
        self.t.feedas.setReloadFile(BesLooklieCrowdsDict, bes_looklike_crowds_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "tag_id[1123] can not be found from bes tagid dict"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after kaiwu_looklike_filter, length[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



    def test_notin_dict_filter(self):
        """
        test_in_dict_filter
        """
        bes_looklike_crowds_dict = BesLooklieCrowdsDict()
        bes_looklike_crowds_dict.append(**{"crowd_id": 11234})
        bes_looklike_crowds_dict.append(**{"crowd_id": 111})
        bes_looklike_crowds_dict.append(**{"crowd_id": 222})
        self.t.feedas.setReloadFile(BesLooklieCrowdsDict, bes_looklike_crowds_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "tag_id[1123] can not be found from bes tagid dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "after kaiwu_looklike_filter, length[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_in_dict_filter_mix(self):
        """
        test_in_dict_filter
        """
        bes_looklike_crowds_dict = BesLooklieCrowdsDict()
        bes_looklike_crowds_dict.append(**{"crowd_id": 1123})
        bes_looklike_crowds_dict.append(**{"crowd_id": 111})
        bes_looklike_crowds_dict.append(**{"crowd_id": 222})
        self.t.feedas.setReloadFile(BesLooklieCrowdsDict, bes_looklike_crowds_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "tag_id[1123] can not be found from bes tagid dict"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after kaiwu_looklike_filter, length[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



    def test_notin_dict_filter_mix(self):
        """
        test_in_dict_filter
        """
        bes_looklike_crowds_dict = BesLooklieCrowdsDict()
        bes_looklike_crowds_dict.append(**{"crowd_id": 11234})
        bes_looklike_crowds_dict.append(**{"crowd_id": 111})
        bes_looklike_crowds_dict.append(**{"crowd_id": 222})
        self.t.feedas.setReloadFile(BesLooklieCrowdsDict, bes_looklike_crowds_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "tag_id[1123] can not be found from bes tagid dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "after kaiwu_looklike_filter, length[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



    def test_openid_fix(self):
        """
        test openid filter fix
        """
        bes_looklike_crowds_dict = BesLooklieCrowdsDict()
        bes_looklike_crowds_dict.append(**{"crowd_id": 1123})
        bes_looklike_crowds_dict.append(**{"crowd_id": 111})
        bes_looklike_crowds_dict.append(**{"crowd_id": 222})
        self.t.feedas.setReloadFile(BesLooklieCrowdsDict, bes_looklike_crowds_dict)


        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "looklike_item:tag_id: 1123"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "looklike_item:tag_id: 123"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "before kaiwu_looklike_filter, length[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "tag_id[123] can not be found from bes tagid dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "after kaiwu_looklike_filter, length[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    def test_openid_fix_new(self):
        """
        test openid filter fix
        """
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_new_intent", "1")
        
        bes_looklike_crowds_dict = BesLooklieCrowdsDict()
        bes_looklike_crowds_dict.append(**{"crowd_id": 1123})
        bes_looklike_crowds_dict.append(**{"crowd_id": 111})
        bes_looklike_crowds_dict.append(**{"crowd_id": 222})
        self.t.feedas.setReloadFile(BesLooklieCrowdsDict, bes_looklike_crowds_dict)



        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "looklike_item:tag_id: 1123"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "looklike_item:tag_id: 123"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "before kaiwu_looklike_filter, length[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "tag_id[123] can not be found from bes tagid dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "after kaiwu_looklike_filter, length[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_looklike_id_to_asp(self):
        """
        test looklike_id to asp shitu 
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
            "src_id_0":1288,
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

        confdict = {
                    "DYNC_tu_ignore_feedas_module": "1",
                    "DYNC_enable_pa_mixer": "1",
                    "DYNC_feedproxy_switch": "1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_add_new_intent":"1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
       
        tu_bes_level_dict = TuBesLevelDict()
        tu_bes_level_dict.append(**{"tu":"5555555", "bes_level":"6"})
        self.t.feedas.setReloadFile(TuBesLevelDict, tu_bes_level_dict)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
            "dmp_response": {
            "user_business_tag": [{                 
                    "type": "LOOKALIKE",
                    "tags": [{
                        "basic": {
                            "id": 123133836,       
                            "timestamp": 1581946923,
                            "weight": 50
                        }
                    }, {
                        "basic": {
                            "id": 125032463,
                            "timestamp": 1581895440,
                            "weight": 50
                        }
                    }]
                }, {
                    "type": "DMP_TAG",
                    "tags": [{
                        "basic": {
                            "id": 120051240,
                            "timestamp": 1581944391,
                            "weight": 526
                        }
                    }, {
                        "basic": {
                            "id": 120051241,
                            "timestamp": 1581944391,
                            "weight": 526
                        }
                    }]
                }]
            }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        
        # 添加bes人群id白名单
        bes_looklike_crowds_dict = BesLooklieCrowdsDict()
        bes_looklike_crowds_dict.append(**{"crowd_id": 1123}) 
        bes_looklike_crowds_dict.append(**{"crowd_id": 123133836})
        bes_looklike_crowds_dict.append(**{"crowd_id": 125032463})
        bes_looklike_crowds_dict.append(**{"crowd_id": 120051240})
        bes_looklike_crowds_dict.append(**{"crowd_id": 120051241})
        self.t.feedas.setReloadFile(BesLooklieCrowdsDict, bes_looklike_crowds_dict)

        # 开关
        confdict = {
                    "DYNC_enable_lookalike_crowds_ids_asplog":"1",
                    "DYNC_bes_profile_xbox_list":"0",
                    # "DYNC_bes_looklike_crowds_filter":"0",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "im_res_print: need lookalike_crowds_ids log"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # 1123 默认下发的
        exp_str = "im_res_print:lookalike_crowds_ids[1123_123133836_125032463_120051240_120051241_]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 关闭打印
        # self.t.feedas.ModifyConfByCfmod("global_params", "lookalike_crowds_ids_sample_ratio", "100000")
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_lookalike_crowds_ids_asplog", 0)
        # self.t.feedas.restart()
        # self.t.tester.sendReq()
        # exp_str = "im_res_print: no need lookalike_crowds_ids log"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_as_req_intent_alignment(self):
        """
        test as_req_intent_alignment
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"os_id", "value":"2"},' \
                                                 '{"key":"device_id", "value":"idfa_test_123"},'\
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
            "src_id_0":1288,
            "req_num_0":1,
            "flow_type": 1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2", 
            "adx_req_trans": "{\"id\":\"123\"}"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_tu_ignore_feedas_module": "1",
                    "DYNC_enable_pa_mixer": "1",
                    "DYNC_feedproxy_switch": "1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_add_new_intent":"1",
                    "add_adx_trans":"1",
                    "DYNC_bes_media_info":"1",
                    "DYNC_add_bes_field":"1",
                    "DYNC_monitor_url_add_media_id": "1",
                    "DYNC_notice_add_tu_appsid_fix": "1",
                    "DYNC_enable_repair_video_tag": "1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_fix_forum_feas": "1",
                    "DYNC_bes_smart_bid_fix": "1",
                    "DYNC_bes_media_info": "1",
                    "DYNC_ocpc_first_level_request_feedroiq": "1",
                    "DYNC_add_bes_related_field":"1",
                    }

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_yifang_crowdid_from_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_adplus_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_device_id_ori_type", "1")

        self.t.feedas.setConfsValue("switches", **confdict)
       
        tu_bes_level_dict = TuBesLevelDict()
        tu_bes_level_dict.append(**{"tu":"5555555", "bes_level":"6"})
        self.t.feedas.setReloadFile(TuBesLevelDict, tu_bes_level_dict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        
        # 开关
        confdict = {
                    "DYNC_enable_lookalike_crowds_ids_asplog":"1",
                    "DYNC_bes_profile_xbox_list":"0",
                    "DYNC_enable_intent_req_alignment":"1",
                    "DYNC_adx_dmp_info":"1",                                                                                                                 
                    "DYNC_close_old_dmp": "1",                                                                                                                 
                    "DYNC_add_adx_trans": "1",                                                                                                                 
                    "DYNC_send_ei_query_to_bs": "1",                                                                                                           
                    "DYNC_user_search_info": "1"                                                                                                               
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        mapperdata = FeedAsXboxStubData()
        random.seed(0)
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "crowdid": [11, 111, 111]
                }
        }

        xboxData2 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "crowdid": [11, 111, 111]
                }
        }
        
        xboxData3 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "crowdid": [11, 111, 111]
                }
        }

        xboxData4 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "crowdid": [11, 111, 111]
                }
        }
        
        xboxData5 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "crowdid": [11, 111, 111]
                }
        }

        xboxInfo = [xboxData1, xboxData2]
        mapperdata.setYifangCrowdDeviceid_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)


        self.t.feedas.restart()
        self.t.tester.sendReq()
        # as 访问意图中台
        exp_str = "adx has no intent_all_response, intentservice go on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # adx下发intent_all_response, as不访问意图中台
        confdict = {  
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":1,
            "passport":987654321,                                                                                                                                                                                                                                                           
            "adx_req_trans": "{\"id\":\"123\",\"intent_all_response\": {\"thirdparty_response\": {\"getui\":"                                                         
            "{\"attribute\": {\"items\": [{\"id\": 0, \"name\": \"consume_level\"}, {\"id\": 1, \"name\": \"life\"}]},"                                        
            "\"device_info\": {\"items\": [{\"id\": 7, \"name\": \"mobile_brand\"}, {\"id\": 5, \"name\": \"mobile_language\"}]},"                                   
            "\"interest\": {\"items\": [{\"weight\": 2, \"name\": \"intent1\", \"category\": \"cate1\"}, {\"weight\": 1, \"name\": \"intent2\", \"category\": \"cate2\"}]},"                                                                                                                                  
            "\"applist\": {\"appid\": [11579007277652786164, 7457780299815119501, 5011545345930147186]} }}}}"                                          
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "intentservice ignore for has intent_all_response from adx"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_looklike_id_simulation(self):
        """
        test_looklike_id_simulation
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
            "src_id_0":1288,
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

        confdict = {
                    "DYNC_tu_ignore_feedas_module": "1",
                    "DYNC_enable_pa_mixer": "1",
                    "DYNC_feedproxy_switch": "1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_add_new_intent":"1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
       
        tu_bes_level_dict = TuBesLevelDict()
        tu_bes_level_dict.append(**{"tu":"5555555", "bes_level":"6"})
        self.t.feedas.setReloadFile(TuBesLevelDict, tu_bes_level_dict)

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
            "dmp_response": {
            "user_business_tag": [{                 
                    "type": "LOOKALIKE",
                    "tags": [{
                        "basic": {
                            "id": 123133836,       
                            "timestamp": 1581946923,
                            "weight": 50
                        }
                    }, {
                        "basic": {
                            "id": 125032463,
                            "timestamp": 1581895440,
                            "weight": 50
                        }
                    }]
                }, {
                    "type": "DMP_TAG",
                    "tags": [{
                        "basic": {
                            "id": 120051240,
                            "timestamp": 1581944391,
                            "weight": 526
                        }
                    }, {
                        "basic": {
                            "id": 120051241,
                            "timestamp": 1581944391,
                            "weight": 526
                        }
                    }]
                }]
            }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        
        # 添加bes人群id白名单
        bes_looklike_crowds_dict = BesLooklieCrowdsDict()
        bes_looklike_crowds_dict.append(**{"crowd_id": 1123}) 
        bes_looklike_crowds_dict.append(**{"crowd_id": 123133836})
        bes_looklike_crowds_dict.append(**{"crowd_id": 125032463})
        bes_looklike_crowds_dict.append(**{"crowd_id": 120051240})
        bes_looklike_crowds_dict.append(**{"crowd_id": 120051241})
        self.t.feedas.setReloadFile(BesLooklieCrowdsDict, bes_looklike_crowds_dict)

        # 开关
        self.t.feedas.setGflag("bda_test")
        confdict = {
            "DYNC_bes_profile_xbox_list":"0",
            "DYNC_enable_lookalike_crowds_ids_asplog":"1",
            "DYNC_enable_looklike_crowds_simulation":"1",
            "DYNC_simulation_pblog":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # 1123 默认下发的
        exp_str = "looklike_crowds [1123_123133836_125032463_120051240_120051241_] into simulation"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_as_yifang_crowdid(self):
        """
        test test_as_yifang_crowdid
        """
        confdict = {
            "src_num": 1,
            "src_id_0": 1251,
            "req_num_0": 3,
            "flow_type": 1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"dc_cuid\",\"value\":\"cuid_123\"},"
                "{\"key\":\"dc_req_pkg\",\"value\":\"kuaishou.com\"},"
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
                "{\"key\":\"app_sid\", \"value\":\"test_appsid\"},"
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
            "req_print":"wuid:wiaui_1309841333_7833;wosid:2;wosver:windows;wbwsid:800;"\
                    "wpt:2;cuid:cuid_A377367517B4C7570DE8A5B1EB191DD2",
            "adx_req_trans": "{\"id\":\"123\"}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                    "DYNC_tu_ignore_feedas_module": "1",
                    "DYNC_enable_pa_mixer": "1",
                    "DYNC_feedproxy_switch": "1",
                    "DYNC_enable_intentservice":"1",
                    "DYNC_add_new_intent":"1",
                    "add_adx_trans":"1",
                    "DYNC_bes_media_info":"1",
                    "DYNC_add_bes_field":"1",
                    "DYNC_monitor_url_add_media_id": "1",
                    "DYNC_notice_add_tu_appsid_fix": "1",
                    "DYNC_enable_repair_video_tag": "1",
                    "DYNC_enable_feedbesroihq": "1",
                    "DYNC_enable_fix_forum_feas": "1",
                    "DYNC_bes_smart_bid_fix": "1",
                    "DYNC_bes_media_info": "1",
                    "DYNC_ocpc_first_level_request_feedroiq": "1",
                    "DYNC_add_bes_related_field":"1",
                    }
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_yifang_crowdid_from_xbox", "1")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_game_profile_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_recall_u2i_mega_model_vec_xbox_tag", "mega")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_recall_u2i_mega_model_scene_vec_from_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_recall_u2i_mega_model_vec_from_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_recall_u2i_mega_model_cluster", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_u2i_mega_user_vec_size_to_notice", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_adplus_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besannq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_device_id_ori_type", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_yifang_crowdid_debug_log", "1")


        self.t.feedas.setConfsValue("switches", **confdict)
       
        tu_bes_level_dict = TuBesLevelDict()
        tu_bes_level_dict.append(**{"tu":"5555555", "bes_level":"6"})
        self.t.feedas.setReloadFile(TuBesLevelDict, tu_bes_level_dict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        
        # 开关
        confdict = {
                    "DYNC_enable_lookalike_crowds_ids_asplog":"1",
                    "DYNC_bes_profile_xbox_list":"0",
                    "DYNC_enable_intent_req_alignment":"1",
                    "DYNC_adx_dmp_info":"1",                                                                                                                 
                    "DYNC_close_old_dmp": "1",                                                                                                                 
                    "DYNC_add_adx_trans": "1",                                                                                                                 
                    "DYNC_send_ei_query_to_bs": "1",                                                                                                           
                    "DYNC_user_search_info": "1"                                                                                                               
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        mapperdata = FeedAsXboxStubData()
        random.seed(0)
        xboxData1 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "crowdid": [11, 11, 111]
                }
        }

        xboxData2 = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "crowdid": [12, 121, 123]
                }
        }
        

        xboxInfo = [xboxData1, xboxData2]
        mapperdata.setYifangCrowdDeviceid_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)


        self.t.feedas.restart()
        self.t.tester.sendReq()

        # adx下发intent_all_response, as不访问意图中台
        confdict = {  
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":1,
            "passport":987654321,                                                                                                                                                                                                                                                           
            "adx_req_trans": "{\"id\":\"123\",\"intent_all_response\": {\"thirdparty_response\": {\"getui\":"                                                         
            "{\"attribute\": {\"items\": [{\"id\": 0, \"name\": \"consume_level\"}, {\"id\": 1, \"name\": \"life\"}]},"                                        
            "\"device_info\": {\"items\": [{\"id\": 7, \"name\": \"mobile_brand\"}, {\"id\": 5, \"name\": \"mobile_language\"}]},"                                   
            "\"interest\": {\"items\": [{\"weight\": 2, \"name\": \"intent1\", \"category\": \"cate1\"}, {\"weight\": 1, \"name\": \"intent2\", \"category\": \"cate2\"}]},"                                                                                                                                  
            "\"applist\": {\"appid\": [11579007277652786164, 7457780299815119501, 5011545345930147186]} }}}}"                                          
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "xbox BesYifangCrowdRequest add key_size[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "kw_otpa_intersect_set insert yifang crowdid from xbox [111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "kw_otpa_intersect_set insert yifang crowdid from xbox [123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[make_bs_request] yifang crowdids xbox insert success..."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
