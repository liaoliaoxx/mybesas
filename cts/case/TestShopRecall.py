#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: xujiaheng01
@copyright: Baidu Inc
@date: 2022.08.17
"""
from lib.feedasmodule.feedas_import import *
import time

class TestShopRecall(FeedAsCase):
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
                        {"key": "query", "value":""}
                        ]
                    },
                    {"key": "device_id_encrypt_type", "value": "0"},
                    {"key": "device_id_type", "value": "0"},
                    {"key": "device_id_is_use_oaid", "value": "false"},
                    {"key": "mt_group", "value": "[{'mt':'3177','size_group':[{'width':'720','height':'1280'}]}]"}
                ]
        }

        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "trochi_index": 1015,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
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
                ".plugin_desc[plugin_name=default_show_control].alive", \
                1)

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

                # Ò»¼Û
                "DYNC_bes_change_gfp": 1,


                "DYNC_mt_mulit_size_info":"1",
                "DYNC_add_mt_whitelist_new":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("feedbes_roiq")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)

        # adcpm
        
        # ?????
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

        
        # transfer_ratio???????????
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

        # ???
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
                "bid":100, "bid_type":3, "ocpc_level":2, "ocpc_bid":10000, "roi_q_value":4000,
                },
            {"user_id":100004, "unit_id":100004, "winfo_id":100004, "idea_id":100004, 
                "trans_type":5, "ad_lib_src":5, "mining_type":10,
                "bid":100, "bid_type":3, "ocpc_level":2, "ocpc_bid":10000, "roi_q_value":4000,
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
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "antou_freq_control_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=antou_freq_control_filter].alive", 1)

        # buysell switches
        confdict = {
            "DYNC_move_plugin_to_data_prepare_parallel": 1,
            "DYNC_buy_sell_interact_with_redis": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)



    def testBesrealtimeQuery(self):
        """
        testShopRecall1
        """
        # set feedproxy stub
        # confdict = {
        #     "src_num": 1,
        #     "src_id_0": 1288,
        #     "req_num_0": 3,
        #     "trochi_index": 1015,
        #     "passport": 987654321,
        #     "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
        #     "bes_device_id_list":
        #         '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
        #         '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
        #         '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
        #         '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
        #         '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
        #     "general_trans_data": json.dumps(self.general_trans_data),
        #     "shown_info": "",
        #     "req_print": "wosid:2;cuid:t_A377367517B4C7570DE8A5B1EB191DD2|0"
        # }
        # self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_query_redis", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_sync_redis_write_read_split", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_realtime_query_hierarchy_trigger", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_game_profile_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_device_id_ori_type", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_adplus_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besannq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_realtime_query_writes_redis_multi_area", "0")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_trochi_query_redis", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_trochi_index", "1")


        self.t.feedas.setGflag("bda_test")

        redisStubData = FeedAsRedisStubData(self.mp.m.env_num)

        redis_value = {
                "bes_realtime_query_item": [
                {"query": "trade_cl", "tu": "test_tu", "search_time": 1694600489}, \
                {"query": "trade_ff", "tu": "test_tu", "search_time": 1694600470}, \
                {"query": "trade_qwe", "tu": "test_tu", "search_time": 1694600390}, \
                {"query": "trade_asdf", "tu": "test_tu", "search_time": 1694596890}
                ]
        }

        redisStubData.setRealtimeQuerydaData("realtime_query_8a1234cc-abcd-efgh-b913-cc33dd77c5d5", redis_value)
        redisStubData.setRealtimeQuerydaData("realtime_query_898013050989898", redis_value)

        # set dict
        dict1 = BesRealtimeQueryWhiteListDict()
        dict1.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"1288_tu"})
        self.t.feedas.setReloadFile(BesRealtimeQueryWhiteListDict, dict1)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        # time.sleep(5)
        # self.t.tester.sendReq()


        exp_strs = [
            "trochi_index[1015],begin to read redis query", \
            "begin to read realtime redis", \
            "add realtime redis oaid [realtime_query_8a1234cc-abcd-efgh-b913-cc33dd77c5d5]", \
            "add realtime redis imei [realtime_query_898013050989898]", \
            "add realtime redis key size [2]", \
            "add redis command[0] GET realtime_query_8a1234cc-abcd-efgh-b913-cc33dd77c5d5", \
            "add redis command[1] GET realtime_query_898013050989898", \
            "begin to write bes realtime query redis", \
            "check query[trade_cl], search_time[1694600489] to determine delete", \
            "cur query [trade_cl], time[1694600489] should write", \
            "cur query [trade_ff], time[1694600470] should write", \
            "cur query [trade_qwe], time[1694600390] should writ",
            "add redis command SET realtime_query_8a1234cc-abcd-efgh-b913-cc33dd77c5d5", \
            "add redis command SET realtime_query_898013050989898", \
            "redis channel call method success", \
            "bes_realtime_hierarchy_time_string:[0,1,5,10,30,60,300,600,1800,3600]", \
            "realtime query[trade_cl] add to interval [1]s-[5]s", \
            "realtime query[trade_ff] add to interval [10]s-[30]s", \
            "realtime query[trade_qwe] add to interval [60]s-[300]s", \
            "hierarchy_trigger_signals [sd_rt_query_30s] add [1] sd query of [30]s",
            "hierarchy_trigger_signals [sd_rt_query_300s] add [1] sd query of [300]s",
            "hierarchy_trigger_signals [sd_rt_query_5s] add [1] sd query of [5]s",
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testRemarketHierarchyTrigger(self):
        """
        testRemarketHierarchyTrigger
        """

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_query_redis", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_sync_redis_write_read_split", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_realtime_query_hierarchy_trigger", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_game_profile_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_user_xbox_center", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_device_id_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_device_id_ori_type", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_adplus_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_besannq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_realtime_query_writes_redis_multi_area", "0")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_trochi_query_redis", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_trochi_index", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_retain_remarket_hierarchy_trigger", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_user_understand_signal_xbox", "1")

        self.t.feedas.setGflag("bda_test")

        redisStubData = FeedAsRedisStubData(self.mp.m.env_num)

        # set dict
        dict1 = BesRealtimeQueryWhiteListDict()
        dict1.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"1288_tu"})
        self.t.feedas.setReloadFile(BesRealtimeQueryWhiteListDict, dict1)

        dict2 = RemarketHierarchyTriggerDict()
        dict2.append(**{"deviceid":'0000955C-35B0-405F-884A-6E136FBA506E', \
                "remarked_sinals":'[\t"retain_remarket"\t[\tqimao_noshop_ciliu\tqimao_shop_ciliu\t]\t'\
                        'retain_remarket_qiliu\t[\tqimao_noshop_qiliu\tqimao_shop_qiliu\t]\t]'})
        self.t.feedas.setReloadFile(RemarketHierarchyTriggerDict, dict2)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        # time.sleep(5)
        # self.t.tester.sendReq()


        exp_strs = [
                'ierarchyTriggerSignals ["retain_remarket"], size[2] add into adplus',
                'HierarchyTriggerSignals [retain_remarket_qiliu], size[2] add into adplus',
                'emarket signal_type["retain_remarket"] add signal[qimao_noshop_ciliu].',
                'emarket signal_type["retain_remarket"] add signal[qimao_shop_ciliu].',
                'remarket signal_type[retain_remarket_qiliu] add signal[qimao_noshop_qiliu].',
                'remarket signal_type[retain_remarket_qiliu] add signal[qimao_shop_qiliu].',
                'retain_remarket_hierarchy_trigger["retain_remarket"] add [2] remarket_trigger_sinals.',
                'retain_remarket_hierarchy_trigger[retain_remarket_qiliu] add [2] remarket_trigger_sinals.',
        ]

        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))