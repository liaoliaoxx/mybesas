#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@copyright: Baidu Inc
@date: 2023.10.31
"""
from lib.feedasmodule.feedas_import import *
import time

class TestRtaBidAdjust(FeedAsCase):
    """
     rta case
    """
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        self.t.feedas.setGflag("bda_test")
        confdict = {
                "DYNC_component_mt": 1,
                "DYNC_simulation_pblog":1,
                "DYNC_rta_status_into_asplog":1,
                "DYNC_enable_rta_obid_value":1,
                "DYNC_bes_asp_add_rta_obid":1,
                "DYNC_bes_proxy_add_rta_obid":1,
                "DYNC_ignore_provider":"1",
                "DYNC_add_eshop_type": "1",
                "DYNC_add_bes_related_field":"1",
                "DYNC_add_ecom_store_type_to_k_field": "1",
                "DYNC_calc_ad_cpm": "1",
                "DYNC_ad_cpm_layer_fix": "1",
                "DYNC_get_pic_size_from_feedbs_res": "1",
                "DYNC_set_as_product_type":"1",
                "DYNC_bes_thr_filter_pass_miningtype": "1",
                "DYNC_add_adx_trans": "1",
                "DYNC_adx_dmp_info":"1",
                "DYNC_close_old_dmp":"1",
                "DYNC_add_adx_dmp_location":"1",
                "DYNC_bes_target_tag_log": "1", 
                "DYNC_ocpc_feedback":"1",
                "DYNC_auto_media_update_feedas":"1",
                "DYNC_auto_media_feedas_rta": "1",  
                "DYNC_enable_novel_bid_layer":"1",
                "DYNC_bes_gsp_update": "1", 
                "DYNC_novel_bid_layer_new": "1",
                "DYNC_proctect_ad_cpm_by_mincpm":"1",
                "DYNC_proctect_ad_cpm_by_mincpm_fix": "1",
                "DYNC_bes_proctect_ad_cpm":"1",
                "DYNC_bes_mingtou_adjust_ratio":"1",
                "DYNC_adjust_ad_cpm_cmatch_user_id":"1",
                "DYNC_simulation_pblog": "1",
                "DYNC_url_wildcard_rta_convs_control":"1",
                "DYNC_url_wildcard_add_rta_cache_qid":"1",
                "DYNC_support_rta_cpc_bid":"1",
                "DYNC_adv_add_ori_bid": "1",
                "DYNC_add_bes_field":"1",
                "DYNC_bes_media_info":"1",
                "DYNC_feedbes_roiq": "1",
                "DYNC_enable_feedbesroihq": "1",
                "DYNC_bes_update_rta_bid_rise":'1',
                "DYNC_bes_rta_bid_add_thr":'1',
                "DYNC_bes_rta_bid_adv_adjust":'1'
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=send_customercenter_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=recv_customercenter_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=set_bes_adv_support_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=truncate]."
                "plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                                        "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=smart_bid]."
                "plugin_desc[plugin_name=bes_ocpc_bid_ratio_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_bid_trunc].alive", 1) 
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=besroiq_smart_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "ocpx_process_post_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_rta_bid_adjust_ratio", "0.8")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_rta_bid_ratio_thr", "5.0")        

        ##userid词典
        bes_rta_bid_userid_dict = BesRtaBidUseridDict()
        bes_rta_bid_userid_dict.append(**{"user_id": 11, "bid_type":1})
        bes_rta_bid_userid_dict.append(**{"user_id": 22, "bid_type":1})
        bes_rta_bid_userid_dict.append(**{"user_id": 44, "bid_type":3})
        bes_rta_bid_userid_dict.append(**{"user_id": 55, "bid_type":3})
        bes_rta_bid_userid_dict.append(**{"user_id": 66, "bid_type":3})
        bes_rta_bid_userid_dict.append(**{"user_id": 77, "bid_type":3})
        self.t.feedas.setReloadFile(BesRtaBidUseridDict, bes_rta_bid_userid_dict)

    def testProxyRtaObidValueType(self):
        """test proxy rta obid value type"""
        results = [{"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        general_trans_data = '{"data_type":"feedas",' \
                        '"trans_info_list":[{"key":"beid","value":"111111" },'\
                             '{"key":"device_id", "value":"idfa_test_123" },'\
                             '{"key":"fc_mt_whitelist_new","value_list":['\
                                                   '{"key":"mt_id_1", "value":"3177"},' \
                                                   '{"key":"mt_id_2", "value":"3177"}]}]}'

        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"idea_id": 1, "bid": 1000, "ad_type": 188, "user_id": 11, "plan_id": 11, "ocpc_bid":0,\
                    "unit_id": 11, "match_type": 20, "rta_status":19, "rta_bid_rise": 1.2, "bid_type": 1,\
                    "rta_bid_type": 1, "ori_ocpc_bid": 0, "rta_cache_qid": 12345, "ori_bid": 123},
                {"idea_id": 2, "bid": 2000, "ad_type": 188, "user_id": 22, "plan_id": 22, "ocpc_bid":0,\
                    "unit_id": 22, "match_type": 20, "rta_status":19, "rta_bid_rise": 1.2, "bid_type": 1,\
                    "rta_bid_type": 1, "ori_ocpc_bid": 0, "rta_cache_qid": 12345, "ori_bid": 456},
                {"idea_id": 3, "bid": 5000, "ad_type": 188, "user_id": 33, "plan_id": 33, "ocpc_bid":0,\
                    "unit_id": 33, "match_type": 20, "rta_status":19, "rta_bid_rise": 1.2, "bid_type": 1,\
                    "rta_bid_type": 1, "ori_ocpc_bid": 0, "rta_cache_qid": 12345, "ori_bid": 66},
                {"idea_id": 4, "bid": 4200, "ad_type": 188, "user_id": 44, "plan_id": 44, "ocpc_bid":1800,\
                    "unit_id": 44, "match_type": 20, "rta_status":19, "rta_bid_rise": 1.2, "bid_type": 3,\
                    "rta_bid_type": 1, "ori_ocpc_bid": 4000, "rta_cache_qid": 12345, "ori_bid": 0, "ocpc_level": 2},
                {"idea_id": 5, "bid": 800, "ad_type": 188, "user_id": 55, "plan_id": 55, "ocpc_bid":18000,\
                    "unit_id": 55, "match_type": 20, "rta_status":19, "rta_bid_rise": 1.2, "bid_type": 3,\
                    "rta_bid_type": 1, "ori_ocpc_bid": 4000, "rta_cache_qid": 12345, "ori_bid": 0,\
                    "ocpc_level": 2, "roi_q_value":50000},
                {"idea_id": 6, "bid": 4200, "ad_type": 188, "user_id": 66, "plan_id": 66, "ocpc_bid":1800,\
                    "unit_id": 66, "match_type": 20, "rta_status":19, "rta_bid_rise": 1.2, "bid_type": 3,\
                    "rta_bid_type": 1, "ori_ocpc_bid": 4000, "rta_cache_qid": 12345, "ori_bid": 0, "ocpc_level": 2},
                {"idea_id": 7, "bid": 800, "ad_type": 188, "user_id": 77, "plan_id": 77, "ocpc_bid":300000,\
                    "unit_id": 55, "match_type": 20, "rta_status":19, "rta_bid_rise": 1.2, "bid_type": 3,\
                    "rta_bid_type": 1, "ori_ocpc_bid": 4000, "rta_cache_qid": 12345, "ori_bid": 0,\
                    "ocpc_level": 2, "roi_q_value":50000}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        confdict = {
            "search_id":1,
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        
         #命中cpc词典，设置pv_cpc_bid
        exp_str = "feedproxy adv[11] get rta_bid_type[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedproxy adv[11] get ori_bid[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set pv_cpc_rta_bid[1000] adv[11] bid_type[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedproxy adv[22] get rta_bid_type[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedproxy adv[22] get ori_bid[456]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set pv_cpc_rta_bid[2000] adv[22] bid_type[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ##ocpc广告调整bidratio
        exp_str = "feedproxy adv[44] get rta_bid_type[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedproxy adv[44] get ori_ocpc_bid[4000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_ocpc_bid_ratio_support] calc adv[44] ocpc_bid[1800] roiq[40000] -> bid[72]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_ocpc_bid_ratio_support] adv[44] set rta_bid_ratio[5.000] by bes_rta_bid_ratio_thr[5.000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_ocpc_bid_ratio_support] adv[44] adjust ocpc_bid_ratio[6.500] "\
                "with bes_rta_bid_adjust_ratio[0.800] * pv_cpc_bid[2000] / bid[72] -> rta_bid_ratio[5.000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "feedproxy adv[55] get rta_bid_type[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "feedproxy adv[55] get ori_ocpc_bid[4000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_ocpc_bid_ratio_support] calc adv[55] ocpc_bid[18000] roiq[80000] -> bid[1440]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_ocpc_bid_ratio_support] adv[55] adjust ocpc_bid_ratio[1.444] "\
                "with bes_rta_bid_adjust_ratio[0.800] * pv_cpc_bid[2000] / bid[1440] -> rta_bid_ratio[1.111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #6 计算bid=0, 无需调整
        exp_str = "[bes_ocpc_bid_ratio_support] calc adv[66] ocpc_bid[1800] roiq[0] -> bid[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # 7 计算bid大于pv_cpc_bid, ratio=1.0
        exp_str = "[bes_ocpc_bid_ratio_support] calc adv[77] ocpc_bid[300000] roiq[80000] -> bid[24000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_ocpc_bid_ratio_support] adv[77] adjust ocpc_bid_ratio[1.300] "\
                "with bes_rta_bid_adjust_ratio[0.800] * pv_cpc_bid[2000] / bid[24000] -> rta_bid_ratio[1.000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


