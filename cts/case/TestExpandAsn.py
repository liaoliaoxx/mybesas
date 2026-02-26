#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: xujiaheng01
@copyright: Baidu Inc
@date: 2023.10.27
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
                    {"key": "ori_fc_ratio", "value": "0.6"},
                    {"key": "ee_ratio", "value": "0.9"},
                    {"key": "ee_fc_label", "value": "2"},
                    {"key": "mt_comp_list", "value": "4,5,6"},
                    {"key": "I", "value": "20000"},
                    {"key": "mt_group", "value": 
                        '[{"mt":"16515","size_group":[{"height":"1920","width":"1080"}]},'
                        '{"mt":"3176","size_group":[{"height":"1920","width":"1080"}]},'
                        '{"mt":"3177","size_group":[{"height":"1920","width":"1080"}]}]'},
                ]
        }

        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 1,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data),
            "shown_info": "",
            "province":10, "city":11,
            "pid":10, "cid":11,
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_new].alive", 1)


        # obid
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_ocpc_shallow_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_ocpc_deep_obid].alive", 1)

        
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
                "DYNC_buy_sell_package_fix": 1,

                # device id 
                "DYNC_fix_deviceid_to_imei": 1,
                "DYNC_url_wildcard_oaid": 1,
                # mt whitelist
                "DYNC_add_mt_whitelist_new": 1, 
                "DYNC_mt_mulit_size_info": 1,

                # 竞败
                "DYNC_enable_parse_competition_info": 1,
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
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.1, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.1, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.1, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.1, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.1, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.1, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.1, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.1, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.1, "pv": 1, "is_pv_conf": False}]},

        ]
        self.t.new_predictor_stub.setFeedBesRoiqData(self.predictor_roiq_stub)

        # 一价
        first_price_dict = BesGeneralizedFirstPriceDict()
        first_price_dict.append(**{"cmatch":700, "app_sid":"*", "tu":"*", "cpx_price_ratio":1.0})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, first_price_dict)

        # ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":100001, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":100002, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":100003, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":100004, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":100005, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":100006, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":100007, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":100008, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":100009, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # proxy
        self.proxy_stub = [
            {"user_id":100001, "unit_id":100001, "winfo_id":100001, "idea_id":100001, 
                "trans_type":3, "ad_lib_src":4, "mining_type":10, "apk_name": "hehe",
                "bid":100, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, "roi_q_value":1000,
                "general_trans_info":{"skip_media_package": 1},
                },
            {"user_id":100002, "unit_id":100002, "winfo_id":100002, "idea_id":100002, 
                "trans_type":5, "ad_lib_src":4, "mining_type":10,
                "bid":50, "bid_type":3, "ocpc_level":2, "ocpc_bid":2000, "roi_q_value":1000,
                "general_trans_info":{"skip_media_package": 2, "is_ocpc_deep": True,
                    "deep_trans_type": 27, "deep_ocpc_bid": 40000,},
                },
            {"user_id":100003, "unit_id":100003, "winfo_id":100003, "idea_id":100003, 
                "trans_type":3, "ad_lib_src":5, "mining_type":10, "apk_name": "xixi",
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":200000, "roi_q_value":1000,
                "general_trans_info":{"skip_media_package": 3, "is_ocpc_deep": True,
                    "deep_trans_type": 27, "deep_ocpc_bid": 40000,},
                },
            {"user_id":100004, "unit_id":100004, "winfo_id":100004, "idea_id":100004, 
                "trans_type":5, "ad_lib_src":5, "mining_type":10, "apk_name": "hehe",
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":2000, "roi_q_value":1000,
                "general_trans_info":{"skip_media_package": 4},
                },
            {"user_id":100005, "unit_id":100005, "winfo_id":100005, "idea_id":100005, 
                "trans_type":3, "ad_lib_src":4, "mining_type":10, "apk_name": "haha",
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":200, "roi_q_value":1000,
                "general_trans_info":{"skip_media_package": 5},
                },
            {"user_id":100006, "unit_id":100006, "winfo_id":100006, "idea_id":100006,
                "trans_type":3, "ad_lib_src":4, "mining_type":10, "apk_name": "haha",
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":5000, "roi_q_value":1000,
                },
            {"user_id":100007, "unit_id":100007, "winfo_id":100007, "idea_id":100007,
                "trans_type":3, "ad_lib_src":4, "mining_type":10, 
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":5000, "roi_q_value":1000,
                },
            {"user_id":100008, "unit_id":100008, "winfo_id":100008, "idea_id":100008,
                "trans_type":3, "ad_lib_src":4, "mining_type":10, 
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":5000, "roi_q_value":1000,
                },
            {"user_id":100009, "unit_id":100009, "winfo_id":100009, "idea_id":100009,
                "trans_type":3, "ad_lib_src":4, "mining_type":10, 
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":5000, "roi_q_value":1000,
                }
        ]

        self.feedproxydata = FeedAsFeedProxyStubData()
        self.feedproxydata.setAd(len(self.proxy_stub), self.proxy_stub)
        self.t.feedproxystub.setFPData(self.feedproxydata)

        # current

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=bes_boost_set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=bes_boost_cpm_support].alive", 1)
                
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=appsid_crowd_bid_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_trade_tu_bid_ratio].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_trunc_bid_by_bidtype].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_boost_bid_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.35)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_all_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_jinrong_adcpm_limit].alive", 1)
                
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "iaa_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=iaa_filter].alive", 1)


        
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=smart_bid].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=smart_bid]" \
                ".plugin_desc[-1].plugin_name", "adjust_bid_by_q_buk")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=smart_bid]" \
                ".plugin_desc[plugin_name=adjust_bid_by_q_buk].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=calc_score]." \
                "plugin_desc[plugin_name=mt_comp_exit].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_adcpm_ratio_exit].alive", 1)
        
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "thr_filter_new")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=thr_filter_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=filter]." \
                "plugin_desc[plugin_name=thr_filter].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=effective_interaction_set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=filter]." \
                "plugin_desc[plugin_name=deeproiq_filter].alive", 1)
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 1)
                
        # buysell switches
        confdict = {
            "DYNC_move_plugin_to_data_prepare_parallel": 1,
            "DYNC_bes_bidding_ee_v1": 1,
            "DYNC_enable_asn_expand": 1,
            "DYNC_expand_asn_fix_v1": 1,
            "DYNC_expand_asn_fix_v2": 1,

            # shows mock
            "DYNC_interaction_with_time_series_shows": 1,
            "DYNC_effectvie_interaction_append_mock_cvrq": 1,

            # deep roiq filter
            "DYNC_ocpc_deep_trans_info": 1,
            "DYNC_bes_user_flow_miningtype_deep_thr": 1,
            "DYNC_bes_deeproiq_thr_append_log": 1,

            # apk
            "DYNC_enable_apk_name_pv_filter": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

    def testExpandAsn(self):
        """test asn expand"""

        confdict = {
        }

        self.t.feedas.setConfsValue("switches", **confdict)
        # set dict
        d0 = BaseMincpmDict()
        d0.append(**{"dim":3, "cmatch":0, "media":"*", "mincpm":500000})
        self.t.feedas.setReloadFile(BaseMincpmDict, d0)

        d0 = ExpandAsnParams()
        d0.append(**{"cmatch":700, "media":"*", "expand_quota": 2, "expand_filter_list":"[\t15\t127\t21\t70\t172\t]"})
        self.t.feedas.setReloadFile(ExpandAsnParams, d0)

        d0 = EffectiveInteractionShowsSeriesDict()
        d0.append(**{"id_tag": 2, "ad_id": 100001, "flow": "1288_tu", "miningtype": 0,
            "q_tag": 2, "q_thr": 0, "pv_limit": 1000, "time_series": "20#30#40"})
        #d0.append(**{"id_tag": 2, "ad_id": 100002, "flow": "1288_tu", "miningtype": 0,
        #    "q_tag": 2, "q_thr": 0, "pv_limit": 1000, "time_series": "20#30#40"})
        d0.append(**{"id_tag": 2, "ad_id": 100003, "flow": "1288_tu", "miningtype": 0,
            "q_tag": 2, "q_thr": 0, "pv_limit": 1000, "time_series": "20#30#40"})
        d0.append(**{"id_tag": 2, "ad_id": 100004, "flow": "1288_tu", "miningtype": 0,
            "q_tag": 2, "q_thr": 0, "pv_limit": 1000, "time_series": "20#30#40"})
        d0.append(**{"id_tag": 2, "ad_id": 100005, "flow": "1288_tu", "miningtype": 0,
            "q_tag": 2, "q_thr": 0, "pv_limit": 1000, "time_series": "20#30#40"})
        self.t.feedas.setReloadFile(EffectiveInteractionShowsSeriesDict, d0)


        d0 = BesDeepRoiqMiningFilterDict()
        d0.append(**{"id_tag": 3, "ad_id": 100002, "deep_trans_type": 27,
                "flow": "1288_tu", "miningtype": 0, "deeproiq_thr": 200000})
        d0.append(**{"id_tag": 3, "ad_id": 100003, "deep_trans_type": 27,
                "flow": "1288_tu", "miningtype": 0, "deeproiq_thr": 200000})
        self.t.feedas.setReloadFile(BesDeepRoiqMiningFilterDict, d0)

        d0 = DeeproiqFilterDict()
        d0.append(**{"key":3, "cmatch":700, "deep_trans_type":27, "ad_id":100003, \
                "deeproiq_thr":300000})
        d0.append(**{"key":3, "cmatch":700, "deep_trans_type":27, "ad_id":100002, \
                "deeproiq_thr":300000})
        self.t.feedas.setReloadFile(DeeproiqFilterDict, d0)

        d0 = ExpandAsnApproveDict()
        d0.append(**{"media":"1288_appsid", "userid":100001, "mining_type":10})
        d0.append(**{"media":"1288_appsid", "userid":100002, "mining_type":10})
        d0.append(**{"media":"1288_appsid", "userid":100003, "mining_type":10})
        d0.append(**{"media":"1288_appsid", "userid":100005, "mining_type":10})
        self.t.feedas.setReloadFile(ExpandAsnApproveDict, d0)



        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] hit asn",
            "enable hack filter_id[70]",

            "delete adv[100002], reason[172]",
            "recall adv[100003] for expand asn, filter_id[172]",
            "delete adv[100004], reason[70]",
            "recall adv[100001] for expand asn, filter_id[70]",

            # 此时的序 6 7 8 9 3 5 1
            "idea_id:100006, price:500, rank:0, bid:500, ad_cpm: 5000000",
            "idea_id:100003, price:20000, rank:0, bid:20000, ad_cpm: 200000000",
            "delete adv[100007], reason[21]",
            "delete adv[100008], reason[21]",
            "delete adv[100009], reason[21]",
            "delete adv[100005], reason[70]",

            "ad_extra_info_pb set bes_asn_augment_tag[0], adv[100006]",
            "ad_extra_info_pb set bes_asn_augment_tag[1], adv[100003]",
            "ad_extra_info_pb set bes_asn_augment_tag[1], adv[100001]",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))