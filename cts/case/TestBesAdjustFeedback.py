#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: xxx
@copyright: Baidu Inc
@date: 2023.11.16
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesAdjustFeedback(FeedAsCase):
    """
    TestBesAdjustFeedback
    """
    OWNER = "xxx"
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
                    {"key": "device_id_is_use_oaid", "value": "false"}
                ]
        }

        self.general_trans_data_tu1288 = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "device_id", "value": "0000955C-35B0-405F-884A-6E136FBA506E"},
                    {"key": "fenrun_1288", "value_list":[
                        {"key": "tu", "value": "1288_tu"},
                        {"key": "app_sid", "value": "1288_appsid"}
                        ]
                    }
                ]
        }

        self.general_trans_data_tu1301 = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "device_id", "value": "0000955C-35B0-405F-884A-6E136FBA506E"},
                    {"key": "fenrun_1301", "value_list":[
                        {"key": "tu", "value": "1301_tu"},
                        {"key": "app_sid", "value": "1301_appsid"}
                        ]
                    }
                ]
        }

        self.general_trans_data_tu1408 = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "device_id", "value": "0000955C-35B0-405F-884A-6E136FBA506E"},
                    {"key": "fenrun_1408", "value_list":[
                        {"key": "tu", "value": "1408_tu"},
                        {"key": "app_sid", "value": "1408_appsid"}
                        ]
                    }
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
        self.t.feedas.setGflag("bda_test")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                                        "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", 1)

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
                "gid_conf[gid=43].stra_desc[name=prepare].plugin_desc[plugin_name=" \
                "set_ocpc_to_ocpm_mul_src].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare].plugin_desc[plugin_name=" \
                "mt_comp_set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=persuit_comp_set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_new].plugin_params.minbid", 10)


        # obid
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid].alive", 1)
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

                # ocpm
                "DYNC_bes_ocpc_to_ocpm_v1": 1,
                "DYNC_bes_ocpc_to_ocpm_v2": 1,
                "DYNC_bes_ocpc_to_ocpm_v7": 1,

                # 一价
                "DYNC_bes_change_gfp": 1,

                # 端智能
                "DYNC_bes_mt_comp_level_new": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("feedbes_roiq")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)

        # adcpm
        
        # 一价计费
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

        
        # transfer_ratio打平线上配置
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

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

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
                "trans_type":3, "ad_lib_src":4, "mining_type":10,
                "bid":100, "bid_type":3, "ocpc_level":2, "ocpc_bid":10000, "roi_q_value":1000,
                },
            {"user_id":100002, "unit_id":100002, "winfo_id":100002, "idea_id":100002, 
                "trans_type":5, "ad_lib_src":4, "mining_type":10,
                "bid":50, "bid_type":3, "ocpc_level":2, "ocpc_bid":5000, "roi_q_value":1000,
                },
            {"user_id":100003, "unit_id":100003, "winfo_id":100003, "idea_id":100003, 
                "trans_type":3, "ad_lib_src":5, "mining_type":10,
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":4000, "roi_q_value":1000,
                },
        ]
        # set feedproxy stub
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

        # switches
        confdict = {
            "DYNC_move_plugin_to_data_prepare_parallel": 1,
            "DYNC_buy_sell_interact_with_redis": 1,
            "DYNC_buy_sell_bid_trunc_v1": 1,
            
            "DYNC_ocpc_feedback": 1,
            "DYNC_enable_bes_ocpx_feedback": 1,
            "DYNC_bes_get_tu_reach_coe": 1,
            "DYNC_ocpc_into_k_log": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        

        # feature switches
        confdict = {
            "DYNC_enable_adjust_feedback": 1,
            "DYNC_enable_add_adjust_feedback": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_ocpx_feedback_srcids", "1288,1301,1408")

        # set dict
        dict1 = MtCompLevelNewDict()
        dict1.append(**{"dim": 2, "mt_comp_info": "100001_1288_tu", "deeproiq_thr": 10000,
                "roiq_thr": 0, "comp_level": 3, "pv_limit": 10000, "obid_thr": 0, "ad_cpm_ratio": 1.50,
                "adv_price_ratio": 1})
        dict1.append(**{"dim": 2, "mt_comp_info": "100002_1288_tu", "deeproiq_thr": 10000,
                "roiq_thr": 0, "comp_level": 3, "pv_limit": 10000, "obid_thr": 0, "ad_cpm_ratio": 1.50,
                "adv_price_ratio": 1})
        dict1.append(**{"dim": 2, "mt_comp_info": "100003_1288_tu", "deeproiq_thr": 10000,
                "roiq_thr": 0, "comp_level": 3, "pv_limit": 10000, "obid_thr": 0, "ad_cpm_ratio": 1.50,
                "adv_price_ratio": 1})
        dict1.append(**{"dim": 2, "mt_comp_info": "100004_1288_tu", "deeproiq_thr": 10000,
                "roiq_thr": 0, "comp_level": 1, "pv_limit": 10000, "obid_thr": 0, "ad_cpm_ratio": 1.50,
                "adv_price_ratio": 1})
        dict1.append(**{"dim": 2, "mt_comp_info": "100005_1288_tu", "deeproiq_thr": 10000,
                "roiq_thr": 0, "comp_level": 3, "pv_limit": 10000, "obid_thr": 0, "ad_cpm_ratio": 1.50,
                "adv_price_ratio": 1})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, dict1)


        dict2 = BesOcpcToOcpmMtComp()
        dict2.append(**{"cmatch":700, "trans_type":-1, "userid":100001, "mt_comp_level":3, "skip_persent":100})
        dict2.append(**{"cmatch":700, "trans_type":-1, "userid":100003, "mt_comp_level":3, "skip_persent":0})
        dict2.append(**{"cmatch":700, "trans_type":5, "userid":0, "mt_comp_level":3, "skip_persent":100})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMtComp, dict2)


        # unit*tu反馈
        # ["unit_id", "tu", "factor_tag", "reach_adjust_coe", "price_adjust_coe"]
        dict3 = BesOcpcFeedbackDictByTuDict()
        dict3.append(**{"unit_id":100001, "tu":"1288_tu", "factor_tag":100, 
                "reach_adjust_coe":1.0, "price_adjust_coe":1.0})
        dict3.append(**{"unit_id":100002, "tu":"1288_tu", "factor_tag":100, 
                "reach_adjust_coe":2.0, "price_adjust_coe":1.0})
        dict3.append(**{"unit_id":100003, "tu":"1288_tu", "factor_tag":100, 
                "reach_adjust_coe":2.0, "price_adjust_coe":1.0})

        dict3.append(**{"unit_id":100001, "tu":"1301_tu", "factor_tag":100, 
                "reach_adjust_coe":0.5, "price_adjust_coe":1.0})
        dict3.append(**{"unit_id":100002, "tu":"1301_tu", "factor_tag":100, 
                "reach_adjust_coe":0.5, "price_adjust_coe":1.0})
        dict3.append(**{"unit_id":100003, "tu":"1301_tu", "factor_tag":100, 
                "reach_adjust_coe":2.0, "price_adjust_coe":1.0})

        dict3.append(**{"unit_id":100001, "tu":"1408_tu", "factor_tag":100, 
                "reach_adjust_coe":2.0, "price_adjust_coe":1.0})
        dict3.append(**{"unit_id":100002, "tu":"1408_tu", "factor_tag":100, 
                "reach_adjust_coe":2.0, "price_adjust_coe":1.0})
        dict3.append(**{"unit_id":100003, "tu":"1408_tu", "factor_tag":100, 
                "reach_adjust_coe":2.0, "price_adjust_coe":1.0})

        self.t.feedas.setReloadFile(BesOcpcFeedbackDictByTuDict, dict3)

        # feature dict
        # ["userid", "app_sid", "tu", "reach_adjust", "price_adjust"]
        dict = BesAdjustFeedbackDict()
        dict.append(**{"userid":100001, "app_sid":"1288_appsid", "tu":"1288_tu", 
                "reach_adjust":2.0, "price_adjust":1.0})
        dict.append(**{"userid":100002, "app_sid":"1288_appsid", "tu":"*", 
                "reach_adjust":2.0, "price_adjust":1.0})
        dict.append(**{"userid":100001, "app_sid":"1408_appsid", "tu":"1408_tu", 
                "reach_adjust":0.5, "price_adjust":0.5})
        dict.append(**{"userid":100002, "app_sid":"*", "tu":"1408_tu", 
                "reach_adjust":0.5, "price_adjust":0.5})
        dict.append(**{"userid":100003, "app_sid":"*", "tu":"*", 
                "reach_adjust":2.0, "price_adjust":2.0})
        self.t.feedas.setReloadFile(BesAdjustFeedbackDict, dict)


    def testNewFeature1288(self):
        """
        new feature 1288
        """

        # pv
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 2,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data_tu1288),
            "shown_info": "",
            "req_print": "wosid:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "adv[100001] appsid[1288_appsid] tu[1288_tu] meet[2.00] reach_adjust_coe[2.00], price_adjust_coe[1.00].",
            "adv[100002] appsid[1288_appsid] tu[1288_tu] meet[2.00] reach_adjust_coe[4.00], price_adjust_coe[1.00].",
            "adv[100003] appsid[1288_appsid] tu[1288_tu] miss[1.00] reach_adjust_coe[2.00], price_adjust_coe[1.00]."
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


