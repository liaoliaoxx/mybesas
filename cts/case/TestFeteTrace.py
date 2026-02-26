# -*- coding: gbk -*-
"""
@author: lumingming
@copyright: Baidu Inc
@date: 2023.04.16
"""
from lib.feedasmodule.feedas_import import *

class TestFeteTrace(FeedAsCase):
    """TestFeteTrace"""
    OWNER = "lumingming"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common"""
        self.t.feedas.setConfValue("switches", "DYNC_enable_intentservice", "1")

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

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def test_enable_fete_trace(self):
        """test --qa_fete_trace"""
        self.t.feedas.setGflag("qa_fete_trace", "yes")
        self.t.feedas.setConfValue("feedas", "FETE_TRACE_REQUEST_OPEN", "1")
        self.t.feedas.setConfValue("feedas", "FETE_TRACE_RESPONSE_OPEN", "1")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = r'{"sid":"[0-9a-f]+","module":"besas"}'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str, logpath="/log/fete_trace_request.log"))
        exp_str = r'{"sid":"[0-9a-f]+","module":"intentservice"}'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str, logpath="/log/fete_trace_request.log"))
        exp_str = r'{"sid":"[0-9a-f]+","module":"bsproxy"}'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str, logpath="/log/fete_trace_request.log"))
        exp_str = r'{"sid":"[0-9a-f]+","module":"feedannq"}'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str, logpath="/log/fete_trace_request.log"))

        exp_str = r'{"sid":"[0-9a-f]+","module":"besas"}'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str, logpath="/log/fete_trace_response.log"))
        exp_str = r'{"sid":"[0-9a-f]+","module":"intentservice"}'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str, logpath="/log/fete_trace_response.log"))
        exp_str = r'{"sid":"[0-9a-f]+","module":"bsproxy"}'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str, logpath="/log/fete_trace_response.log"))
        exp_str = r'{"sid":"[0-9a-f]+","module":"feedannq"}'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str, logpath="/log/fete_trace_response.log"))


    def test_disable_fete_trace(self):
        """test --noqa_fete_trace"""
        self.t.feedas.setGflag("qa_fete_trace", "no")
        self.t.feedas.setConfValue("feedas", "FETE_TRACE_REQUEST_OPEN", "1")
        self.t.feedas.setConfValue("feedas", "FETE_TRACE_RESPONSE_OPEN", "1")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = r'{"sid":"[0-9a-f]+","module":"besas"}'
        AssertFalse(self.t.checker.checkWfLogfromRe(exp_str, logpath="/log/fete_trace_request.log"))

        exp_str = r'{"sid":"[0-9a-f]+","module":"besas"}'
        AssertFalse(self.t.checker.checkWfLogfromRe(exp_str, logpath="/log/fete_trace_response.log"))
    
    def test_only_fete_trace_request(self):
        """test --qa_fete_trace"""
        self.t.feedas.setGflag("qa_fete_trace", "yes")
        self.t.feedas.setConfValue("feedas", "FETE_TRACE_REQUEST_OPEN", "1")
        self.t.feedas.setConfValue("feedas", "FETE_TRACE_RESPONSE_OPEN", "0")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = r'{"sid":"[0-9a-f]+","module":"besas"}'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str, logpath="/log/fete_trace_request.log"))

        exp_str = r'{"sid":"[0-9a-f]+","module":"besas"}'
        AssertFalse(self.t.checker.checkWfLogfromRe(exp_str, logpath="/log/fete_trace_response.log"))
