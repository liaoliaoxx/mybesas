#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: shensiyuan
@copyright: Baidu Inc
@date: 2024.7.8
"""
from lib.commonlib.asserts import AssertTrue
from lib.commonlib.asserts import AssertFalse
from lib.feedasmodule.feedas_case import FeedAsCase
from lib.feedasmodule.feedas_feedproxystub import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import DeepLevelTransTypeTagDict
from lib.feedasmodule.feedas_import import FeedbesremaindeeproiqUseridDict
from lib.feedasmodule.feedas_ls_redisclient import FeedAsLSRedisStubData
from lib.feedasmodule.feedas_import import *
import time


class TestBesRemarketqModel(FeedAsCase):
    """
    test bes remarketq
    """
    OWNER = "shensiyuan"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        confdict = {
                "DYNC_ocpc_field_from_bs":"1",
                "DYNC_ocpc_business_online":"1",
                "DYNC_ocpc_trans_type":"1",
                "DYNC_get_roiq_needed":"1",
                "DYNC_ocpc_first_level_request_feedroiq":"1",
                "DYNC_ocpc_deep_white_exp":"1",
                "DYNC_trans_id_from_feedbs":"1",
                "DYNC_ocpc_deep_trans_info":"1",
                "DYNC_ocpc_deep_trans_info_to_tianlu":"1",
                "DYNC_gst_predictor":"1",
                "DYNC_enable_feedroiq_deep":"1",
                "DYNC_enable_seperate_deeproiq_model":"1",
                "DYNC_move_roiq_to_gst_predictor":"1",
                "DYNC_enable_bes_deeproiq_model":"1",
                "DYNC_enable_bes_paydeeproiq_model":"0",
                "DYNC_enable_bes_rawdeeproiq_model":"1",
                "DYNC_enable_ocpc_deep_obid_pk":"1",
                "DYNC_multi_src": "1",
                "DYNC_ocpc_trans_type": "1",
                "DYNC_notice_add_tu_appsid_fix": "1",
                "DYNC_multarget_opt": "1",
                "DYNC_adv_add_ori_bid": "1",
                "DYNC_feedbes_roiq": "1",
                "DYNC_ocpc_trans_type": "1",
                "DYNC_multarget_opt_fix": "1",
                "DYNC_ocpc_feedback": "1",
                "DYNC_add_bes_field":"1",
                "DYNC_bes_media_info":"1",
                "DYNC_enable_feedbesroihq": "1",
                "DYNC_enable_repair_video_tag": "1",
                "DYNC_bes_smart_bid_fix": "1",
                "DYNC_add_trade_id": "1",
                "DYNC_enable_user_flowid": "1",
                "DYNC_enable_user_level_intros_transtype_tag": "1",
                "DYNC_enable_feedbesroihq_only_ocpc_level2": "1",
                "DYNC_enable_bes_remarketq_framework": "1",
                "DYNC_bes_add_deeproiq_and_remarketq_log": "1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")
        # # set upin pid, cid, age_id
        # region_info = 'pid:1 cid:0 tag:0 ip_loc {gps: "12956208_4832164_20_222_1234567", \
        #         gps_src:1,business: "zhongguancun", geo {city_id:1, city_name:"北京", \
        #         district_id:100204, district_name:"海淀区",range_id:4498,range_name: "西二旗"}}'
        # self.t.usergatestub.setRegion_Info(region_info)
        # cookieid =  "age_id:4 age_weight:100 gender_id:1 gender_weight:100"
        # self.t.usergatestub.setDirectionalCrowd_Info(cookieid)

        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"device_id", "value":"idfa_test_123" },'\
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fc_mt_whitelist_new","value_list":['\
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177"}]},' \
                                                 '{"key":"fenrun_1251","value_list":[' \
                                                     '{"key":"wi","value":"1251_wi"},' \
                                                     '{"key":"fn","value":"1251_fn"},' \
                                                     '{"key":"ctk","value":"1251_ctk"},' \
                                                     '{"key":"tu","value":"6141075"},' \
                                                     '{"key":"tm","value":"1251_tm"},' \
                                                     '{"key":"acid","value":"1251_acid"},' \
                                                     '{"key":"sdk_v","value":"1251_sdkv"},' \
                                                     '{"key":"ssp","value":"1251_ssp"},' \
                                                     '{"key":"td","value":"1251_td"},' \
                                                     '{"key":"ch","value":"1251_ch"},' \
                                                     '{"key":"nttp","value":"1251_nttp"},' \
                                                     '{"key":"app_sid","value":"1251_appsid"}]}'\
                                                 ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1249,
            "req_num_0":20,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wnettype:3;wosid:2;wbwsver:IE_explorer;wosver:windows;wbwsid:8;wpt:2;cuid:A"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        str = "gid_conf[gid=1].stra_desc[name=data_prepare]"
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=ocpx_process_post_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=interact_with_xbox].alive", 1)
        str_2 = "gid_conf[gid=1].stra_desc[name=smart_bid]"
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=ocpc_deeproiq_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=ocpc_deeproiq_bid].plugin_params.ocpc_deep_right_slope", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=ocpc_deeproiq_bid].plugin_params.ocpc_deep_left_slope", 1.1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=ocpc_deeproiq_bid].plugin_params.ocpc_deep_bid_ratio_max", 1.9)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=ocpc_deeproiq_bid].plugin_params.ocpc_deep_bid_ratio_min", 0.5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=besroiq_smart_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str_2 + ".plugin_desc[plugin_name=ocpc_deep_obid_pk].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)
        str_3 = "new_predict_phases[phase_name=unified_predict_phase]"
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=feedroiq_deep_general].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=bes_deeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=bes_deeproiq].recv_priority", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=bes_paydeeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=bes_rawdeeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=bes_clickdeeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=bes_clickrawdeeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=bes_remaindeeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                str_3 + ".models[model_name=bes_remarketq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_srcids", "1249,1250")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedroiq_deep_general_srcids", "1249,1250")
        self.t.feedas.ModifyConfByCfmod("global_params", "deep_general_transtypes", "25,26")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6,7")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_paydeeproiq_srcids", "1249,1250")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_paydeeproiq_deep_transtypes", "999999")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_paydeeproiq_bes_levels", "0,1,2,3,4,5,6,7")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_paydeeproiq_ftypes", "4")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_rawdeeproiq_srcids", "1249,1250")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_rawdeeproiq_deep_transtypes", "28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_rawdeeproiq_bes_levels", "0,1,2,3,4,5,6,7")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_rawdeeproiq_ftypes", "4")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickdeeproiq_srcids", "1249,1250,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickdeeproiq_deep_transtypes", "27,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickdeeproiq_bes_levels", "0,1,2,3,4,5,6,7")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickdeeproiq_ftypes", "4")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickrawdeeproiq_srcids", "1249,1250,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickrawdeeproiq_bes_levels", "0,1,2,3,4,5,6,7")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickrawdeeproiq_deep_transtypes", "27,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_clickrawdeeproiq_ftypes", "4")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_remaindeeproiq_srcids", "1249,1250,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_remaindeeproiq_bes_levels", "0,1,2,3,4,5,6,7")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_remaindeeproiq_ftypes", "4")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_remarketq_srcids", "1249,1250,1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_remarketq_ftypes", "4")
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1249].product_type", "5")


    def testBesRemarketqModel(self):
        """testBesRemarketqModel"""
        confdict = {"DYNC_enable_bes_remarketq_framework":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        confdict = {"bes_level":6}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        results_remarketq = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_remarketq", "q": 0.007777, "pv": 1, "is_pv_conf": False}]}]
        # set deeproiq general
        results_general = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "feedroiq_deep_general", "q": 0.008888, "pv": 1, "is_pv_conf": False}]}]

        self.t.new_predictor_stub.setFeedRoiqDeepGeneralData(results_general)
        self.t.new_predictor_stub.setBesRemarketqData(results_remarketq)
        # set feedbs
        feedbsdata = FeedAsFeedProxyStubData()
        update = [
                {"idea_id":53785060401, "unit_id":3785060401, "plan_id":300001, "user_id":33176808, \
                    "bid":4200, "bid_type":3, "q_value":100000, "ocpc_level":2, "ocpc_bid":10000, \
                    "trans_type":4, "ad_lib_src":4, "roi_q_value":8000, \
                    "general_trans_info":{"trans_id":1, "is_ocpc_deep":True, \
                    "deep_trans_type":27, "deep_ocpc_bid":40000}}]
 
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        bes_remaindeeproiq_userid_dict = FeedbesremaindeeproiqUseridDict()
        bes_remaindeeproiq_userid_dict.append(**{"userid": '33176808', "deep_trans_type": "27", \
                "remain_deep_trans_type": "30"})
        #bes_remaindeeproiq_userid_dict.append(**{"userid": '33176809', "deep_trans_type": "27", \
        #        "remain_deep_trans_type": "30"})
        self.t.feedas.setReloadFile(FeedbesremaindeeproiqUseridDict, bes_remaindeeproiq_userid_dict)

        bes_remarketq_userid_dict = BesRemarketqUseridDict()
        bes_remarketq_userid_dict.append(**{"userid": '33176808', "deep_trans_type": "27", \
                "remarket_deep_trans_type": "30"})
        #bes_remarketq_userid_dict.append(**{"userid": '33176809', "deep_trans_type": "27", \
        #        "remarket_deep_trans_type": "30"})
        self.t.feedas.setReloadFile(BesRemarketqUseridDict, bes_remarketq_userid_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = []

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """ check help function """
            return lambda:AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))
        checkDbLogExprLogic("unset bes_remarketq model bit")()
        checkDbLogExprLogic("adv[53785060401], user_id[33176808] is hint adv")()
        checkDbLogExprLogic("user_id [33176808] bes_remarketq_srcids[1249,1250,1251] cur src_id[1249]")()
        checkDbLogExprLogic("adv[53785060401] remarketq[7777]")()
    

    def testBesRemarketqCache(self):
        """ test bes remarketq cache"""
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"device_id", "value":"idfa_test_123" },'\
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fc_mt_whitelist_new","value_list":['\
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177"}]},' \
                                                 '{"key":"fenrun_1251","value_list":[' \
                                                     '{"key":"wi","value":"1251_wi"},' \
                                                     '{"key":"fn","value":"1251_fn"},' \
                                                     '{"key":"ctk","value":"1251_ctk"},' \
                                                     '{"key":"tu","value":"6141075"},' \
                                                     '{"key":"tm","value":"1251_tm"},' \
                                                     '{"key":"acid","value":"1251_acid"},' \
                                                     '{"key":"sdk_v","value":"1251_sdkv"},' \
                                                     '{"key":"ssp","value":"1251_ssp"},' \
                                                     '{"key":"td","value":"1251_td"},' \
                                                     '{"key":"ch","value":"1251_ch"},' \
                                                     '{"key":"nttp","value":"1251_nttp"},' \
                                                     '{"key":"app_sid","value":"1251_appsid"}]}'\
                                                 ']}'
        confdict = {
                "DYNC_multiadvlist_strategy": 1,
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_enable_check_bes_request_feeddnnbesq_status": 1,
                "DYNC_enable_add_bes_orig_ctrq_to_asp_log": 1,
                "DYNC_enable_cache_with_bs_roiq":1,
                "DYNC_ctcvrq_value_from_bs":1,
                "DYNC_enable_bes_remaindeeproiq_framework":1,
                "DYNC_enable_bes_winq_request":1,
                "DYNC_enable_bes_remarketq_framework":1
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        #confdict = {"bes_level":6}
        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)
       
        redisStubData = FeedAsLSRedisStubData()
        update = {"cache_adv_list": [{"ideaid": 1, "matchtype": 0, "winfoid": 2, "bucket": 1, \
            "orig_ctrq": 100, "orig_roiq": 2, "eplayq":10, "mining_type": 22, "bs_roiq":1100, \
            "bs_cali_roiq":1200, "remain_deeproiq":6666, "remarketq":7777, "winq":8888}]}
        redisStubData.setData("bc_idfa_test_123_qimaolist1", update)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        # exp_str = "get cache adv[1], remarketq[7777]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
