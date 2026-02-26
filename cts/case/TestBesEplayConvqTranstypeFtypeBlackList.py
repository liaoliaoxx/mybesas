#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: lichaoxiang
@copyright: Baidu Inc
@date: 2021.11.15
"""
from lib.commonlib.asserts import AssertTrue
from lib.commonlib.asserts import AssertFalse
from lib.feedasmodule.feedas_case import FeedAsCase
from lib.feedasmodule.feedas_feedproxystub import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import TransTypeTagDict
from lib.feedasmodule.feedas_ls_redisclient import FeedAsLSRedisStubData
from lib.feedasmodule.feedas_import import *
import time
class TestBesClickDeeproiqModel(FeedAsCase):
    """
    test bes click deep roiq
    """
    OWNER = "lichaoxiang"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        # idea_ctrq_dict = idea_ctrq()
        # idea_ctrq_dict.append(**{"idea_id":1003, "ctrq":10000})
        # self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)
        confdict = {
                "DYNC_ocpc_deep_white_exp":"1",
                "DYNC_trans_id_from_feedbs":"1",
                "DYNC_ocpc_deep_trans_info":"1",
                "DYNC_ocpc_deep_trans_info_to_tianlu":"1",
                "DYNC_gst_predictor":"1",
                "DYNC_move_roiq_to_gst_predictor":"1",
                "DYNC_notice_add_tu_appsid_fix": "1",
                "DYNC_adv_add_ori_bid": "1",
                "DYNC_feedbes_roiq": "1",
                "DYNC_ocpc_feedback": "1",
                "DYNC_add_bes_field":"1",
                "DYNC_bes_media_info":"1",
                "DYNC_enable_feedbesroihq": "1",
                "DYNC_enable_transtype_ftype_blacklist": "1"

            }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_srcids", '1250')

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        str = "gid_conf[gid=1].stra_desc[name=data_prepare]"
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=calc_score]." \
                "plugin_desc[plugin_name=calc_eplay_score].alive", 1)
 

        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=eplay_convq].enabled", 0)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=ceplayq_eplay_convq].enabled", 1)

    def test_bes_eplay_convq_transtype_ftype(self):
        """
        test_bes_eplay_convq_calibrate
        """
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\",\"value\":\"1250_tu\"},"
                "{\"key\":\"ch\",\"value\":\"1250_ch\"}"
            "]}",
            "shown_info":"",
            "elastic_id":140,
            "elastic_ignore_downstream":0,
            "elastic_timeout":140,
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", '1')


        results_ceplayq = [
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.0001, "pv": 1, "is_pv_conf": False}, 
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.222, "pv": 1, "is_pv_conf": False}
                ]
            },
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.0002, "pv": 1, "is_pv_conf": False},
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.3, "pv": 1, "is_pv_conf": False}
                ]
            },
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.00009, "pv": 1, "is_pv_conf": False}, 
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.222, "pv": 1, "is_pv_conf": False}
                ]
            },
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.1, "pv": 1, "is_pv_conf": False},
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.3, "pv": 1, "is_pv_conf": False}
                ]
            }
        ]
        self.t.new_predictor_stub.setceplayqEplayconvqData(results_ceplayq)

        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1, "bid":4200, "ad_type":188, "plan_id": 1, "unit_id": 1, "mining_type": 60, 
                    "mt_id": 16518, "bid_type":3, "trans_form":1, "ad_lib_src": 4, "trans_type": 3},
                {"idea_id":222, "bid":900, "ad_type":188, "plan_id": 2, "unit_id": 2, "mining_type": 60, 
                    "mt_id": 16518, "bid_type":3, "trans_form":1, "ad_lib_src": 3, "trans_type": 3},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 3, "unit_id": 3, "mining_type": 60, 
                    "mt_id": 16518, "bid_type":3, "trans_form":1, "ad_lib_src": 0, "trans_type": 3},
                {"idea_id":444, "bid":900, "ad_type":188, "plan_id": 4, "unit_id": 4, "mining_type": 60,
                    "mt_id": 16518, "bid_type":3, "trans_form":1, "ad_lib_src": 0, "trans_type": 4}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "trans_type:[4] f_type size:[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "trans_type:[3] f_type size:[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        

        exp_str = "idea:[1] trans_type:[3] f_type:[4] is hit"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "idea:[222] trans_type:[3] f_type:[3] hit transtype_ftype blacklist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "idea:[444] trans_type:[4] f_type:[0] hit transtype_ftype blacklist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_eplay_convq_eplay_add_transtype(self):
        """
        test_bes_eplay_convq_eplay_add_transtype
        """
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"tu\",\"value\":\"1250_tu\"},"
                "{\"key\":\"ch\",\"value\":\"1250_ch\"}"
            "]}",
            "shown_info":"",
            "elastic_id":140,
            "elastic_ignore_downstream":0,
            "elastic_timeout":140,
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", '1')
        self.t.feedas.ModifyConfByCfmod("global_params", "play_conv_transtype_blacklist", '')
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_transtype_whitelist", '3')
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_mtids", '16518')
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_eplay_add_transtype", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_get_enetity_id_from_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_transtype_ftype_blacklist", "0")
        
        

        results_ceplayq = [
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.0001, "pv": 1, "is_pv_conf": False}, 
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.222, "pv": 1, "is_pv_conf": False}
                ]
            },
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.0002, "pv": 1, "is_pv_conf": False},
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.3, "pv": 1, "is_pv_conf": False}
                ]
            },
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.00009, "pv": 1, "is_pv_conf": False}, 
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.222, "pv": 1, "is_pv_conf": False}
                ]
            },
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.1, "pv": 1, "is_pv_conf": False},
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 0.3, "pv": 1, "is_pv_conf": False}
                ]
            }
        ]
        self.t.new_predictor_stub.setceplayqEplayconvqData(results_ceplayq)

        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"idea_id":1, "bid":4200, "ad_type":188, "plan_id": 1, "unit_id": 1, "mining_type": 60, 
                    "mt_id": 16518, "bid_type":3, "trans_form":1, "ad_lib_src": 4, "trans_type": 3, 
                    "user_id":1111, "entity_id": 1},
                {"idea_id":222, "bid":900, "ad_type":188, "plan_id": 2, "unit_id": 2, "mining_type": 60, 
                    "mt_id": 16518, "bid_type":3, "trans_form":1, "ad_lib_src": 3, "trans_type": 3, 
                    "user_id": 2222, "entity_id": 2},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 3, "unit_id": 3, "mining_type": 60, 
                    "mt_id": 16518, "bid_type":3, "trans_form":1, "ad_lib_src": 0, "trans_type": 3, 
                    "user_id":3333, "entity_id": 3},
                {"idea_id":444, "bid":900, "ad_type":188, "plan_id": 4, "unit_id": 4, "mining_type": 60,
                    "mt_id": 16518, "bid_type":3, "trans_form":1, "ad_lib_src": 0, "trans_type": 3, 
                    "user_id":4444, "entity_id":4}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        bes_eplay_top_user_whitelist_dict = BesEplayTopUserWhiteListDict()
        bes_eplay_top_user_whitelist_dict.append(**{"entityid":2, "userid":2222, "unitid":2})
        bes_eplay_top_user_whitelist_dict.append(**{"entityid":1, "userid":1111, "unitid":1})
        bes_eplay_top_user_whitelist_dict.append(**{"entityid":4, "userid":3176, "unitid":794})
        self.t.feedas.setReloadFile(BesEplayTopUserWhiteListDict, bes_eplay_top_user_whitelist_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "enter eplay_add_transtype!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "idea[333] transtype[3] entity_id_new[3] userid[3333] unitid[3] " \
            "miss bes_eplay_top_user_whitelist_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "idea[444] transtype[3] entity_id_new[4] userid[4444] unitid[4] " \
            "miss bes_eplay_top_user_whitelist_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "idea[1] transtype[3] entity_id_new[1] userid[1111] unitid[1] hit bes_eplay_top_user_whitelist_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "idea[222] transtype[3] entity_id_new[2] userid[2222] unitid[2] hit bes_eplay_top_user_whitelist_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "idea:[1] mt_id:[16518] user_id:[1111] unit_id:[1] bid_type:[3] trans_form:[1] " \
                "need eplay_convq before predictor"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "idea:[222] mt_id:[16518] user_id:[2222] unit_id:[2] bid_type:[3] trans_form:[1] " \
                "need eplay_convq before predictor"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



