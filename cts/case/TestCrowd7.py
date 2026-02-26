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
                        {"key": "app_sid", "value": "1288_appsid"},
                        ]
                    },
                    {"key": "device_id_encrypt_type", "value": "0"},
                    {"key": "device_id_type", "value": "0"},
                    {"key": "device_id_is_use_oaid", "value": "false"},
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
                "plugin_desc[plugin_name=appsid_crowd_adcpm_support].alive", 1)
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
            "DYNC_bes_mvp_tadcpm_modify_sort_score": 1,
            "DYNC_enable_boost_type_bit": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)


    def testNewFeature1(self):
        """
        new feature 1
        """
        # set feedproxy stub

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

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "cmatch[700] userid[100001] trans_type[3] comp_level[3] hit dict, persent[100]",
            "cmatch[700] userid[100002] trans_type[5] comp_level[3] hit dict, persent[100]",
            "cmatch[700] userid[100003] trans_type[3] comp_level[3] hit dict, persent[0]",

            "userid[100001] enable ocpm",
            "userid[100002] enable ocpm",
            "userid[100003] disable ocpm",

            "cmatch[700] userid[100004] trans_type[5] comp_level[1] miss dict",
            "cmatch[700] userid[100005] trans_type[3] comp_level[3] miss dict",

        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testNewFeature2(self):
        """
        mess
        """
        dict0 = ReplaceMediaIdSet()
        dict0.append(**{"tag":1, "media_id":"[\t10001\t]"})
        dict0.append(**{"tag":2, "media_id":"[\t10002\t]"})
        dict0.append(**{"tag":3, "media_id":"[\t10003\t]"})
        dict0.append(**{"tag":4, "media_id":"[\t10004\t]"})
        dict0.append(**{"tag":5, "media_id":"[\t10005\t]"})
        self.t.feedas.setReloadFile(ReplaceMediaIdSet, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "adv ideaid[100002] skip_media_package[2]",
            "adv ideaid[100005] skip_media_package[5]",
            "userid[100001] new media_id[10001]",
            "userid[100005] new media_id[10005]",
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testNewFeature3(self):
        """
        mess
        """
        dict0 = AdjustBidWithBuk()
        dict0.append(**{"cmatch":700, "appsid":"*", "tu":"*", "userid":100002, "mode":1, 
                "roiq_buks":"[\t10000\t100\t50000\t150\t50001\t200\t]"})
        dict0.append(**{"cmatch":700, "appsid":"*", "tu":"*", "userid":100003, "mode":1, 
                "roiq_buks":"[\t10000\t10\t30000\t15\t50000\t20\t]"})
        dict0.append(**{"cmatch":700, "appsid":"*", "tu":"*", "userid":100004, "mode":0, 
                "roiq_buks":"[\t10000\t10\t30000\t15\t50000\t20\t]"})
        dict0.append(**{"cmatch":700, "appsid":"*", "tu":"*", "userid":100005, "mode":0, 
                "roiq_buks":"[\t10000\t10\t30000\t15\t50000\t20\t]"})
        self.t.feedas.setReloadFile(ReplaceMediaIdSet, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
                "before AdjustBidWithBuk, userid[100001] bid[500]",
                "after AdjustBidWithBuk, userid[100001] bid[500]",
                "before AdjustBidWithBuk, userid[100002] bid[200]",
                "after AdjustBidWithBuk, userid[100002] bid[100]",
                "before AdjustBidWithBuk, userid[100005] bid[200]",
                "after AdjustBidWithBuk, userid[100005] bid[200]",
                "before AdjustBidWithBuk, userid[100003] bid[120]",
                "after AdjustBidWithBuk, userid[100003] bid[15]",
                "before AdjustBidWithBuk, userid[100004] bid[20]",
                "after AdjustBidWithBuk, userid[100004] bid[20]",
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testNewFeature4(self):
        """test"""

        dict0 = MediaTagDict()
        dict0.append(**{"trochi_index":0, "cmatch":700, "media":"1288_tu", "tu_type":-1, "crowd_tag":0, 
                        "tag":"[\t1\t2\t3\t]"})
        self.t.feedas.setReloadFile(MediaTagDict, dict0)

        dict0 = TradeTagDict()
        dict0.append(**{"dim":0, "key1":100001, "key2": 0, "tag":"[\t4\t5\t7\t]"})
        dict0.append(**{"dim":2, "key1":100002, "key2": 4, "tag":"[\t7\t]"})
        dict0.append(**{"dim":3, "key1":3, "key2": 5, "tag":"[\t6\t]"})
        dict0.append(**{"dim":4, "key1":0, "key2": 5, "tag":"[\t7\t]"})
        self.t.feedas.setReloadFile(TradeTagDict, dict0)

        dict0 = TradeTagMtCompLevel()
        dict0.append(**{"media_tag":3, "user_tag":6, "meta":"[\t45000\t0\t0\t100\t3\t]"})
        dict0.append(**{"media_tag":2, "user_tag":7, "meta":"[\t45000\t0\t0\t100\t3\t35000\t0\t0\t100\t2\t]"})
        dict0.append(**{"media_tag":1, "user_tag":5, "meta":"[\t45000\t0\t0\t100\t3\t]"})
        dict0.append(**{"media_tag":3, "user_tag":7, "meta":"[\t45000\t0\t0\t1\t3\t]"})
        self.t.feedas.setReloadFile(TradeTagMtCompLevel, dict0)

        dict0 = ConvenientMiningType()
        dict0.append(**{"dim":0, "userid":100004, "mining_type":10, "mining_type_new":11})
        dict0.append(**{"dim":0, "userid":100005, "mining_type":10, "mining_type_new":11})
        self.t.feedas.setReloadFile(ConvenientMiningType, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "set adv[100001] index[0] -> tag[4]",
            "set adv[100001] index[1] -> tag[5]",
            "set adv[100001] index[2] -> tag[7]",
            "set adv[100002] index[0] -> tag[7]",
            "set adv[100003] index[0] -> tag[6]",
            "set adv[100004] index[0] -> tag[7]",
            "tu[1288_tu] tu_type[0] crowd_tag[0] index[0] -> tag[1]",
            "tu[1288_tu] tu_type[0] crowd_tag[0] index[1] -> tag[2]",
            "tu[1288_tu] tu_type[0] crowd_tag[0] index[2] -> tag[3]",

            "adv[100004] mining_type[10] xbox_mining_type[0] -> mining_type_new[11]",

            "adv media_tag[1] user_tag[5] roiq[50000] deeproiq[0] hit mt_comp_level[3]",
            "adv media_tag[2] user_tag[7] roiq[40000] deeproiq[0] hit mt_comp_level[2]",

            "adv[100001] hit dict[1]",
            "adv[100002] hit dict[1]",
            "adv[100003] hit dict[1]",
            "adv[100004] hit dict[1]",
            "adv[100005] hit dict[0]",

        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testNewFeature6(self):
        """test"""

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_boost_type_bit_list", "0,1,2,3,4,6,8,12") 
        # set dict
        dict0 = PidCidMap()
        dict0.append(**{"pid":10, "cid":11, "new_id":12})
        self.t.feedas.setReloadFile(PidCidMap, dict0)

        dict0 = MediaSecondCpmCali()
        dict0.append(**{"srcid":1288, "appsid":"1288_appsid", "ratio":0.5, "delta":1})
        self.t.feedas.setReloadFile(MediaSecondCpmCali, dict0)

        dict1 = WinLossBoost()
        dict1.append(**{"cmatch":700, "media":"1288_appsid", "pcid":12, "userid":100001, "mode":3,
                "loss_bucket":"[\t]",
                "win_bucket":"[\t1000\t1.2\t1\t1.1\t1\t5000\t5000\t1.2\t2\t1.2\t2\t20000\t20000\t2\t5\t2\t5\t50000\t]", 
                "max_adcpm_ratio":3})
        self.t.feedas.setReloadFile(WinLossBoost, dict1)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "pid[10] cid[11]",
            "pid[10] cid[11] map to new id[12]",

            "compet_second_cpm[20000] from general_trans_data",
            "after cali, compet_second_cpm[10001] from general_trans_data",

            # find dict
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] pcid[12] userid[100001] -> hit[1]",
            "mode[3] compet_ecpm[0] compet_second_cpm[10001]",
            "before loop, win len[3] comp_value[10001]",
            "win hit bucket[1] comp_value[10001] thr[5000]",
            "adv[100001] adcpm_limit[20000000] adcpm_ratio_limit[3.00]",
            "bes_boost_set_status->bes_boost_pv_level[3]",

            # init cpm
            "adv[100001] bes_boost_type_bit->[4096], bes_boost_cpm_delta[2000] cpm_delta_vector->[2000], "
                "bes_boost_cpm_ratio[1.20] cpm_ratio_vector->[1.20]",
            # init bid
            "bes_boost_bid_ratio with trade_win_loss_boost[1.20]",
            "adv[100001] bes_boost_type_bit->[4096], bes_boost_bid_delta[2] bid_delta_vector->[2]",

            # boost bid
            "before: adv[100001], bes_boost_type[4096], bes_boost_bid_delta[2], adv->bid_ratio[0.96], adv->bid[500]",
            "after: adv[100001], bes_boost_type[4096], bes_boost_bid_delta[2], adv->bid_ratio[0.96], adv->bid[602]",

            # boost cpm
            "after calc adv[100001] ad_cpm[30100000]",
            "before adv[100001] boost_top_ad_cpm[36122000] ad_cpm_ratio[1.00] boost_top_ad_cpm_ratio[1.20]",

            # adjust bid
            "userid[100001] cmatch[700] appsid[1288_appsid] tu[1288_tu] not hit jinrong_adcpm_limit_dict",
            "trade boost set max_adcpm[20000000]",
            "before adjust price[602] adcpm_ratio[1.20]",
            "after adjust price[448] adcpm_ratio[0.89]",
            "userid[100001] cmatch[700] appsid[1288_appsid] tu[1288_tu] adcpm_before[36122000] adcpm_after[20002416]",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testNewFeature7(self):
        """test"""
        # set dict
        dict0 = BesMvpTadcpm()
        dict0.append(**{"cmatch":700, "media":"1288_appsid", "userid":100001, "mining_type":-1,
                "roiq_thr":0, "cpm_thr":1000, "tadcpm":2000000, "max_adcpm_ratio":10, "allocate_ratio":0.2})
        dict0.append(**{"cmatch":700, "media":"1288_appsid", "userid":100002, "mining_type":-1,
                "roiq_thr":0, "cpm_thr":1000, "tadcpm":20000000, "max_adcpm_ratio":100, "allocate_ratio":0.2})
        dict0.append(**{"cmatch":700, "media":"1288_appsid", "userid":100003, "mining_type":-1,
                "roiq_thr":0, "cpm_thr":1000, "tadcpm":20000000, "max_adcpm_ratio":100, "allocate_ratio":0.2})
        self.t.feedas.setReloadFile(BesMvpTadcpm, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "adv[100001] hit[1]",

            "before buy_sell_mvp_tadcpm: adv[100002] price[200]",
            "after buy_sell_mvp_tadcpm: adv[100002] price[241]",
            "before buy_sell_mvp_tadcpm: adv[100003] price[120]",
            "after buy_sell_mvp_tadcpm: adv[100003] price[170]",

            "before modify userid[100002] sortq[4000] bid[200] score[800000.00]",
            "after modify userid[100002] sortq[8325] bid[241] score[2006325.00]",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
            

    def test_boost_type(self):
        """test"""

        dict0 = MediaTagDict()
        dict0.append(**{"trochi_index":0, "cmatch":700, "media":"1288_tu", "tu_type":-1, "crowd_tag":0,
                        "tag":"[\t1\t2\t3\t]"})
        self.t.feedas.setReloadFile(MediaTagDict, dict0)

        dict0 = TradeTagDict()
        dict0.append(**{"dim":0, "key1":100001, "key2": 0, "tag":"[\t4\t5\t7\t]"})
        dict0.append(**{"dim":2, "key1":100002, "key2": 4, "tag":"[\t7\t]"})
        dict0.append(**{"dim":3, "key1":3, "key2": 5, "tag":"[\t6\t]"})
        dict0.append(**{"dim":4, "key1":0, "key2": 5, "tag":"[\t7\t]"})
        self.t.feedas.setReloadFile(TradeTagDict, dict0)

        dict0 = TradeTagMtCompLevel()
        dict0.append(**{"media_tag":3, "user_tag":6, "meta":"[\t45000\t0\t0\t100\t3\t]"})
        dict0.append(**{"media_tag":2, "user_tag":7, "meta":"[\t45000\t0\t0\t100\t3\t35000\t0\t0\t100\t2\t]"})
        dict0.append(**{"media_tag":1, "user_tag":5, "meta":"[\t45000\t0\t0\t100\t3\t]"})
        dict0.append(**{"media_tag":3, "user_tag":7, "meta":"[\t45000\t0\t0\t1\t3\t]"})
        self.t.feedas.setReloadFile(TradeTagMtCompLevel, dict0)

        dict0 = ConvenientMiningType()
        dict0.append(**{"dim":0, "userid":100004, "mining_type":10, "mining_type_new":11})
        dict0.append(**{"dim":0, "userid":100005, "mining_type":10, "mining_type_new":11})
        self.t.feedas.setReloadFile(ConvenientMiningType, dict0)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "mt_comp was bes_support_type_new[0] bes_boost_type[0] "\
                "before update",
            "mt_comp was bes_support_type_new[524288] bes_boost_type[524288] "\
                "after update",
            "adv media_tag[1] user_tag[5] roiq[50000] deeproiq[0] hit mt_comp_level[3]",
            "mt_comp was bes_support_type_new[0] bes_boost_type[0] "\
                "before update",
            "mt_comp was bes_support_type_new[524288] bes_boost_type[524288] "\
                "after update",
            "adv media_tag[2] user_tag[7] roiq[40000] deeproiq[0] hit mt_comp_level[2]"
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
