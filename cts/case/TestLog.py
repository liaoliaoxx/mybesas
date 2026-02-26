#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: xujiaheng01
@copyright: Baidu Inc
@date: 2022.08.17
"""
from lib.feedasmodule.feedas_import import *
import time

class TestCrowd(FeedAsCase):
    """
    test_wechat
    """
    OWNER = "xujiaheng01"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """
        test
        """
        self.general_trans_data = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "device_id", "value": "0000955C-35B0-405F-884A-6E136FBA506E"},
                    {"key": "fenrun_1288", "value_list":[
                        {"key": "wi", "value": "1288_wi"},
                        {"key": "fn", "value": "1288_fn"},
                        {"key": "ctk", "value": "1288_ctk"},
                        {"key": "tu", "value": "1288_tu"},
                        {"key": "tm", "value": "1288_tm"},
                        {"key": "acid", "value": "1288_acid"},
                        {"key": "sdk_v", "value": "1288_sdkv"},
                        {"key": "ssp", "value": "1288_ssp"},
                        {"key": "td", "value": "1288_td"},
                        {"key": "ch", "value": "1288_ch"},
                        {"key": "nttp", "value": "1288_nttp"},
                        {"key": "app_sid", "value": "1288_appsid"}
                        ]
                    },
                    {"key": "device_id_encrypt_type", "value": "0"},
                    {"key": "device_id_type", "value": "0"},
                    {"key": "device_id_is_use_oaid", "value": "false"},
                    {"key": "mt_group", "value": 
                        '[{"mt":"16515","size_group":[{"height":"1920","width":"1080"}]},'
                        '{"mt":"3176","size_group":[{"height":"1920","width":"1080"}]},'
                        '{"mt":"3177","size_group":[{"height":"1920","width":"1080"}]}]'},
                ]
        }

        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data),
            "shown_info": "",
            "req_print": "wosid:2;cuid:t_A377367517B4C7570DE8A5B1EB191DD2|0"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # strategy plugin
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                                        "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("whole_log", \
                "log_conf[cmatch=0].log_persent_bid", 100)
        self.t.feedas.ModifyConfByCfmod("whole_log", \
                "log_conf[cmatch=0].enable_bid_float", 1)


        # fenrun switches
        confdict = {
            "DYNC_add_bes_level": "1",
            "DYNC_calc_ad_cpm": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # predictor
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_new].plugin_params.minbid", 10)


        # obid
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_ocpc_shallow_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid]."\
                "plugin_params.ocpc_bid_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid]."\
                "plugin_params.calibration_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid]."\
                "plugin_params.ann_ocpc_bid_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid]."\
                "plugin_params.enable_ocpc_virtual_mt_smart_bid", 0)

        
        confdict = {
                # roiq
                "DYNC_add_bes_field":"1",
                "DYNC_bes_media_info":"1",
                "DYNC_enable_feedbesroihq": "1",

                # 一价
                "DYNC_bes_change_gfp": 1,

                # device id 
                "DYNC_fix_deviceid_to_imei": 1,
                "DYNC_url_wildcard_oaid": 1,
                # mt whitelist
                "DYNC_add_mt_whitelist_new": 1, 
                "DYNC_mt_mulit_size_info": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("feedbes_roiq")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)

        # adcpm
        
        # 一价
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_boost_bid_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gfp_bes].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gsp_bes].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1288].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_mincpm_price].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1288].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 0)

        
        # transfer_ratio
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.cpm_ue_thresh", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.transfer_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.wctr", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.multarget_ctr_ctrq_sort_t", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.multarget_clkq_ctrq_sort_t", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.wclkq", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.clkq_sort_t", 1.0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=prepare]" \
                ".plugin_desc[plugin_name=transfer_ratio].alive", 0)

        # roiq
        self.predictor_roiq_stub = [
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

        ]
        self.t.new_predictor_stub.setFeedBesRoiqData(self.predictor_roiq_stub)

        # 一价
        first_price_dict = BesGeneralizedFirstPriceDict()
        first_price_dict.append(**{"cmatch":700, "app_sid":"*", "tu":"*", "cpx_price_ratio":1.0})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, first_price_dict)

        # ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":100001, "ctrq":50000})
        idea_ctrq_dict.append(**{"idea_id":100002, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":100003, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":100004, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":100005, "ctrq":30000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)


        # proxy
        self.proxy_stub = [
            {"user_id":100001, "unit_id":100001, "winfo_id":100001, "idea_id":100001, 
                "trans_type":3, "ad_lib_src":4, "mining_type":10, "mt_id": 3176,
                "bid":100, "bid_type":3, "ocpc_level":2, "ocpc_bid":10000, "roi_q_value":1000,
                },
        ]

        self.feedproxydata = FeedAsFeedProxyStubData()
        self.feedproxydata.setAd(len(self.proxy_stub), self.proxy_stub)
        self.t.feedproxystub.setFPData(self.feedproxydata)

        # current

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=appsid_crowd_bid_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=appsid_crowd_adcpm_support].alive", 1)


        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "iaa_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=iaa_filter].alive", 1)

        # buysell switches
        self.t.feedas.setGflag("enable_whole_log")
        confdict = {
            "DYNC_move_plugin_to_data_prepare_parallel": 1,
            "DYNC_buy_sell_interact_with_redis": 1,
            "DYNC_whole_log_v1": 1,
            "DYNC_buy_sell_asp_log_v4": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)


    def testBuySell1(self):
        """
        buy sell 1
        """
        # set feedproxy stub

        # set dict
        dict0 = AppsidCrowdTag()
        dict0.append(**{"app_sid":"1288_appsid", "device_id":"0000955C-35B0-405F-884A-6E136FBA506E", "tag":2001})
        self.t.feedas.setReloadFile(AppsidCrowdTag, dict0)

        dict1 = BuySellCrowdMiningType()
        dict1.append(**{"crowd_tag":2001, "mining_type":1108})
        self.t.feedas.setReloadFile(BuySellCrowdMiningType, dict1)

        dict2 = BuySellUseridTag()
        dict2.append(**{"user_id":0, "tag":0})
        dict2.append(**{"user_id":100005, "tag":1001})
        self.t.feedas.setReloadFile(BuySellUseridTag, dict2)

        dict3 = BuySellBudgetTag()
        dict3.append(**{"user_tag":0, "f_type":4, "trans_type":3, "tag":1})
        dict3.append(**{"user_tag":0, "f_type":4, "trans_type":0, "tag":2})
        dict3.append(**{"user_tag":0, "f_type":65536, "trans_type":3, "tag":3})
        dict3.append(**{"user_tag":0, "f_type":65536, "trans_type":0, "tag":4})
        self.t.feedas.setReloadFile(BuySellBudgetTag, dict3)

        dict4 = AppsidCrowdBidNew()
        dict4.append(**{"cmatch":0, "app_sid":"1288_appsid", "tu":"*", "budget_tag":1, 
                "crowd_tag":2001, "bid_ratio":1.1, "bid_delta":10})
        dict4.append(**{"cmatch":0, "app_sid":"1288_appsid", "tu":"*", "budget_tag":2, 
                "crowd_tag":2001, "bid_ratio":1.2, "bid_delta":10})
        dict4.append(**{"cmatch":0, "app_sid":"1288_appsid", "tu":"*", "budget_tag":3, 
                "crowd_tag":2001, "bid_ratio":1.3, "bid_delta":10})
        dict4.append(**{"cmatch":0, "app_sid":"1288_appsid", "tu":"*", "budget_tag":4, 
                "crowd_tag":2001, "bid_ratio":1.4, "bid_delta":10})
        self.t.feedas.setReloadFile(AppsidCrowdBidNew, dict4)

        dict5 = AppsidCrowdAdcpmMode()
        dict5.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"*", 
                        "t_adcpm":30000000, "mode":46, "t_max_adcpm":40000000})
        self.t.feedas.setReloadFile(AppsidCrowdAdcpmMode, dict5)

        dict6 = BuySellCustTag()
        dict6.append(**{"user_id":0, "f_type":65535, "trans_type":0, "bid_flag":1, "tag":2})
        dict6.append(**{"user_id":0, "f_type":65535, "trans_type":0, "bid_flag":0, "tag":1})
        self.t.feedas.setReloadFile(BuySellCustTag, dict6)

        dict7 = AppsidCrowdAdcpmNew()
        dict7.append(**{"cmatch":700, "app_sid":"*", "tu":"*", "crowd_tag":2001, "cust_tag":2,
                "adcpm_thr":2000000, "adcpm_ratio": 1.5, "adcpm_delta":100000, "max_ratio":10})
        dict7.append(**{"cmatch":700, "app_sid":"*", "tu":"*", "crowd_tag":2001, "cust_tag":1,
                "adcpm_thr":2000000, "adcpm_ratio": 5, "adcpm_delta":15000000, "max_ratio":7})
        self.t.feedas.setReloadFile(AppsidCrowdAdcpmNew, dict7)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            ":560 appsid_crowd_adcpm_support:",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    
    def testBuySell2(self):
        """
        buy sell 2
        """
        # set feedproxy stub
        
        confdict = {
            "DYNC_whole_log_v3_bid_floatize": 1, 
            "DYNC_bes_get_tu_reach_coe": 1, 
            "DYNC_enable_bes_ocpx_feedback": 1,
            "DYNC_ocpc_feedback": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_ocpx_feedback_srcids", "1288") 

        # set dict
        dict0 = AppsidCrowdTag()
        dict0.append(**{"app_sid":"1288_appsid", "device_id":"0000955C-35B0-405F-884A-6E136FBA506E", "tag":2001})
        self.t.feedas.setReloadFile(AppsidCrowdTag, dict0)

        dict1 = BuySellCrowdMiningType()
        dict1.append(**{"crowd_tag":2001, "mining_type":1108})
        self.t.feedas.setReloadFile(BuySellCrowdMiningType, dict1)

        dict2 = BuySellUseridTag()
        dict2.append(**{"user_id":0, "tag":0})
        dict2.append(**{"user_id":100005, "tag":1001})
        self.t.feedas.setReloadFile(BuySellUseridTag, dict2)

        dict3 = BuySellBudgetTag()
        dict3.append(**{"user_tag":0, "f_type":4, "trans_type":3, "tag":1})
        dict3.append(**{"user_tag":0, "f_type":4, "trans_type":0, "tag":2})
        dict3.append(**{"user_tag":0, "f_type":65536, "trans_type":3, "tag":3})
        dict3.append(**{"user_tag":0, "f_type":65536, "trans_type":0, "tag":4})
        self.t.feedas.setReloadFile(BuySellBudgetTag, dict3)

        dict4 = AppsidCrowdBidNew()
        dict4.append(**{"cmatch":0, "app_sid":"1288_appsid", "tu":"*", "budget_tag":1, 
                "crowd_tag":2001, "bid_ratio":1.1, "bid_delta":10})
        dict4.append(**{"cmatch":0, "app_sid":"1288_appsid", "tu":"*", "budget_tag":2, 
                "crowd_tag":2001, "bid_ratio":1.2, "bid_delta":10})
        dict4.append(**{"cmatch":0, "app_sid":"1288_appsid", "tu":"*", "budget_tag":3, 
                "crowd_tag":2001, "bid_ratio":1.3, "bid_delta":10})
        dict4.append(**{"cmatch":0, "app_sid":"1288_appsid", "tu":"*", "budget_tag":4, 
                "crowd_tag":2001, "bid_ratio":1.4, "bid_delta":10})
        self.t.feedas.setReloadFile(AppsidCrowdBidNew, dict4)

        dict5 = AppsidCrowdAdcpmMode()
        dict5.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"*", 
                        "t_adcpm":30000000, "mode":46, "t_max_adcpm":40000000})
        self.t.feedas.setReloadFile(AppsidCrowdAdcpmMode, dict5)

        dict6 = BuySellCustTag()
        dict6.append(**{"user_id":0, "f_type":65535, "trans_type":0, "bid_flag":1, "tag":2})
        dict6.append(**{"user_id":0, "f_type":65535, "trans_type":0, "bid_flag":0, "tag":1})
        self.t.feedas.setReloadFile(BuySellCustTag, dict6)

        dict7 = AppsidCrowdAdcpmNew()
        dict7.append(**{"cmatch":700, "app_sid":"*", "tu":"*", "crowd_tag":2001, "cust_tag":2,
                "adcpm_thr":2000000, "adcpm_ratio": 1.5, "adcpm_delta":100000, "max_ratio":10})
        dict7.append(**{"cmatch":700, "app_sid":"*", "tu":"*", "crowd_tag":2001, "cust_tag":1,
                "adcpm_thr":2000000, "adcpm_ratio": 5, "adcpm_delta":15000000, "max_ratio":7})
        self.t.feedas.setReloadFile(AppsidCrowdAdcpmNew, dict7)

        dict8 = BesOcpcFeedbackDictByTuDict()
        dict8.append(**{"unit_id":100001, "tu":"1288_tu", "factor_tag":100, 
                "reach_adjust_coe":1.111, "price_adjust_coe":1.0})
        self.t.feedas.setReloadFile(BesOcpcFeedbackDictByTuDict, dict8)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            # 如果没切换bid_float的话，这里是 500 * 1.111 = 555 * 1.1 + 10 = 620
            # 切换后 500 * 1.111 = 555.5 * 1.1 + 10 = 621.05555
            ":621 appsid_crowd_adcpm_support:",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    
    def testBuySell3(self):
        """
        buy sell 3
        """
        # set feedproxy stub


        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "thr_filter_new")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=thr_filter_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=43].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=thr_filter].alive", 0)
        
        confdict = {
            "DYNC_whole_log_v3_bid_floatize": 1, 
            "DYNC_bes_get_tu_reach_coe": 1, 
            "DYNC_enable_bes_ocpx_feedback": 1,
            "DYNC_ocpc_feedback": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        d0 = BaseMincpmDict()
        d0.append(**{"dim":3, "cmatch":0, "media":"*", "mincpm":2000})
        self.t.feedas.setReloadFile(BaseMincpmDict, d0)
        
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_ocpx_feedback_srcids", "1288") 

        # set dict

        dict8 = BesOcpcFeedbackDictByTuDict()
        dict8.append(**{"unit_id":100001, "tu":"1288_tu", "factor_tag":100, 
                "reach_adjust_coe":0.001, "price_adjust_coe":1.0})
        self.t.feedas.setReloadFile(BesOcpcFeedbackDictByTuDict, dict8)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "adv[100001] bid[0.50] minbid[5], cpm[2500.00] mincpm[2000]",
            "adv[100001] bid less than minbid[5], but cpm fit"
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))