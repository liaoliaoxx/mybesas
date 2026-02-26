#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: keshuai
@copyright: Baidu Inc
@date: 2021-01-05
"""
from lib.feedasmodule.feedas_import import *

class TestSendCaidToIntentService(FeedAsCase):
    """
    透传caid
    """
    OWNER = "keshuai"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['test_xiaochengxu_parse_caid_by_bes']

    def setUp(self):
        pass

    def test_send_caid_to_intent_service(self):
        """ test send caid to intent service"""
        switches = {
                "DYNC_add_adx_trans":"1",
                "DYNC_wildcard_url_encode":"1",
                "DYNC_enable_intentservice":"1",
                "DYNC_enable_unified_flow_info_and_idm_request":"1",
                "DYNC_parse_caid_in_bes":"1"}
        self.t.feedas.setConfsValue("switches", **switches)

        adx_req_trans = "{\"id\":\"123\",\"mobile\":{ \"id\": [ \
                {\"type\": 14, \"id\": \"BFB405DC6C3B16E8B1BA40BCD3A7C7C4\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"01\", \"vendor\": 0}, \
                {\"type\": 14, \"id\": \"00_DBE004E8793AB1A7D42E19DF646A364E_D6D5C80AB05EDCFFB98301C15711057A\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"00\", \"vendor\": 0}, \
                {\"type\": 14, \"id\": \"f949f306494646edfee0f939698e1fb8\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"00\", \"vendor\": 1}, \
                {\"type\": 14, \"id\": \"e949f306494646edfee0f939698e1fb8\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"00\", \"vendor\": 2} \
                ]}}"

        confdict = {
                "src_num":1,
                "src_id_0":1249,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"",
                "bes_level":6,
                "shown_info":"",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2",
                "adx_req_trans": adx_req_trans
                }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # parse caid in bes
        exp_str = 'aspreq_data.caid_json =[[{"caid":[{"caid":"BFB405DC6C3B16E8B1BA40BCD3A7C7C4","version":"01"},{"caid":"00_DBE004E8793AB1A7D42E19DF646A364E_D6D5C80AB05EDCFFB98301C15711057A","version":"00"}],"generateTime":"0","vendor":"0"},{"caid":[{"caid":"f949f306494646edfee0f939698e1fb8","version":"00"}],"generateTime":"0","vendor":"1"},{"caid":[{"caid":"e949f306494646edfee0f939698e1fb8","version":"00"}],"generateTime":"0","vendor":"2"}]] from general_trans_data in bes_req'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
        # print asp log
        exp_str = 'add caid[BFB405DC6C3B16E8B1BA40BCD3A7C7C4] vendor[0] generate_timestamp[0] version[01] to AspLog'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'add caid[00_DBE004E8793AB1A7D42E19DF646A364E_D6D5C80AB05EDCFFB98301C15711057A] vendor[0] generate_timestamp[0] version[00] to AspLog'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'add caid[f949f306494646edfee0f939698e1fb8] vendor[1] generate_timestamp[0] version[00] to AspLog'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'add caid[e949f306494646edfee0f939698e1fb8] vendor[2] generate_timestamp[0] version[00] to AspLog'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # send to IntentService
        exp_str = 'add caid[BFB405DC6C3B16E8B1BA40BCD3A7C7C4] vendor[0] generate_timestamp[0] version[01] to IntentServiceReq'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'add caid[00_DBE004E8793AB1A7D42E19DF646A364E_D6D5C80AB05EDCFFB98301C15711057A] vendor[0] generate_timestamp[0] version[00] to IntentServiceReq'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'add caid[f949f306494646edfee0f939698e1fb8] vendor[1] generate_timestamp[0] version[00] to IntentServiceReq'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'add caid[e949f306494646edfee0f939698e1fb8] vendor[2] generate_timestamp[0] version[00] to IntentServiceReq'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_send_caid_to_intent_service1(self):
        """ test send caid to intent service"""
        switches = {
                "DYNC_add_adx_trans":"1",
                "DYNC_add_aaid":"1",
                "DYNC_bes_add_aaid":"1",
                "DYNC_wildcard_url_encode":"1",
                "DYNC_enable_intentservice":"1",
                "DYNC_enable_unified_flow_info_and_idm_request":"1",
                "DYNC_parse_caid_in_bes":"1"}
        self.t.feedas.setConfsValue("switches", **switches)

        adx_req_trans = "{\"id\":\"123\",\"mobile\":{ \"id\": [ \
                {\"type\": 14, \"id\": \"BFB405DC6C3B16E8B1BA40BCD3A7C7C4\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"01\", \"vendor\": 0}, \
                {\"type\": 14, \"id\": \"00_DBE004E8793AB1A7D42E19DF646A364E_D6D5C80AB05EDCFFB98301C15711057A\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"00\", \"vendor\": 0}, \
                {\"type\": 14, \"id\": \"f949f306494646edfee0f939698e1fb8\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"00\", \"vendor\": 1}, \
                {\"type\": 14, \"id\": \"e949f306494646edfee0f939698e1fb8\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"00\", \"vendor\": 2} \
                ]}}"

        confdict = {
                "src_num":1,
                "src_id_0":1249,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"",
                "bes_level":6,
                "shown_info":"",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2",
                "adx_req_trans": adx_req_trans
                }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # parse caid in bes
        exp_str = 'add caid[e949f306494646edfee0f939698e1fb8] vendor[2] generate_timestamp[0] ver'\
	              'sion[00] to IntentServiceReq'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'aspreq_data.aaid_json =[[{"caid":[{"caid":"e949f3064946'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
   
    def test_xiaochengxu_parse_caid_by_bes(self):
        """ test_xiaochengxu_parse_caid_by_bes """
        switches = {
                "DYNC_add_adx_trans":"1",
                "DYNC_wildcard_url_encode":"1",
                "DYNC_enable_intentservice":"1",
                "DYNC_enable_unified_flow_info_and_idm_request":"1",
                "DYNC_parse_caid_in_bes":"1"}
        self.t.feedas.setConfsValue("switches", **switches)

        adx_req_trans = "{\"id\":\"123\",\"mobile\":{ \"id\": [ \
                {\"type\": 14, \"id\": \"BFB405DC6C3B16E8B1BA40BCD3A7C7C4\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"01\", \"vendor\": 0}, \
                {\"type\": 14, \"id\": \"00_DBE004E8793AB1A7D42E19DF646A364E_D6D5C80AB05EDCFFB98301C15711057A\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"00\", \"vendor\": 0}, \
                {\"type\": 14, \"id\": \"f949f306494646edfee0f939698e1fb8\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"00\", \"vendor\": 1}, \
                {\"type\": 14, \"id\": \"e949f306494646edfee0f939698e1fb8\", \
                \"generate_timestamp\": \"1605515747\", \"version\": \"00\", \"vendor\": 2} \
                ]}}"

        confdict = {
                "src_num":1,
                "src_id_0":1558,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"",
                "bes_level":6,
                "shown_info":"",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2",
                "adx_req_trans": adx_req_trans
                }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # parse caid in bes
        exp_str = ('aspreq_data.caid_json =[[{"caid":[{"caid":"BFB405DC6C3B16E8B1BA40BCD3A7C7C4","version":"01"},'
            '{"caid":"00_DBE004E8793AB1A7D42E19DF646A364E_D6D5C80AB05EDCFFB98301C15711057A","version":"00"}],'
            '"generateTime":"0","vendor":"0"},{"caid":[{"caid":"f949f306494646edfee0f939698e1fb8","version":"00"}],'
            '"generateTime":"0","vendor":"1"},{"caid":[{"caid":"e949f306494646edfee0f939698e1fb8","version":"00"}],'
            '"generateTime":"0","vendor":"2"}]] from general_trans_data in bes_req')
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
        # print asp log
        exp_str = 'add caid[BFB405DC6C3B16E8B1BA40BCD3A7C7C4] vendor[0] generate_timestamp[0] version[01] to AspLog'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ('add caid[00_DBE004E8793AB1A7D42E19DF646A364E_D6D5C80AB05EDCFFB98301C15711057A]'
            ' vendor[0] generate_timestamp[0] version[00] to AspLog')
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'add caid[f949f306494646edfee0f939698e1fb8] vendor[1] generate_timestamp[0] version[00] to AspLog'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'add caid[e949f306494646edfee0f939698e1fb8] vendor[2] generate_timestamp[0] version[00] to AspLog'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

