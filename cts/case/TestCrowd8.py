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
            "req_num_0": 3,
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
                "general_trans_info":{"skip_media_package": 1},
                },
            {"user_id":100002, "unit_id":100002, "winfo_id":100002, "idea_id":100002, 
                "trans_type":5, "ad_lib_src":4, "mining_type":10,
                "bid":50, "bid_type":3, "ocpc_level":2, "ocpc_bid":5000, "roi_q_value":1000,
                "general_trans_info":{"skip_media_package": 2},
                },
            {"user_id":100003, "unit_id":100003, "winfo_id":100003, "idea_id":100003, 
                "trans_type":3, "ad_lib_src":5, "mining_type":10,
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":4000, "roi_q_value":1000,
                "general_trans_info":{"skip_media_package": 3},
                },
            {"user_id":100004, "unit_id":100004, "winfo_id":100004, "idea_id":100004, 
                "trans_type":5, "ad_lib_src":5, "mining_type":10,
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":1000, "roi_q_value":1000,
                "general_trans_info":{"skip_media_package": 4},
                },
            {"user_id":100005, "unit_id":100005, "winfo_id":100005, "idea_id":100005, 
                "trans_type":3, "ad_lib_src":4, "mining_type":10,
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":5000, "roi_q_value":1000,
                "general_trans_info":{"skip_media_package": 5},
                },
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
                
        # buysell switches
        confdict = {
            "DYNC_move_plugin_to_data_prepare_parallel": 1,
            "DYNC_buy_sell_interact_with_redis": 1,
            "DYNC_buy_sell_bid_trunc_v1": 1,
            
            "DYNC_skip_media_package": 1,
            "DYNC_media_id_mapping_by_userid": 1,
            "DYNC_buy_sell_device_classify": 1,
            "DYNC_buy_sell_asp_log_v7": 1,
            "DYNC_bes_ocpc_bid_limit":1,
            "DYNC_bes_mvp_trade_new": 1,
            "DYNC_bes_mvp_trade_fix": 1,
            "DYNC_buy_sell_mvp_tadcpm": 1,
            "DYNC_buy_sell_fc_support": 1,
            "DYNC_enable_init_ee_ratio": 1,
            "DYNC_enable_eshow_freq_control": 1,
            "DYNC_parse_adx_ee_fc_label": 1,
            "DYNC_bes_bidding_ee_v1": 1,
            "DYNC_enable_ctr_ratio_explore": 1,
            "DYNC_enable_ee_fc_als_normal": 1,
            "DYNC_new_trade_fc_support": 1,
            "DYNC_buy_sell_fix_temp_v6": 1,
            "DYNC_enable_boost_type_bit": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

    def testNewFeature1(self):
        """test ee fc ratio"""
        # set dict

        dict0 = AppsidCrowdTag()
        dict0.append(**{"app_sid":"1288_appsid", "device_id":"0000955C-35B0-405F-884A-6E136FBA506E", "tag":2001})
        self.t.feedas.setReloadFile(AppsidCrowdTag, dict0)

        dict0 = AppsidCrowdFcDict()
        dict0.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"1288_tu", "crowd_tag":2001, 
                "adcpm_thr":10000, "tadcpm":50000000, "max_ratio":20})
        self.t.feedas.setReloadFile(AppsidCrowdFcDict, dict0)

        dict1 = NewTradeFcDict()
        dict1.append(**{"userid":100001, "mining_type":-1, "cmatch":700, "media":"1288_appsid", "buks":"[\t0\t1.0\t]"})
        self.t.feedas.setReloadFile(NewTradeFcDict, dict1)

        bes_ctr_ee_ratio_dict = BesCtrEeRatioDict()
        bes_ctr_ee_ratio_dict.append(**{"flow_type": "700", \
                "ctr_ee_ratio_bucket":"[\t10\t1.0\t200\t0.9\t3000\t0.8\t50000\t0.7\t500000\t0.6\t1000000\t0.5\t]"})
        self.t.feedas.setReloadFile(BesCtrEeRatioDict, bes_ctr_ee_ratio_dict)

        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100001, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100002, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100003, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100004, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "label_prioritys[1] label[4]",
            "label_prioritys[2] label[2]",

            "cmatch[700] adclass[] ctr_ee_ratio_ptr[1]",
            "adv[100001] find ctr bucket[4], ctrq[50000] ctr_thr[500000] ctr_ee_ratio[0.60]",
            "adv[100001] adcpm[25000000] tadcpm[50000000] ee_ratio[2.00]",

            "userid[100001] mining_type[10] roiq[0] hit buk[0], ee_ratio[1.00]",

            "adv[100001] label[4] valid[1] exit[0]",
            "adv[100001] label[4] ee_ratio[2.00] ee_fc_ratio[1.20] ee_fc_adcpm[30000002]",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testNewFeature2(self):
        """test ee fc ratio exit"""
        # set dict
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_boost_type_bit_list", "0,1,2,3,4,6,8,12") 

        dict0 = AppsidCrowdTag()
        dict0.append(**{"app_sid":"1288_appsid", "device_id":"0000955C-35B0-405F-884A-6E136FBA506E", "tag":2001})
        self.t.feedas.setReloadFile(AppsidCrowdTag, dict0)

        dict0 = AppsidCrowdFcDict()
        dict0.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"1288_tu", "crowd_tag":2001, 
                "adcpm_thr":10000, "tadcpm":50000000, "max_ratio":20})
        self.t.feedas.setReloadFile(AppsidCrowdFcDict, dict0)

        bes_ctr_ee_ratio_dict = BesCtrEeRatioDict()
        bes_ctr_ee_ratio_dict.append(**{"flow_type": "700", \
                "ctr_ee_ratio_bucket":"[\t10\t1.0\t200\t0.9\t3000\t0.8\t50000\t0.7\t500000\t0.6\t1000000\t0.5\t]"})
        self.t.feedas.setReloadFile(BesCtrEeRatioDict, bes_ctr_ee_ratio_dict)

        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100001, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100002, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100003, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100004, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)

        dict0 = FcSupportLabelExit()
        dict0.append(**{"userid_key":0, "media":"1288_appsid", "labels":"[\t4\t]"})
        self.t.feedas.setReloadFile(FcSupportLabelExit, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "adv[100001] label[4] valid[1] exit[1]",
            "adv[100001] label[2] valid[1] exit[0]",
            "adv[100001] label[2] ee_ratio[0.63] ee_fc_ratio[0.38] ee_fc_adcpm[9450001]",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testNewFeature3(self):
        """test mt comp"""

        confdict = {
            "DYNC_mt_comp_update": 1,
            "DYNC_buy_sell_asp_log_v8": 1,
            "DYNC_mt_comp_v1_update_acb_thr_by_userid": 1,
            "DYNC_mt_comp_v2_adcpm_ratio_max": 1,
        }

        self.t.feedas.setConfsValue("switches", **confdict)
        # set dict
        self.t.feedas.ModifyConfByCfmod("global_params", "valid_mt_comp_label_min", "0") 
        self.t.feedas.ModifyConfByCfmod("global_params", "valid_mt_comp_label_max", "32") 

        d0 = MediaMtCompLevelCtr()
        d0.append(**{"dim_key":1, "src_id":1288, "media":"1288_appsid", 
                        "mt_comp_pair":"[\t3\t0.6\t1\t4\t0.8\t0\t6\t0.3\t0\t]"})
        self.t.feedas.setReloadFile(MediaMtCompLevelCtr, d0)

        d0 = MtCompLevelNewDict()
        d0.append(**{"dim":2, "mt_comp_info":"100001_1288_tu", "comp_level":3, "deeproiq_thr":0, 
                "roiq_thr":0, "pv_limit":10000, "obid_thr":0, "ad_cpm_ratio":1, "adv_price_ratio":1})
        d0.append(**{"dim":2, "mt_comp_info":"100002_1288_tu", "comp_level":2, "deeproiq_thr":0, 
                "roiq_thr":0, "pv_limit":10000, "obid_thr":0, "ad_cpm_ratio":1, "adv_price_ratio":1})
        d0.append(**{"dim":2, "mt_comp_info":"100003_1288_tu", "comp_level":4, "deeproiq_thr":0, 
                "roiq_thr":0, "pv_limit":10000, "obid_thr":0, "ad_cpm_ratio":1, "adv_price_ratio":1})
        d0.append(**{"dim":2, "mt_comp_info":"100004_1288_tu", "comp_level":6, "deeproiq_thr":0, 
                "roiq_thr":0, "pv_limit":10000, "obid_thr":0, "ad_cpm_ratio":1, "adv_price_ratio":1})
        d0.append(**{"dim":2, "mt_comp_info":"100004_1288_tu", "comp_level":4, "deeproiq_thr":0, 
                "roiq_thr":0, "pv_limit":0, "obid_thr":0, "ad_cpm_ratio":1, "adv_price_ratio":1})
        d0.append(**{"dim":2, "mt_comp_info":"100005_1288_tu", "comp_level":3, "deeproiq_thr":0, 
                "roiq_thr":0, "pv_limit":10000, "obid_thr":0, "ad_cpm_ratio":1, "adv_price_ratio":1})
        d0.append(**{"dim":2, "mt_comp_info":"100005_1288_tu", "comp_level":4, "deeproiq_thr":0, 
                "roiq_thr":0, "pv_limit":10000, "obid_thr":0, "ad_cpm_ratio":1, "adv_price_ratio":1})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, d0)

        d0 = MtCompAcbUseridControlDict()
        d0.append(**{"userid":100001, "media":"1288_appsid", "acb_thr":1000})
        d0.append(**{"userid":100002, "media":"1288_appsid", "acb_thr":10})
        self.t.feedas.setReloadFile(MtCompAcbUseridControlDict, d0)

        d0 = MtCompAdcpmRatioLimit()
        d0.append(**{"media":"1288_appsid", "userid":100003, "mt_comp_level":4, "min_ratio":0.8, "max_ratio":1.2})
        self.t.feedas.setReloadFile(MtCompAdcpmRatioLimit, d0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "appsid[1288_appsid] tu[1288_tu] trans mt_comp_level[4]",
            "appsid[1288_appsid] tu[1288_tu] trans mt_comp_level[5]",
            "appsid[1288_appsid] tu[1288_tu] trans mt_comp_level[6]",

            "appsid[1288_appsid] tu[1288_tu] add mt_comp_level[3]",
            "appsid[1288_appsid] tu[1288_tu] add mt_comp_level[4]",
            "appsid[1288_appsid] tu[1288_tu] add mt_comp_level[6]",

            "cmatch[700] userid[100001] trans_type[3] comp_level[3]",
            "cmatch[700] userid[100002] trans_type[5] comp_level[0]",
            "cmatch[700] userid[100003] trans_type[3] comp_level[4]",
            "cmatch[700] userid[100004] trans_type[5] comp_level[6]",
            "cmatch[700] userid[100005] trans_type[3] comp_level[4]",

            "adv[100001] appsid[1288_appsid] tu[1288_tu] hit[1] acb_thr[1000]",
            "adv[100001] bid[500] is lower than acb_thr[1000]",

            "set userid[100003] mt_comp[4] adclass[] appsid[1288_appsid] tu[1288_tu] ratio[0.80,1.20]",
            "base_ratio[1.00] ratio range[0.80,1.20] final ratio[1.00]"
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testNewFeature4(self):
        """test thr filter"""

        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "thr_filter_new")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=thr_filter_new].alive", 1)

        confdict = {
        }

        self.t.feedas.setConfsValue("switches", **confdict)
        # set dict
        d0 = BaseMincpmDict()
        d0.append(**{"dim":3, "cmatch":0, "media":"*", "mincpm":5000000})
        self.t.feedas.setReloadFile(BaseMincpmDict, d0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            #"trochi_index[0] cmatch[700] appsid[1288_appsid] tu[1288_tu] mincpm[10000]",
            "trochi_index[0] cmatch[700] appsid[1288_appsid] tu[1288_tu] mincpm[5000000]",
            "adv[100003] bid[120.00] minbid[10], cpm[360000.00] mincpm[5000000]",
            "adv[100003] cpm less then mincpm",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_boost_type(self):
        """test"""
        # set dict

        dict0 = AppsidCrowdTag()
        dict0.append(**{"app_sid":"1288_appsid", "device_id":"0000955C-35B0-405F-884A-6E136FBA506E", "tag":2001})
        self.t.feedas.setReloadFile(AppsidCrowdTag, dict0)

        dict0 = AppsidCrowdFcDict()
        dict0.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"1288_tu", "crowd_tag":2001, 
                "adcpm_thr":10000, "tadcpm":50000000, "max_ratio":20})
        self.t.feedas.setReloadFile(AppsidCrowdFcDict, dict0)

        dict1 = NewTradeFcDict()
        dict1.append(**{"userid":100001, "mining_type":-1, "cmatch":700, "media":"1288_appsid", "buks":"[\t0\t1.0\t]"})
        self.t.feedas.setReloadFile(NewTradeFcDict, dict1)

        bes_ctr_ee_ratio_dict = BesCtrEeRatioDict()
        bes_ctr_ee_ratio_dict.append(**{"flow_type": "700", \
                "ctr_ee_ratio_bucket":"[\t10\t1.0\t200\t0.9\t3000\t0.8\t50000\t0.7\t500000\t0.6\t1000000\t0.5\t]"})
        self.t.feedas.setReloadFile(BesCtrEeRatioDict, bes_ctr_ee_ratio_dict)

        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100001, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100002, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100003, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100004, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "label_prioritys[1] label[4]",
            "label_prioritys[2] label[2]",

            "cmatch[700] adclass[] ctr_ee_ratio_ptr[1]",
            "adv[100001] find ctr bucket[4], ctrq[50000] ctr_thr[500000] ctr_ee_ratio[0.60]",
            "buy_sell was bes_support_type_new[0] bes_boost_type[0] "\
                "before update",
            "buy_sell was bes_support_type_new[262144] bes_boost_type[262144] "\
                "after update",
            "adv[100001] adcpm[25000000] tadcpm[50000000] ee_ratio[2.00]"
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testNewFeature5(self):
        """test ee fc ratio label=1 exit"""
        # set dict
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_boost_type_bit_list", "0,1,2,3,4,6,8,12") 
        self.t.feedas.ModifyConfByCfmod("global_params", "first_day_crowd_tag", "1006,1010,1011,1012,1013,1020,2001") 
        confdict = {
            "DYNC_enable_iaa_tac_exit": 1,
            "DYNC_parse_adx_ee_fc_label": 0,
        }

        self.t.feedas.setConfsValue("switches", **confdict)

        dict0 = AppsidCrowdTag()
        dict0.append(**{"app_sid":"1288_appsid", "device_id":"0000955C-35B0-405F-884A-6E136FBA506E", "tag":2001})
        self.t.feedas.setReloadFile(AppsidCrowdTag, dict0)

        dict0 = AppsidCrowdFcDict()
        dict0.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"1288_tu", "crowd_tag":2001, 
                "adcpm_thr":10000, "tadcpm":50000000, "max_ratio":20})
        self.t.feedas.setReloadFile(AppsidCrowdFcDict, dict0)

        dict1 = IaaAppsidDict()
        dict1.append(**{"app_sid":"1288_appsid"})
        self.t.feedas.setReloadFile(IaaAppsidDict, dict1)


        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100001, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100002, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100003, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100004, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)

        dict0 = FcSupportLabelExit()
        dict0.append(**{"userid_key":0, "media":"1288_appsid", "labels":"[\t4\t]"})
        self.t.feedas.setReloadFile(FcSupportLabelExit, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "adv[100001] app_sid[1288_appsid] have crowd_tag[2001], fc_ee_label_exit[FC_EE_RAISE][0]",
            "adv[100001] label[4] valid[1] exit[1]",
            "adv[100001] label[1] valid[1] exit[0]",
            "adv[100001] label[1] ee_ratio[2.50] ee_fc_ratio[1.50] ee_fc_adcpm[37500000]"
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testNewFeature6(self):
        """test ee fc ratio label=1 exit"""
        # set dict
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_boost_type_bit_list", "0,1,2,3,4,6,8,12") 
        self.t.feedas.ModifyConfByCfmod("global_params", "first_day_crowd_tag", "1006,1010,1011,1012,1013,1020") 
        confdict = {
            "DYNC_enable_iaa_tac_exit": 1,
            "DYNC_parse_adx_ee_fc_label": 0,
        }

        self.t.feedas.setConfsValue("switches", **confdict)

        dict0 = AppsidCrowdTag()
        dict0.append(**{"app_sid":"1288_appsid", "device_id":"0000955C-35B0-405F-884A-6E136FBA506E", "tag":2001})
        self.t.feedas.setReloadFile(AppsidCrowdTag, dict0)

        dict0 = AppsidCrowdFcDict()
        dict0.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"1288_tu", "crowd_tag":2001, 
                "adcpm_thr":10000, "tadcpm":50000000, "max_ratio":20})
        self.t.feedas.setReloadFile(AppsidCrowdFcDict, dict0)

        dict1 = IaaAppsidDict()
        dict1.append(**{"app_sid":"1288_appsid"})
        self.t.feedas.setReloadFile(IaaAppsidDict, dict1)


        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100001, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100002, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100003, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100004, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)


        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "adv[100001] app_sid[1288_appsid] have crowd_tag[2001], fc_ee_label_exit[FC_EE_RAISE][0]",
            "adv[100001] app_sid[1288_appsid], label[1] have fc_ee_label_exit[FC_EE_RAISE][0]",
            "adv[100001] label[4] valid[1] exit[0]",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testNewFeature7(self):
        """test ee fc ratio label=1 exit"""
        # set dict
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_boost_type_bit_list", "0,1,2,3,4,6,8,12") 
        self.t.feedas.ModifyConfByCfmod("global_params", "first_day_crowd_tag", "1006,1010,1011,1012,1013,1020") 
        confdict = {
            "DYNC_enable_iaa_tac_exit": 1,
            "DYNC_parse_adx_ee_fc_label": 0,
        }

        self.t.feedas.setConfsValue("switches", **confdict)

        dict0 = AppsidCrowdTag()
        dict0.append(**{"app_sid":"1288_appsid", "device_id":"0000955C-35B0-405F-884A-6E136FBA506E", "tag":2001})
        self.t.feedas.setReloadFile(AppsidCrowdTag, dict0)

        dict0 = AppsidCrowdFcDict()
        dict0.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"1288_tu", "crowd_tag":2001, 
                "adcpm_thr":10000, "tadcpm":50000000, "max_ratio":20})
        self.t.feedas.setReloadFile(AppsidCrowdFcDict, dict0)

        dict1 = IaaAppsidDict()
        dict1.append(**{"app_sid":"1000_appsid"})
        dict1.append(**{"app_sid":"2000_appsid"})
        self.t.feedas.setReloadFile(IaaAppsidDict, dict1)

        dict2 = IaaUseridDict()
        dict2.append(**{"userid":100003})
        self.t.feedas.setReloadFile(IaaUseridDict, dict2)


        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100001, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100002, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100003, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288_tu", "userid":100004, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)

        dict0 = FcSupportLabelExit()
        dict0.append(**{"userid_key":0, "media":"1288_appsid", "labels":"[\t4\t]"})
        self.t.feedas.setReloadFile(FcSupportLabelExit, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "adv[100003] app_sid[1288_appsid] have crowd_tag[2001], fc_ee_label_exit[FC_EE_RAISE][0]",
            "adv[100003] app_sid[1288_appsid], label[1] have fc_ee_label_exit[FC_EE_RAISE][1]",
            "adv[100001] label[4] valid[1] exit[1]",
            "adv[100002] label[4] valid[1] exit[1]",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))