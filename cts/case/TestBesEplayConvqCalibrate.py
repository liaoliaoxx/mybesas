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
                "DYNC_bes_eplay_convq_calibrate": "1",
                "DYNC_bes_eplay_convq_calibrate_of_cache": "1",
                "DYNC_bes_eplay_convq_calibrate_by_tu": "1",
                "DYNC_bes_eplay_convq_calibrate_by_charge_name": "1",
                "DYNC_bes_eplay_convq_calibrate_by_bes_level": "1",
                "DYNC_enable_bes_novel_forum_info": "1",
                "DYNC_enable_bes_novel_id_info": "1",
                "DYNC_user_search_info": "1",
                "DYNC_bes_page_attention": "1",
                "DYNC_fix_bes_forum_id": "1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        # set upin pid, cid, age_id
        # region_info = 'pid:1 cid:0 tag:0 ip_loc {gps: "12956208_4832164_20_222_1234567", \
        #         gps_src:1,business: "zhongguancun", geo {city_id:1, city_name:"北京", \
        #         district_id:100204, district_name:"海淀区",range_id:4498,range_name: "西二旗"}}'
        # self.t.usergatestub.setRegion_Info(region_info)
        # cookieid =  "age_id:4 age_weight:100 gender_id:1 gender_weight:100"
        # self.t.usergatestub.setDirectionalCrowd_Info(cookieid)
        # confdict = {
        #     "src_num":1,
        #     "src_id_0":1249,
        #     "req_num_0":20,
        #     "passport":987654321,
        #     "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
        #     "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
        #         "{\"key\":\"device_id\",\"value\":\"idfa_test_123\"},"
        #         "{\"key\":\"tu\",\"value\":\"6141075\"}"
        #     "]}",
        #     "req_print":"wnettype:3;wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:8;wpt:2;cuid:A"
        # }
        # self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_srcids", '1250')
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_novel_profile_srcids", '1250')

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
 

        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=eplay_convq].enabled", 0)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=ceplayq_eplay_convq].enabled", 1)

    def test_bes_eplay_convq_calibrate(self):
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
                "{\"key\":\"ch\",\"value\":\"1250_ch\"},"
                "{\"key\":\"bes_arti_title\",\"value\":\"zuiqiangkuangbing\"},"
                "{\"key\":\"bes_arti_category\",\"value\":\"dir1,dir2\"},"
                "{\"key\":\"bes_arti_id\",\"value\":\"12145\"}"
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
                    "mt_id": 16518, "bid_type":3, "trans_form":1},
                {"idea_id":222, "bid":900, "ad_type":188, "plan_id": 2, "unit_id": 2, "mining_type": 60, 
                    "mt_id": 16518, "bid_type":3, "trans_form":1},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 3, "unit_id": 3, "mining_type": 60, 
                    "mt_id": 16518, "bid_type":3, "trans_form":1},
                {"idea_id":444, "bid":900, "ad_type":188, "plan_id": 4, "unit_id": 4, "mining_type": 60,
                    "mt_id": 16518, "bid_type":3, "trans_form":1}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "srcid[1250] schema[union_title_forum_id] to [12145]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # tu
        exp_str = "before cmatch[671] flow_type[1250_tu] id_dim[1] ad_id[1] ad_tag[0] eplay_convq[100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "BesEplayConvqCalibrateDict cmatch[671], flow_type[1250_tu], id_dim[1], " \
            "ad_id[1], ad_tag[0], bin_idx[0], eplay_convq[100] greater than right[100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cali a[0.800000], b[2.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after cmatch[671] flow_type[1250_tu] id_dim[1] ad_id[1] ad_tag[0] eplay_convq[82]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        # charge_name
        exp_str = "BesEplayConvqCalibrateDict cannot find cmatch[671], flow_type[baidu], id_dim[1], ad_id[2], ad_tag[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before cmatch[671] flow_type[baidu] id_dim[2] ad_id[2] ad_tag[0] eplay_convq[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after cmatch[671] flow_type[baidu] id_dim[2] ad_id[2] ad_tag[0] eplay_convq[162]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        # bes_level
        exp_str = "after cmatch[671] flow_type[0] id_dim[0] ad_id[0] ad_tag[0] eplay_convq[111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ## bea_level defalut
        exp_str = "after cmatch[671] flow_type[0] id_dim[0] ad_id[0] ad_tag[0] eplay_convq[50002]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

