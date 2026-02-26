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
                    {"key": "device_id_is_use_oaid", "value": "false"}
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

                # 一价
                "DYNC_bes_change_gfp": 1,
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
            {"user_id":100004, "unit_id":100004, "winfo_id":100004, "idea_id":100004, 
                "trans_type":5, "ad_lib_src":5, "mining_type":10,
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":1000, "roi_q_value":1000,
                },
            {"user_id":100005, "unit_id":100005, "winfo_id":100005, "idea_id":100005, 
                "trans_type":3, "ad_lib_src":4, "mining_type":10,
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":5000, "roi_q_value":1000,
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=calc_score]."\
                "plugin_desc[plugin_name=bes_calc_multarget_score].alive", 1)

        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "iaa_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=iaa_filter].alive", 1)

        # buysell switches
        confdict = {
            "DYNC_move_plugin_to_data_prepare_parallel": 1,
            "DYNC_buy_sell_interact_with_redis": 1,
            "DYNC_buy_sell_bid_trunc_v1": 1,
            "DYNC_buy_sell_adcpm_protect": 1,
            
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
        dict5.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"*", "t_adcpm":40000000, 
                        "mode":14, "t_max_adcpm":0})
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
            # 拿买变标记
            "check if app_sid[1288_appsid], device_id[0000955C-35B0-405F-884A-6E136FBA506E]"
                " hit appsid_crowd_tag_dict, result[2001]",
            "crowd_tag[2001] hit buy_sell_crowd_mining_type, mining_type[1108]",
            # user_tag
            "user_id[100001] unit_id[100001] f_type[4] trans_type[3] "
                "mining_type[10] user_tag[0] budget_tag[1] bid_flag[1]",
            "user_id[100002] unit_id[100002] f_type[4] trans_type[5] "
                "mining_type[10] user_tag[0] budget_tag[2] bid_flag[1]",
            "user_id[100003] unit_id[100003] f_type[5] trans_type[3] "
                "mining_type[10] user_tag[0] budget_tag[3] bid_flag[1]",
            "user_id[100004] unit_id[100004] f_type[5] trans_type[5] "
                "mining_type[10] user_tag[0] budget_tag[4] bid_flag[1]",
            "user_id[100005] unit_id[100005] f_type[4] trans_type[3] "
                "mining_type[1108] user_tag[1001] budget_tag[0] bid_flag[0]",
            # smart_bid 溢价
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] budget_tag[1] crowd_tag[2001] bid_ratio[1.10] bid_delta[10]",
            "user_id[100001] user_tag[0] f_type[4] trans_type[3] budget_tag[1]",
            "after appsid crowd support, adv[100001] bid[500]->[560]",
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] budget_tag[2] crowd_tag[2001] bid_ratio[1.20] bid_delta[10]",
            "user_id[100002] user_tag[0] f_type[4] trans_type[5] budget_tag[2]",
            "after appsid crowd support, adv[100002] bid[200]->[250]",
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] budget_tag[3] crowd_tag[2001] bid_ratio[1.30] bid_delta[10]",
            "user_id[100003] user_tag[0] f_type[5] trans_type[3] budget_tag[3]",
            "after appsid crowd support, adv[100003] bid[120]->[166]",
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] budget_tag[4] crowd_tag[2001] bid_ratio[1.40] bid_delta[10]",
            "user_id[100004] user_tag[0] f_type[5] trans_type[5] budget_tag[4]",
            "after appsid crowd support, adv[100004] bid[20]->[38]",
            "user_id[100005] user_tag[1001] f_type[4] trans_type[3] budget_tag[0]",
            "after appsid crowd support, adv[100005] bid[200]->[200]",

            # price 高报
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] t_adcpm[40000000] mode[14]",

            "userid[100001] f_type[4] trans_type[3] bid_flag[1] cust_tag[2]",
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] crowd_tag[2001] cust_tag[2] "
                "adcpm_ratio[1.50] adcpm_delta[100000] max_ratio[10.00] adcpm_thr[2000000]",
            "after appsid_crowd_adcpm_support adv[100001] adcpm[28000000]->[42100000]",

            "userid[100002] f_type[4] trans_type[5] bid_flag[1] cust_tag[2]",
            "after appsid_crowd_adcpm_support adv[100002] adcpm[10000000]->[15100000]",

            "userid[100003] f_type[5] trans_type[3] bid_flag[1] cust_tag[2]",
            "after appsid_crowd_adcpm_support adv[100003] adcpm[4980000]->[7570000]",

            "userid[100004] f_type[5] trans_type[5] bid_flag[1] cust_tag[2]",
            "adv[100004] adcpm[1140000]<[2000000], skip appsid_crowd_adcpm_support",

            "userid[100005] f_type[4] trans_type[3] bid_flag[0] cust_tag[1]",
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] crowd_tag[2001] cust_tag[1] "
                "adcpm_ratio[5.00] adcpm_delta[15000000] max_ratio[7.00] adcpm_thr[2000000]",
            "after appsid_crowd_adcpm_support adv[100005] adcpm[6000000]->[42000000]",

            "after modify price adv[100001] bid[500]->[560]->[533] price[560]->[533] "
                "adcpm[28000000]->[42100000]->[40070180] bid_delta[33] adcpm_delta[12070180]",
            "after modify price adv[100002] bid[200]->[250]->[250] price[250]->[250] "
                "adcpm[10000000]->[15100000]->[15100000] bid_delta[50] adcpm_delta[5100000]",
            "after modify price adv[100003] bid[120]->[166]->[166] price[166]->[166] "
                "adcpm[4980000]->[7570000]->[7570000] bid_delta[46] adcpm_delta[2590000]",
            "after modify price adv[100004] bid[20]->[38]->[38] price[38]->[38] "
                "adcpm[1140000]->[1140000]->[1140000] bid_delta[18] adcpm_delta[0]",
            "after modify price adv[100005] bid[200]->[200]->[200] price[200]->[200] "
                "adcpm[6000000]->[42000000]->[42000000] bid_delta[0] adcpm_delta[36000000]",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBuySell2(self):
        """
        buy sell 2
        """
        # set feedproxy stub

        # set dict
        dict0 = AppsidCrowdTag()
        dict0.append(**{"app_sid":"1288_appsid", "device_id":"0000955C-35B0-405F-884A-6E136FBA506E", "tag":2001})
        self.t.feedas.setReloadFile(AppsidCrowdTag, dict0)

        dict1 = DirtyDeviceID()
        dict1.append(**{"device_id":"0000955C-35B0-405F-884A-6E136FBA506E", "tag":1})
        self.t.feedas.setReloadFile(DirtyDeviceID, dict1)


        dict2 = BuySellBaseinfo()
        dict2.append(**{"userid": 100002, "appsid":"xixixi"})
        dict2.append(**{"userid": 100004, "appsid":"hahaha"})
        self.t.feedas.setReloadFile(BuySellBaseinfo, dict2)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            # 拿买变标记
            "check if dirty device_id[1]",
            "check if app_sid[1288_appsid], device_id[0000955C-35B0-405F-884A-6E136FBA506E]"
                " hit appsid_crowd_tag_dict, result[0]",
            # filter
            "delete adv[100002] appsid[xixixi] for iaa_filter dirty device_id",
            "delete adv[100004] appsid[hahaha] for iaa_filter dirty device_id",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_clk_freq(self):
        """test_clk_freq"""
        # switches
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_get_enetity_id_from_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_click_freq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_unified_flow_info_and_idm_request", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_roiq_short_click_cv_session", "1")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_intentservice", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_intentservice_entity", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_click_freq_fix_record", "1")

        clk_freq_dict = BesClickFreqThrDict()
        clk_freq_dict.append(**{"entity_id": 100002, "click_thr":5})
        clk_freq_dict.append(**{"entity_id": 100004, "click_thr":5})
        self.t.feedas.setReloadFile(BesClickFreqThrDict, clk_freq_dict)

        # tuappsid whitelist
        tuappsid_whitelist_dict = IntentServiceTuAppsidWhiteListDict()
        tuappsid_whitelist_dict.append(**{"cmatch":700, "tu":"[\ttu1\t1288_tu\t]",
                 "appsid": "[\tappdis1\t1288_appsid\t]"})
        self.t.feedas.setReloadFile(IntentServiceTuAppsidWhiteListDict, tuappsid_whitelist_dict)

        # intentservice
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
                    ],
                    "search_query_rewrite_feedbw_list": [
                        {"rewrite_intent": "ad_intent", "timestamp": 10000, "predict_cpm": 1.0}
                    ]
                },
                "thirdparty_response": {
                    "getui": {
                        "attribute": {
                            "items": [{"name": "life", "id": 1},
                            {"name": "consume_level", "id": 0}]
                        },
                        "device_info": {
                            "items": [{"name": "mobile_brand", "id": 5},
                             {"name": "mobile_language", "id": 4}]
                        },
                        "interest": {
                            "items": [{"name": "stock_exchange", "weight": 2, "category": "financial_planning"},
                             {"name": "Training_abroad", "weight": 1, "category": "education"}]
                        },
                        "applist": {
                            "appid": [11579007277652786164, 7457780299815119501, 5011545345930147186]
                        }
                    }
                },
                "user_profile_response": {
                    "bes_clk_cvt_profile": {
                        "userid_timegap_profile_week": "1:1:1:0",
                        "planid_timegap_profile_week": "1:1:1:0",
                        "unitid_timegap_profile_week": "1:1:1:0",
                        "ideaid_timegap_profile_week": "1:1:1:0",
                        "mtid_timegap_profile_week": "1:1:1:0",
                        "brand_timegap_profile_week": "1:1:1:0",
                        "subject_timegap_profile_week": "100002:1:1:0:2:2:1:3:3:2\x01100004:1:1:0:2:2:1",
                        "megtrade_timegap_profile_week": "1:1:1:0",
                        "cmatch_rank_timegap_profile_week": "1:1:1:0",
                        "tu_timegap_profile_week": "1:1:1:0",
                        "transtype_timegap_profile_week": "1:1:1:0",
                        "deviceidpv_timegap_profile_week": "1:1:1:0"
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)

        # proxy
        self.proxy_stub = [
            {"user_id":100001, "unit_id":100001, "winfo_id":100001, "idea_id":100001, 
                "trans_type":3, "ad_lib_src":4, "mining_type":10, "entity_id": 632532322,
                "bid":100, "bid_type":3, "ocpc_level":2, "ocpc_bid":10000, "roi_q_value":1000,
                },
            {"user_id":100002, "unit_id":100002, "winfo_id":100002, "idea_id":100002, 
                "trans_type":5, "ad_lib_src":4, "mining_type":10, "entity_id": 100002,
                "bid":50, "bid_type":3, "ocpc_level":2, "ocpc_bid":5000, "roi_q_value":1000,
                },
            {"user_id":100003, "unit_id":100003, "winfo_id":100003, "idea_id":100003, 
                "trans_type":3, "ad_lib_src":5, "mining_type":10, "entity_id": 632532322,
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":4000, "roi_q_value":1000,
                },
            {"user_id":100004, "unit_id":100004, "winfo_id":100004, "idea_id":100004, 
                "trans_type":5, "ad_lib_src":5, "mining_type":10, "entity_id": 100004,
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":1000, "roi_q_value":1000,
                },
            {"user_id":100005, "unit_id":100005, "winfo_id":100005, "idea_id":100005, 
                "trans_type":3, "ad_lib_src":4, "mining_type":10, "entity_id": 632532322,
                "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":5000, "roi_q_value":1000,
                },
        ]

        self.feedproxydata = FeedAsFeedProxyStubData()
        self.feedproxydata.setAd(len(self.proxy_stub), self.proxy_stub)
        self.t.feedproxystub.setFPData(self.feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[100001] not hit click_freq_control."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[100002] get clk_freq[6]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[100004] get clk_freq[3]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[100002] for click freq control"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[100002] get clk[6] times from session, click_freq_thr[5], "\
                "bes_subject_timegap_clk_conv_profile_week[100002:1:1:0:2:2:1:3:3:2\x01100004:1:1:0:2:2:1]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[100004] get clk[3] times from session, click_freq_thr[5], "\
                "bes_subject_timegap_clk_conv_profile_week[100002:1:1:0:2:2:1:3:3:2\x01100004:1:1:0:2:2:1]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[100002] for click freq control"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[100002] for clk_freq_filter_advs"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBuySell3(self):
        """
        buy sell 3
        """
        # set feedproxy stub

        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=smart_bid].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=smart_bid]" \
                ".plugin_desc[-1].plugin_name", "bes_trade_bid_trunc")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=smart_bid]" \
                ".plugin_desc[plugin_name=bes_trade_bid_trunc].alive", 1)

        # set dict
        dict0 = AppsidCrowdTag()
        dict0.append(**{"app_sid":"1288_appsid", "device_id":"0000955C-35B0-405F-884A-6E136FBA506E", "tag":2001})
        self.t.feedas.setReloadFile(AppsidCrowdTag, dict0)

        dict1 = BuySellBidTrunc()
        dict1.append(**{"cmatch":700, "app_sid":"1288_appsid", 
                "ftype":65535, "trans_type":0, "trade":0, "user_id":0, "max_bid":20})
        self.t.feedas.setReloadFile(BuySellBidTrunc, dict1)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [

        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBuySell4(self):
        """
        buy sell 4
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
        dict5.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"*", "t_adcpm":40000000, 
                        "mode":30, "t_max_adcpm":0})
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
            # price 高报
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] t_adcpm[40000000] mode[30]",

            "userid[100001] f_type[4] trans_type[3] bid_flag[1] cust_tag[2]",
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] crowd_tag[2001] cust_tag[2] "
                "adcpm_ratio[1.50] adcpm_delta[100000] max_ratio[10.00] adcpm_thr[2000000]",
            "after appsid_crowd_adcpm_support adv[100001] adcpm[28000000]->[40000000]",

        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBuySell5(self):
        """
        buy sell 5
        """
        # set feedproxy stub

        confdict = {
            "DYNC_buy_sell_update_v7": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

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
                        "t_adcpm":30000000, "mode":46, "t_max_adcpm":0})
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
            # 拿买变标记
            "check if app_sid[1288_appsid], device_id[0000955C-35B0-405F-884A-6E136FBA506E]"
                " hit appsid_crowd_tag_dict, result[2001]",
            "crowd_tag[2001] hit buy_sell_crowd_mining_type, mining_type[1108]",
            # user_tag
            # smart_bid 溢价

            # price 高报
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] t_adcpm[30000000] mode[46] t_max_adcpm[0]",

            "userid[100001] f_type[4] trans_type[3] bid_flag[1] cust_tag[2]",
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] crowd_tag[2001] cust_tag[2] "
                "adcpm_ratio[1.50] adcpm_delta[100000] max_ratio[10.00] adcpm_thr[2000000]",
            "after appsid_crowd_adcpm_support adv[100001] adcpm[28000000]->[42100000]",

            "after modify price adv[100001] bid[500]->[560]->[500] price[560]->[500] "
                "adcpm[28000000]->[42100000]->[37589284] bid_delta[0] adcpm_delta[9589284]"
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
            

        exp_strs = [
            "after appsid_crowd_adcpm_support adv[100002] adcpm[10000000]->[15100000]",
            "after appsid_crowd_adcpm_support adv[100003] adcpm[4980000]->[7570000]",
            "adv[100004] adcpm[1140000]<[2000000], skip appsid_crowd_adcpm_support",
        ]
        for exp_str in exp_strs:
            AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

    def testBuySell6(self):
        """
        高报到t_adcpm
        打压到t_max_adcpm
        """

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
        dict5.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"*", "t_adcpm":0, 
                        "mode":47, "t_max_adcpm":4000000})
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
            # 拿买变标记
            "check if app_sid[1288_appsid], device_id[0000955C-35B0-405F-884A-6E136FBA506E]"
                " hit appsid_crowd_tag_dict, result[2001]",
            "crowd_tag[2001] hit buy_sell_crowd_mining_type, mining_type[1108]",
            # user_tag
            "user_id[100001] unit_id[100001] f_type[4] trans_type[3] "
                "mining_type[10] user_tag[0] budget_tag[1] bid_flag[1]",
            "user_id[100002] unit_id[100002] f_type[4] trans_type[5] "
                "mining_type[10] user_tag[0] budget_tag[2] bid_flag[1]",
            "user_id[100003] unit_id[100003] f_type[5] trans_type[3] "
                "mining_type[10] user_tag[0] budget_tag[3] bid_flag[1]",
            "user_id[100004] unit_id[100004] f_type[5] trans_type[5] "
                "mining_type[10] user_tag[0] budget_tag[4] bid_flag[1]",
            "user_id[100005] unit_id[100005] f_type[4] trans_type[3] "
                "mining_type[1108] user_tag[1001] budget_tag[0] bid_flag[0]",
            # smart_bid 溢价
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] budget_tag[1] crowd_tag[2001] bid_ratio[1.10] bid_delta[10]",
            "user_id[100001] user_tag[0] f_type[4] trans_type[3] budget_tag[1]",
            "after appsid crowd support, adv[100001] bid[500]->[560]",
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] budget_tag[2] crowd_tag[2001] bid_ratio[1.20] bid_delta[10]",
            "user_id[100002] user_tag[0] f_type[4] trans_type[5] budget_tag[2]",
            "after appsid crowd support, adv[100002] bid[200]->[250]",
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] budget_tag[3] crowd_tag[2001] bid_ratio[1.30] bid_delta[10]",
            "user_id[100003] user_tag[0] f_type[5] trans_type[3] budget_tag[3]",
            "after appsid crowd support, adv[100003] bid[120]->[166]",
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] budget_tag[4] crowd_tag[2001] bid_ratio[1.40] bid_delta[10]",
            "user_id[100004] user_tag[0] f_type[5] trans_type[5] budget_tag[4]",
            "after appsid crowd support, adv[100004] bid[20]->[38]",
            "user_id[100005] user_tag[1001] f_type[4] trans_type[3] budget_tag[0]",
            "after appsid crowd support, adv[100005] bid[200]->[200]",

            # price 高报
            "cmatch[700] appsid[1288_appsid] tu[1288_tu] t_adcpm[0] mode[47] t_max_adcpm[4000000]",

            "adv[100001] adcpm[28000000] > [1000], whole advlist skip appsid_crowd_adcpm_support",

            "after modify price adv[100001] bid[500]->[560]->[500] price[560]->[500] "
                "adcpm[28000000]->[28000000]->[25000000] bid_delta[0] adcpm_delta[0]",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
