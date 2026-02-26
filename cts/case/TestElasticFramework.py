#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: keshuai
@copyright: Baidu Inc
@date: 2021-07-23
"""
from lib.feedasmodule.feedas_import import *
import datetime

class TestElasticFramework(FeedAsCase):
    """
    弹性超时
    """
    OWNER = "keshuai"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common config"""
        switches = {
            "DYNC_elastic_framework":"1",
            "DYNC_qa_customize_elastic_timeout":"1",
        }
        self.t.feedas.setConfsValue("switches", **switches)

    def test_parse_elastic_param(self):
        """ test parse elastic param"""
        confdict = {
                "src_num":1,
                "src_id_0":1301,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"",
                "elastic_id":140,
                "elastic_ignore_downstream":1,
                "elastic_timeout":140,
                "shown_info":"",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2"
                        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        switches = {
                "DYNC_elastic_framework_use_feedproxy_timeout":"1",
                "DYNC_asplog_record_latency":"1",
                "DYNC_mri_add_besas_tmo": "1",
                "DYNC_enable_uas":"1"}
        self.t.feedas.setConfsValue("switches", **switches)

        self.t.feedas.ModifyConfByCfmod("global_params", "interact_rta_default_probability", "1")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # 解析上游参数
        exp_str = "parse elastic_param from upstream with id[140] ignore_downstream[1], timeout[140]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tmo=140 eid=140 in eid_module_deadline"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        # 分配耗时
        exp_str = "elastic[140] get feedproxy timeout[7200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "elastic[140] set feedproxy timeout[7200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 下发超时信息
        exp_str = "set elastic_id[140], elastic_ignore_downstream[1] elastic_timeout[7200] to feedproxy"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 记录鹰眼
        exp_str = "add besas tmo[860000] to mri"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # asplog
        exp_str = "set_bes_time_info_asplog"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_parse_elastic_param_with_tmo_deadline(self):
        """ test parse elastic param with tmo_deadline"""
        confdict = {
                "src_num":1,
                "src_id_0":1301,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"",
                "elastic_id":150,
                "elastic_ignore_downstream":0,
                "elastic_timeout":160,
                "shown_info":"",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2"
                        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # 解析上游参数
        exp_str = "parse elastic_param from upstream with id[150] ignore_downstream[0], timeout[160]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tmo=160 eid=150 in tmo_module_deadline[140]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_parse_elastic_param_without_tmo_deadline(self):
        """ test parse elastic param without tmo_deadline"""
        confdict = {
                "src_num":1,
                "src_id_0":1301,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"",
                "elastic_id":160,
                "elastic_ignore_downstream":0,
                "elastic_timeout":100,
                "shown_info":"",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2"
                        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # 解析上游参数
        exp_str = "parse elastic_param from upstream with id[160] ignore_downstream[0], timeout[100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tmo=100 eid=160 not found module_deadline"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_elastic_framework_control_predictor(self):
        """ test elastic framework control predictor """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1301","value_list":[' \
                                                     '{"key":"wi","value":"1250_wi"},' \
                                                     '{"key":"fn","value":"1250_fn"},' \
                                                     '{"key":"ctk","value":"1250_ctk"},' \
                                                     '{"key":"tu","value":"my_tu"},' \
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
                "src_id_0":1301,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "elastic_id":160,
                "elastic_ignore_downstream":0,
                "epvq_level":30,
                "elastic_timeout":160,
                "shown_info":"",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2"
                        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        switches = {
                "DYNC_enable_feedbesroihq": 1,
                "DYNC_predictor_degraded_by_epvq": 1}
        self.t.feedas.setConfsValue("switches", **switches)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]."\
                        "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroihq].predict_condition", "feedbesroihq_condition")
        self.t.feedas.ModifyConfByCfmod(
                "bes_framework",
                "flow_degraded_conf.src_flow_degraded_desc[-1]."
                "epvq_flow_degraded_conf[epvq_level_upper_limit=30].cvrq_switch", "2")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1301")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1301")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "1")

        feedbesroihq_result = [
                #{"instance_error_no": 0, "instance_results":
                #    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                #{"instance_error_no": 0, "instance_results":
                #    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]}
        ]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":5, "bid":3000, "ad_type":5, \
                        "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 5, "media_category": 44,
                        "roi_q_value": 3000}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = 'src[1301] epvq[30] has degraded conf epvq_level_upper_limit[30]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[feedbesroihq_ori_condition] ignore_feedbesroihq with switch[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '[send] model [feedbesroihq] exit'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'adv unitid[555] bsroiq[3000] coec_trans_sum[1] coec_click_sum[10]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '[set_status_new] adv[5555] use bsroiq[3000] since sw[2]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_elastic_ignore_downstream_with_degrade(self):
        """ test elastic ignore_downstream with degrade"""
        confdict = {
                "src_num":1,
                "src_id_0":1301,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"",
                "elastic_id":140,
                "elastic_ignore_downstream":0,
                "elastic_timeout":140,
                "epvq_level":1,
                "shown_info":"",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2"
                        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("bes_framework", "degrade_desc.ignore_besadplus", "\`0,EPVQ[1~10]=3")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'elastic[140] with ignore_downstream[0] before degrade'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'elastic[140] with ignore_downstream[2048] after degrade'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_elastic_framework_control_predictor_hour_condition(self):
        """ test elastic framework control predictor """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1301","value_list":[' \
                                                     '{"key":"wi","value":"1250_wi"},' \
                                                     '{"key":"fn","value":"1250_fn"},' \
                                                     '{"key":"ctk","value":"1250_ctk"},' \
                                                     '{"key":"tu","value":"my_tu"},' \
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
                "src_id_0":1301,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "elastic_id":160,
                "elastic_ignore_downstream":0,
                "epvq_level":30,
                "elastic_timeout":160,
                "shown_info":"",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2"
                        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        switches = {
                "DYNC_enable_feedbesroihq": 1,
                "DYNC_predictor_degraded_by_epvq": 1}
        self.t.feedas.setConfsValue("switches", **switches)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]."\
                        "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroihq].predict_condition", "feedbesroihq_condition")
        self.t.feedas.ModifyConfByCfmod(
                "bes_framework",
                "flow_degraded_conf.src_flow_degraded_desc[-1]."
                "epvq_flow_degraded_conf[-1].epvq_level_upper_limit", "\`30,HOUR[0~23]=20")
        self.t.feedas.ModifyConfByCfmod(
                "bes_framework",
                "flow_degraded_conf.src_flow_degraded_desc[-1]."
                "epvq_flow_degraded_conf[-1].cvrq_switch", "2")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1301")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1301")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "1")

        feedbesroihq_result = [
                #{"instance_error_no": 0, "instance_results":
                #    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                #{"instance_error_no": 0, "instance_results":
                #    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]}
        ]
        self.t.new_predictor_stub.setFeedBesRoiHqData(feedbesroihq_result)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
                {"idea_id":5555, "unit_id":555, "plan_id":55, "user_id":5, "bid":3000, "ad_type":5, \
                        "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 5, "media_category": 44,
                        "roi_q_value": 3000}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.setGflag("yacl_set_condition", "yes")
        self.t.feedas.setGflag("yacl_set_hour_condition", "yes")
        self.t.feedas.setGflag("bda_close_exp", "no")
        cur_time = datetime.datetime.now().timetuple()
        tm_str = "%d" % (cur_time.tm_hour)
    
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = 'yacl set_condition HOUR:%s' % tm_str
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = 'beslevel[0] src[1301] epvq[30] has degraded conf epvq_level_upper_limit[-1]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_parse_trochi_index(self):
        """test_parse_trochi_index"""
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"device_id", "value":"0000_0000" },'\
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"ua", "value":"2022"},' \
                                                 '{"key":"ip", "value":"0427"},' \
                                                 '{"key":"fc_mt_whitelist_new","value_list":['\
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177"}]},' \
                                                 '{"key":"fenrun_1250","value_list":[' \
                                                     '{"key":"wi","value":"1250_wi"},' \
                                                     '{"key":"fn","value":"1250_fn"},' \
                                                     '{"key":"ctk","value":"1250_ctk"},' \
                                                     '{"key":"tu","value":"6522271"},' \
                                                     '{"key":"tm","value":"1250_tm"},' \
                                                     '{"key":"acid","value":"1250_acid"},' \
                                                     '{"key":"sdk_v","value":"1250_sdkv"},' \
                                                     '{"key":"ssp","value":"1250_ssp"},' \
                                                     '{"key":"td","value":"1250_td"},' \
                                                     '{"key":"ch","value":"1250_ch"},' \
                                                     '{"key":"nttp","value":"1250_nttp"},' \
                                                     '{"key":"app_sid","value":"1288_appsid"}]}'\
                                                 ']}'

        confdict = {
                "src_num":1,
                "src_id_0":1250,
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "elastic_id":140,
                "elastic_ignore_downstream":1,
                "elastic_timeout":140,
                "trochi_index": 1003,
                "shown_info":"",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                        wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                        cuid:A377367517B4C7570DE8A5B1EB191DD2"
                        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        switches = {
                "DYNC_parse_trochi_index":"1"}
        self.t.feedas.setConfsValue("switches", **switches)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'add trochi_index[1003] from afd-bes'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'deliver trochi_index[1003] to proxy'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

