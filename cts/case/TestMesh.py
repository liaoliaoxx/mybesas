#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: baisichen
@copyright: Baidu Inc
@date: 2022.08.09
"""
from lib.feedasmodule.feedas_import import *

class TestMesh(FeedAsCase):
    """
        TestMesh
    """
    OWNER = "baisichen"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """用配置等可在这里写"""
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"",
            "elastic_id":130,
            "elastic_ignore_downstream":1,
            "elastic_timeout":130,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
            ,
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
            "adx_req_trans": "{\"id\":\"123\","
                "\"is_intent_feature\":false,"
                "\"is_intent_prefetch\":true"
                "}",
            
        }

        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "usercenter_srcids", "1301,1250")
        self.t.feedas.ModifyConfByCfmod("global_params", "no_upin_srcids", "1301")
        self.t.feedas.ModifyConfByCfmod("global_params", "lite_intentservice_srcids", "1301")

        self.t.feedas.ModifyConfByCfmod("modules",
                "phase[4].module[4].identifier", "IntentServiceProcessModule")
        self.t.feedas.ModifyConfByCfmod("modules",
                "phase[4].module[5].identifier", "UserCenterProcessModule")
        self.t.feedas.ModifyConfByCfmod("modules",
                "phase[4].module[6].identifier", "UpinProcessModule")
        self.t.feedas.ModifyConfByCfmod("modules",
                "phase[4].module[7].identifier", "KaiwuProcessModule")
        self.t.feedas.ModifyConfByCfmod("modules",
                "phase[4].module[8].identifier", "LiteKaiwuProcessModule")
        self.t.feedas.ModifyConfByCfmod("modules",
                "phase[4].module[9].identifier", "UmsProcessModule")

        confdict = {
                    "DYNC_seperate_roiq_model": "1",
                    "DYNC_seperate_feedroiq_dnn": "1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("gst_enable_metrics")
        # self.t.feedas.setGflag("dummy_server")

        self.t.feedas.restart()

    def test_afd_flow_header(self):
        """ test afd flow header """
        # self.t.feedas.setGflag("enable_flow_header")
        self.t.feedas.setGflag("enable_inject_headers")
        self.t.feedas.setGflag("gst_enable_headers_injector_even_if_brpc_disabled")
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"",
            "elastic_id":130,
            "elastic_ignore_downstream":1,
            "elastic_timeout":130,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
            ,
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
            "adx_req_trans": "{\"id\":\"123\","
                "\"is_intent_feature\":false,"
                "\"is_intent_prefetch\":true"
                "}",
            "flow_header_key_0":"src",
            "flow_header_val_0":1301,
            "flow_header_key_1":"cmatch",
            "flow_header_val_1":713
        }

        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_flow_header", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_afd_flow_header", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_bvar_cnt", "1")        

        self.t.feedas.restart()
        
        self.t.tester.sendReq()

        exp_str = "versioned_flow_header set by upstream"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get versioned_flow_header from td"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = 'gst-rpc transport[FeedProxyService] enable flow headers'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = ('parse flow header from afd: ['
                   'headers { key: "cmatch" val: "713" } '
                   'headers { key: "src" val: "1301" }]')
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        hdr_fmt = ('[Mesh Headers] service[%s], '
                   'headers[cmatch]:[713], headers[src]:[1301], '
                   'enable_brpc=%d')
        AssertTrue(self.t.checker.checkWfLogfromStr(hdr_fmt % ('FeedProxyService', 0)))

        exp_str = 'besas_pv_cnt record cmatch[713] pv[1]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_afd_flow_no_header(self):
        """ test afd flow header """
        confdict = {
            "flow_header_size":0,
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.setGflag("enable_inject_headers")
        self.t.feedas.setGflag("gst_enable_headers_injector_even_if_brpc_disabled")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_flow_header", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_afd_flow_header", "1")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "no flow header found in upstream request"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
