#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yuheng02
@copyright: Baidu Inc
@date: 2023.10.25
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesFeedbackAgg(FeedAsCase):
    """
    bes feedback agg
    """
    OWNER = "yuheng02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['testFeedbackAgg', 'testFeedbackAggDict', 'testProjectKfield']

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        user_dislike_ad = "{'ad':[{'idid':333, 'uid':3425}]}"
        general_trans_data = '{"data_type":"feedas","trans_info_list":'\
                '[{"key":"user_dislike_ad","value":"%s"},'\
                '{"key":"tu","value":"1288_tu"}]}' % (user_dislike_ad)

        confdict = {
            "src_num":1, 
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"fc_mt_filter\", \"value_list\":["
                    "{\"key\":\"mt_id_1\", \"value\":\"20\"},"
                    "{\"key\":\"mt_id_2\", \"value\":\"30\"},"
                    "{\"key\":\"mt_id_3\", \"value\":\"40\"},"
                    "{\"key\":\"mt_id_4\", \"value\":\"50\"},"
                    "{\"key\":\"mt_id_5\", \"value\":\"56\"}"

            "]}]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                            wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                            cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "general_trans_data":general_trans_data
        }
        
        confdict = {
                "DYNC_ocpc_feedback":"1",
                "DYNC_ocpc_into_k_log":"1",
                "DYNC_enable_ocpc_bid_and_coe_monitor":"1",
                "DYNC_smallflow_dict_by_cmatch_tag":"1",
                "DYNC_enable_bes_ocpx_feedback":"1",
                "DYNC_bes_get_all_flow_reach_coe":"1",
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
        "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
        "gid_conf[gid=1].stra_desc[name=smart_bid].plugin_desc[plugin_name=ocpc_bid].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedroiq_general].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedroiq_general].package_size", 3)

        self.t.feedas.setConfsValue("imas_tester", **confdict)
        #self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_pa_mixer", "1")


    def testFeedbackAgg(self):
        """test FeedbackAgg"""

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_bes_pack_src_adv_add_adv_cmatch_exp":"1", # temp fix
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_sonar_trace":"1",
            "DYNC_bes_add_feedback_agg_log":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id":18367347, "bid_type": 3, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, 
                    "general_trans_info":{"cold_hot_adv_sortq": 12.34, "project_id":123}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "[parse_feedproxy_response] feedproxy get project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[get_feedback_info] adv[18367347] use feedback_unit_tag"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[get_feedback_info] adv[123] use feedback_project_tag"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[build_rcv_url_k] adv[18367347] kfield add feedback_agg_tag[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[build_rcv_url_k] adv[18367347] kfield add feedback_agg_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[pack_feedas_adv_ext_pb] userid[18367347] set feedback_agg_tag[5] feedback_agg_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[pack_ad_res_field] adv[18367347] ad feedback_agg_tag[5] feedback_agg_tag[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[pack_ad_res_field] adv[18367347] ad project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testFeedbackAggDict(self):
        """test FeedbackAggDict"""

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_bes_pack_src_adv_add_adv_cmatch_exp":"1", # temp fix
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_sonar_trace":"1",
            "DYNC_bes_add_feedback_agg_log":"1",
            "DYNC_bes_feedback_with_agg":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id":18367347, "bid_type": 3, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, 
                    "general_trans_info":{"cold_hot_adv_sortq": 12.34, "project_id":123}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        bes_ocpc_feedback_add_dict = BesOcpcFeedbackWithAggDict()
        bes_ocpc_feedback_add_dict.append(**{"feedback_agg_tag":5, "feedback_agg_id":123, \
                 "cmatch":545, "tu":"*", "reach_adjust_coe":1.2, "price_adjust_coe":1.2})
        self.t.feedas.setReloadFile(BesOcpcFeedbackWithAggDict, bes_ocpc_feedback_add_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "[parse_feedproxy_response] feedproxy get project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[get_feedback_info] adv[18367347] use feedback_unit_tag"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[get_feedback_info] adv[123] use feedback_project_tag"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[set_ocpc_feedback_params] read reach_coe[1.200000] price_coef[1.200000] "\
                "for userid[18367347] unit_id[18367347] in cmatch[545] "\
                "app_sid[] tu[] as agg_tag[5] agg_id[123]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[set_ocpc_feedback_params] unitid[18367347] reach_adjust_coe[1.200000] "\
                "price_adjust_coe[1.200000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[build_rcv_url_k] adv[18367347] kfield add feedback_agg_tag[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[build_rcv_url_k] adv[18367347] kfield add feedback_agg_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[pack_feedas_adv_ext_pb] userid[18367347] set feedback_agg_tag[5] feedback_agg_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[pack_ad_res_field] adv[18367347] ad feedback_agg_tag[5] feedback_agg_tag[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[pack_ad_res_field] adv[18367347] ad project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testDeepCoefAggDict(self):
        """test DeepCoefAggDict"""
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        results_roiq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 2.00, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_sonar_trace":"1",
            "DYNC_bes_add_feedback_agg_log":"1",
            "DYNC_enable_bes_roiq_cache_calibrate": "1",
            "DYNC_enable_bes_ocpc_deep_obid":"1",
            "DYNC_ocpc_deep_trans_info":"1",
            "DYNC_enable_feedbesroihq": "1",
            "DYNC_feedbes_roiq": "1",
            "DYNC_add_bes_cache": 1,
            "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
            "DYNC_add_bes_cache_log": 1,
            "DYNC_enable_bes_deep_roiq_calibrate": 1,
            "DYNC_bes_deepcoef_with_agg":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_ocpc_deep_obid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "ocpx_process_post_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "recv_predictor_async_new].alive", 1)
        
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_deeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedroiq_general].enabled", 0)
        
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id": 18367347, "bid_type": 3, "ocpc_level": 2, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, "ocpc_bid": 10000,  
                    "general_trans_info": {"trans_id": 1, "is_ocpc_deep": True, "deep_trans_type": 26,
                        "deep_ocpc_bid": 40000, "cold_hot_adv_sortq": 12.34, "project_id": 123}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        bes_ocpc_feedback_add_dict = BesOcpcDeepCoefWithAggDict()
        bes_ocpc_feedback_add_dict.append(**{"feedback_agg_tag":5, "feedback_agg_id":123, \
                 "cmatch":545, "tu":"*", "reach_adjust_coe":1.2, "price_adjust_coe":1.2})
        self.t.feedas.setReloadFile(BesOcpcDeepCoefWithAggDict, bes_ocpc_feedback_add_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "[parse_feedproxy_response] feedproxy get project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[get_feedback_info] adv[18367347] use feedback_unit_tag"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[get_feedback_info] adv[123] use feedback_project_tag"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[set_ocpc_feedback_params] read deep_coef[1.200000] is_get[1] "\
                "for userid[18367347] unit_id[18367347] in cmatch[545] "\
                "app_sid[] tu[] as agg_tag[5] agg_id[123]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_ocpc_deep_obid] unitid[18367347] agg_tag[5] agg_id[123] "\
                "get deepcoef[1.200000] from pre_get"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testCoefSplitDict(self):
        """test CoefSplitDict"""
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        results_roiq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 2.00, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_sonar_trace":"1",
            "DYNC_bes_add_feedback_agg_log":"1",
            "DYNC_enable_bes_roiq_cache_calibrate": "1",
            "DYNC_enable_bes_ocpc_deep_obid":"1",
            "DYNC_ocpc_deep_trans_info":"1",
            "DYNC_enable_feedbesroihq": "1",
            "DYNC_feedbes_roiq": "1",
            "DYNC_add_bes_cache": 1,
            "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
            "DYNC_add_bes_cache_log": 1,
            "DYNC_enable_bes_deep_roiq_calibrate": 1,
            "DYNC_bes_split_coef_by_pair":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_ocpc_deep_obid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "ocpx_process_post_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "recv_predictor_async_new].alive", 1)
        
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_deeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedroiq_general].enabled", 0)
        
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id": 18367347, "bid_type": 3, "ocpc_level": 2, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, "ocpc_bid": 10000,  
                    "general_trans_info": {"trans_id": 1, "is_ocpc_deep": True, "deep_trans_type": 26,
                        "deep_ocpc_bid": 40000, "cold_hot_adv_sortq": 12.34, "project_id": 123}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        bes_coef_split_dict = BesCoefAdjustRatioDict()
        bes_coef_split_dict.append(**{"id_tag": 2, "ad_id": 18367347, "flow": "", \
                "reach_adjust": 1.3, "price_adjust": 1.0})
        self.t.feedas.setReloadFile(BesCoefAdjustRatioDict, bes_coef_split_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "[parse_feedproxy_response] feedproxy get project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[get_feedback_info] adv[18367347] use feedback_unit_tag"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[get_feedback_info] adv[123] use feedback_project_tag"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[set_ocpc_feedback_params] user[18367347] unit[18367347] project[123] "\
                "appsid[] tu[] meet ratio[1.30] reach_adjust_coe[1.30], price_adjust_coe[1.00]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        

    def testBidRatioReplaceDict(self):
        """test BidRatioReplaceDict"""
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        results_roiq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 2.00, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_sonar_trace":"1",
            "DYNC_bes_add_feedback_agg_log":"1",
            "DYNC_enable_bes_roiq_cache_calibrate": "1",
            "DYNC_enable_bes_ocpc_deep_obid":"1",
            "DYNC_ocpc_deep_trans_info":"1",
            "DYNC_enable_feedbesroihq": "1",
            "DYNC_feedbes_roiq": "1",
            "DYNC_add_bes_cache": 1,
            "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
            "DYNC_add_bes_cache_log": 1,
            "DYNC_enable_bes_deep_roiq_calibrate": 1,
            "DYNC_bes_support_bid_ratio_replace":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_ocpc_deep_obid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "ocpx_process_post_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "recv_predictor_async_new].alive", 1)
        
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_deeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedroiq_general].enabled", 0)
        
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id": 18367347, "bid_type": 3, "ocpc_level": 2, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, "ocpc_bid": 10000,  
                    "general_trans_info": {"trans_id": 1, "is_ocpc_deep": True, "deep_trans_type": 26,
                        "deep_ocpc_bid": 40000, "cold_hot_adv_sortq": 12.34, "project_id": 123}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        bes_coef_replace_dict = BesBidRatioReplaceDict()
        bes_coef_replace_dict.append(**{"userid": 18367347, "cmatch": 545, "trans_type": 1, \
                "reach_adjust": 1.0, "price_adjust": 1.0})
        self.t.feedas.setReloadFile(BesBidRatioReplaceDict, bes_coef_replace_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "[parse_feedproxy_response] feedproxy get project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[get_feedback_info] adv[18367347] use feedback_unit_tag"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[get_feedback_info] adv[123] use feedback_project_tag"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[set_ocpc_feedback_params] user[18367347] cmatch[545] trans_type[1] "\
                "meet ratio[1.00] reach_adjust_coe[1.00], price_adjust_coe[1.00]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testProjectKfield(self):
        """test ProjectKfield"""

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_bes_pack_src_adv_add_adv_cmatch_exp":"1", # temp fix
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_sonar_trace":"1",
            "DYNC_bes_projectid_kfield":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id":18367347, "bid_type": 3, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, 
                    "general_trans_info":{"cold_hot_adv_sortq": 12.34, "project_id":123}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "[parse_feedproxy_response] feedproxy get project_id[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[build_rcv_url_k] adv[18367347] kfield add projectid[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testCoefCostRetreat(self):
        """test CoefCostRetreat"""
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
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
        
        confdict = {
            "search_id": 1,
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 4,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": general_trans_data,
            "shown_info": "",
            "req_print": "wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        results_roiq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 2.00, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_sonar_trace":"1",
            "DYNC_bes_add_feedback_agg_log":"1",
            "DYNC_enable_bes_roiq_cache_calibrate": "1",
            "DYNC_enable_bes_ocpc_deep_obid":"1",
            "DYNC_ocpc_deep_trans_info":"1",
            "DYNC_enable_feedbesroihq": "1",
            "DYNC_feedbes_roiq": "1",
            "DYNC_add_bes_cache": 1,
            "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
            "DYNC_add_bes_cache_log": 1,
            "DYNC_enable_bes_deep_roiq_calibrate": 1,
            "DYNC_bes_get_cost_retreat_info":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_ocpx_feedback_srcids", "1092,1251,1288")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_ocpc_deep_obid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "ocpx_process_post_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_bid_exit].alive", 1)
        
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_deeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedroiq_general].enabled", 0)
        
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id": 18367347, "bid_type": 3, "ocpc_level": 2, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, "ocpc_bid": 10000,  
                    "general_trans_info": {"trans_id": 1, "is_ocpc_deep": True, "deep_trans_type": 26,
                        "deep_ocpc_bid": 40000, "cold_hot_adv_sortq": 12.34, "project_id": 123}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        coef_retreat_dict = BesCostRetreatInfoDict()
        coef_retreat_dict.append(**{"userid": 18367347, "flow": "1288_tu", "coef_ratio": 1.2})
        self.t.feedas.setReloadFile(BesCostRetreatInfoDict, coef_retreat_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "[set_ocpc_feedback_params] hit cost_retreat_info_dict, user[18367347] "\
                "appsid[1288_appsid] tu[1288_tu] and get cost_retreat_tag[1] makeup_ratio[1.200000] "\
                "and change reach_coef to[1.200000] price_coef to[1.200000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[set_ocpc_feedback_params] unitid[18367347] reach_adjust_coe[1.200000] "\
                "price_adjust_coe[1.200000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_bid_exit] adv[18367347] bid[0] is higher than bid_trace[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_bid_exit] adv[18367347] bid is [0] with cost_retreat_tag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBidExitWhitelist(self):
        """test testBidExitWhitelist"""
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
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
        
        confdict = {
            "search_id": 1,
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 4,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": general_trans_data,
            "shown_info": "",
            "req_print": "wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        results = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.001202, "pv": 1, "is_pv_conf": False}]}]
        results_roiq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 2.00, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesDeeproiqData(results)
        self.t.new_predictor_stub.setFeedBesRoiqData(results_roiq)

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_sonar_trace":"1",
            "DYNC_bes_add_feedback_agg_log":"1",
            "DYNC_enable_bes_roiq_cache_calibrate": "1",
            "DYNC_enable_bes_ocpc_deep_obid":"1",
            "DYNC_ocpc_deep_trans_info":"1",
            "DYNC_enable_feedbesroihq": "1",
            "DYNC_feedbes_roiq": "1",
            "DYNC_add_bes_cache": 1,
            "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
            "DYNC_add_bes_cache_log": 1,
            "DYNC_enable_bes_deep_roiq_calibrate": 1,
            "DYNC_bes_get_cost_retreat_info":"1",
            "DYNC_enable_bid_exit_whitelist":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_ocpx_feedback_srcids", "1092,1251,1288")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_ocpc_deep_obid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "ocpx_process_post_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_bid_exit].alive", 1)
        
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_deeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
        "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedroiq_general].enabled", 0)
        
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id": 18367347, "bid_type": 3, "ocpc_level": 2, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, "ocpc_bid": 10000,  
                    "general_trans_info": {"trans_id": 1, "is_ocpc_deep": True, "deep_trans_type": 26,
                        "deep_ocpc_bid": 40000, "cold_hot_adv_sortq": 12.34, "project_id": 123}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        coef_retreat_dict = BesCostRetreatInfoDict()
        coef_retreat_dict.append(**{"userid": 18367347, "flow": "1288_tu", "coef_ratio": 1.2})
        self.t.feedas.setReloadFile(BesCostRetreatInfoDict, coef_retreat_dict)

        eshow_freq_bid_userid_whitelist = EshowFreqBidUseridWhitelist()
        eshow_freq_bid_userid_whitelist.append(**{"user_id": 18367347})
        self.t.feedas.setReloadFile(EshowFreqBidUseridWhitelist, eshow_freq_bid_userid_whitelist)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        
        exp_str = "[bes_bid_exit] adv[18367347] bid[0] is in "\
                "EshowFreqBidUseridWhitelist, continue, and is_eshow_freq_control[128]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testFeedbackShutDownDict(self):
        """testFeedbackShutDownDict"""

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_bes_pack_src_adv_add_adv_cmatch_exp":"1", # temp fix
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_sonar_trace":"1",
            "DYNC_bes_add_feedback_agg_log":"1",
            "DYNC_bes_feedback_with_agg":"1",
            "DYNC_bes_ocpc_feedback_shutdown":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id":18367347, "bid_type": 3, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, 
                    "general_trans_info":{"cold_hot_adv_sortq": 12.34, "project_id":123}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        bes_ocpc_feedback_add_dict = BesOcpcFeedbackWithAggDict()
        bes_ocpc_feedback_add_dict.append(**{"feedback_agg_tag":5, "feedback_agg_id":123, \
                 "cmatch":545, "tu":"*", "reach_adjust_coe":1.2, "price_adjust_coe":1.2})
        self.t.feedas.setReloadFile(BesOcpcFeedbackWithAggDict, bes_ocpc_feedback_add_dict)

        bes_ocpc_feedback_shutdown_dict = BesOcpcFeedbackShutDownDict()
        bes_ocpc_feedback_shutdown_dict.append(**{"userid":18367347, "unitid":18367347, \
                 "cmatch":545, "media":"*", "reach_adjust":2.0, "price_adjust":2.0})
        self.t.feedas.setReloadFile(BesOcpcFeedbackShutDownDict, bes_ocpc_feedback_shutdown_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        
        exp_str = "[set_ocpc_feedback_params] read reach_coe[1.200000] price_coef[1.200000] "\
                "for userid[18367347] unit_id[18367347] in cmatch[545] "\
                "app_sid[] tu[] as agg_tag[5] agg_id[123]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "user[18367347] unit[18367347] cmatch[545] appsid[] tu[] meet shutdown ratio" \
                "[2.00] reach_adjust_coe[2.00], price_adjust_coe[2.00]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[set_ocpc_feedback_params] unitid[18367347] reach_adjust_coe[2.000000] "\
                "price_adjust_coe[2.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testFeedbackShutDownDict1(self):
        """testFeedbackShutDownDict1"""

        confdict = {
            "DYNC_simulation_pblog": "1",
            "DYNC_bes_pack_src_adv_add_adv_cmatch_exp":"1", # temp fix
            "DYNC_enable_add_bes_unifide_sortq":"1",
            "DYNC_enable_add_bes_unifide_sortq_simulation":"1",
            "DYNC_enable_add_bes_unifide_sortq_asp":"1",
            "DYNC_enable_project_id":"1",
            "DYNC_enable_sonar_trace":"1",
            "DYNC_bes_add_feedback_agg_log":"1",
            "DYNC_bes_feedback_with_agg":"1",
            "DYNC_bes_ocpc_feedback_shutdown":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id":18367347, "bid_type": 3, 
                    "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347,  
                    "unit_id": 18367347, 
                    "general_trans_info":{"cold_hot_adv_sortq": 12.34, "project_id":123}}]

        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)
        
        bes_ocpc_feedback_add_dict = BesOcpcFeedbackWithAggDict()
        bes_ocpc_feedback_add_dict.append(**{"feedback_agg_tag":5, "feedback_agg_id":123, \
                 "cmatch":545, "tu":"*", "reach_adjust_coe":1.2, "price_adjust_coe":1.2})
        self.t.feedas.setReloadFile(BesOcpcFeedbackWithAggDict, bes_ocpc_feedback_add_dict)

        bes_ocpc_feedback_shutdown_dict = BesOcpcFeedbackShutDownDict()
        bes_ocpc_feedback_shutdown_dict.append(**{"userid":18367347, "unitid":18367347, \
                 "cmatch":500, "media":"*", "reach_adjust":2.0, "price_adjust":2.0})
        self.t.feedas.setReloadFile(BesOcpcFeedbackShutDownDict, bes_ocpc_feedback_shutdown_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        
        exp_str = "[set_ocpc_feedback_params] read reach_coe[1.200000] price_coef[1.200000] "\
                "for userid[18367347] unit_id[18367347] in cmatch[545] "\
                "app_sid[] tu[] as agg_tag[5] agg_id[123]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "user[18367347] unit[18367347] cmatch[545] appsid[] tu[] miss shutdown ratio" \
                "[1.00] reach_adjust_coe[1.20], price_adjust_coe[1.20]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[set_ocpc_feedback_params] unitid[18367347] reach_adjust_coe[1.200000] "\
                "price_adjust_coe[1.200000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
