#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: hexinlin
@copyright: Baidu Inc
@date: 2021.12.28
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesCollaborateRecall(FeedAsCase):
    """
    TestBesCollaborateRecall
    """
    OWNER = "hexinlin"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        self.t.feedas.setGflag("bda_test")
        confdict = {
            "DYNC_component_mt": "1",
            "DYNC_calc_ad_cpm": "1",
            "DYNC_ad_cpm_layer_fix": "1",
            "DYNC_get_pic_size_from_feedbs_res": "1",
            "DYNC_set_as_product_type":"1",
            "DYNC_bes_target_tag_log": "1",  ##宏阳开关
            "DYNC_bes_media_info":"1",  ##使用media_name字段开关
            "DYNC_auto_media_update_feedas":"1",  ##本插件开关
            "DYNC_auto_media_feedas_rta": "1",  ##rta 本插件开关
            "DYNC_enable_novel_bid_layer":"1", ## 小说分层
            "DYNC_bes_gsp_update": "1", ## 虚拟底价开关
            "DYNC_novel_bid_layer_new": "1",
            "DYNC_proctect_ad_cpm_by_mincpm":"1",
            "DYNC_proctect_ad_cpm_by_mincpm_fix": "1",
            "DYNC_bes_proctect_ad_cpm":"1",
            "DYNC_bes_mingtou_adjust_ratio":"1",
            "DYNC_adjust_ad_cpm_cmatch_user_id":"1",
            "DYNC_simulation_pblog": "1",
            "DYNC_auto_media_update_feedas_v4": "1", ## 新开关-再营销-召回
            "DYNC_auto_media_update_feedas_v5": "1", ## 新开关-再营销-打点
            "DYNC_bes_remark_adcpm_update_v1": "1", ## 新开关-再营销-固定报价
            "DYNC_bes_remark_adcpm_update_v2": "1", ## 新开关-再营销-固定报价
            "DYNC_bes_remark_drop_monitor_url": "1", ## 新开关-再营销-去除als监控
            "DYNC_bes_remark_add_deeplink_url": "1", ## 新开关-再营销-增加deeplink_url
            "DYNC_add_getui_iad_ex": "1",
            "DYNC_enable_bes_rta_bs_module": 1,
            "DYNC_enable_geed": 1,
            "DYNC_fix_iad_ex": "1",
            "DYNC_add_iad_ex": "1",
            "DYNC_add_new_intent": "1",
            "DYNC_bes_remark_iad_ex": "1",
            "DYNC_bes_remark_feedproxy_post": "1",
            "DYNC_iad_ex_to_als_log": "1",
            "DYNC_add_bes_coldboot_asp":"1",
            "DYNC_bes_tag_to_ad": "1",
            "DYNC_bes_tag_to_ad_support": "1",
            "DYNC_bes_dev_enc_type_asp":"1",
            "DYNC_mt_mulit_size_info":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
            "search_id":1,
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                                        "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=truncate]."
                "plugin_desc[plugin_name=default_show_control].alive", 1)

        self.t.feedas.ModifyConfByCfmod("global_params", "usercenter_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=smart_bid]."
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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_boost_transfer].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=smart_bid]."
                "plugin_desc[plugin_name=bes_trunc_bid_by_bound].alive", 1)

        ### 增加再营销字典
        automedia_miningtype_userid_dict = AutoMediaMiningtypeUseridDict()
        ###### 强扶持广告-cpm最大化筛选
        automedia_miningtype_userid_dict.append(**{"bes_target_tag": 22012,
            "tag_priority": 1,
            "tag_mining_type": 175,
            "user_id": "[\t11111111\t22222222\t]"})
        self.t.feedas.setReloadFile(AutoMediaMiningtypeUseridDict, automedia_miningtype_userid_dict)

        #bes_bid_trunc_by_userid_cmatch调bid词典
        bes_bid_trunc_by_userid_cmatch = BesBidTruncByUseridCmatch()
        bes_bid_trunc_by_userid_cmatch.append(**{"user_id": 1111, "cmatch":700, \
                "strategy_id":11, "max_bid":20000, "min_bid":1000})
        bes_bid_trunc_by_userid_cmatch.append(**{"user_id": 2222, "cmatch":700, \
                "strategy_id":22, "max_bid":22, "min_bid":0})
        self.t.feedas.setReloadFile(BesBidTruncByUseridCmatch, bes_bid_trunc_by_userid_cmatch)

        ### intentservice
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {
                "intent_response": {
                    "feed_ad_clk_entity_list": [
                        {"entity": "ad_entity", "type": 2, "click": 1}
                                ],
                    "search_query_entity_list": [
                        {"entity": "query_entity", "type": 3, "click": 1}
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
                            "appid": [1101, 2202, 3303]
                        }
                    }
                }
        }
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")

    def test_1(self):
        """
        读安装状态
        """

        ### 开关
        confdict = {
                "DYNC_enable_collaborate_recall_repeat_type":"1",
                "DYNC_enable_collaborate_recall_asp_log":"1",
                "DYNC_enable_bes_bid_trunc": "1",
                "DYNC_enable_bes_bid_trunc_min":"1",
                "DYNC_print_bid_before_trunc_into_asp":"1",
                "DYNC_ocpc_feedback":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        # feedbsdata = FeedBsStubData()
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"winfo_id": 11, "idea_id": 1, "bid": 100, "ad_type": 188, "user_id": 1111, "bid_type": 1, 
                "plan_id": 11, "unit_id": 111111, "match_type": 20, "roi_q_value": 100000, "general_trans_info":
                       {"unit_add_time": "2020-07-10 10:01:01"}, "collaborate_recall_repeat_type": 0},
                  {"winfo_id": 22, "idea_id": 2, "bid": 100, "ad_type": 188, "user_id": 2222, "bid_type":1, 
                  "plan_id": 22, "unit_id": 222222, "match_type": 40, "roi_q_value": 100000, "general_trans_info":
                       {"unit_add_time": "2020-07-10 10:01:01"}, "collaborate_recall_repeat_type": 1},
                  {"winfo_id": 33, "idea_id": 3, "bid": 100, "ad_type": 188, "user_id": 3333, "bid_type":1, 
                  "plan_id": 33, "unit_id": 333333, "match_type": 60, "roi_q_value": 100000, "general_trans_info":
                       {"unit_add_time": "2020-07-10 10:01:01"}, "collaborate_recall_repeat_type": 2},
                  {"winfo_id": 44, "idea_id": 4, "bid": 100, "ad_type": 188, "user_id": 4444, "bid_type":1, 
                  "plan_id": 44, "unit_id": 444444, "match_type": 80, "roi_q_value": 100000, "general_trans_info":
                       {"unit_add_time": "2020-07-10 10:01:01"}, "collaborate_recall_repeat_type": 0}]
        feedbsdata.setAd(len(update), update)
        # self.t.rtastub.setFBData(feedbsdata)
        self.t.feedproxystub.setFPData(feedbsdata)

        # ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        confdict = {
                "DYNC_add_adv_quality_log":"0",
                "DYNC_ocpc_common_tag_into_asplog":"1",
                "DYNC_adv_attention_xbox_request":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        def checkDbLogExprLogic(expstr, boolean=lambda x: (not not x)):
            """ check help function """
            return lambda: AssertTrue(boolean(self.t.checker.checkWfLogfromStr(expstr)))

        checkDbLogExprLogic("adv[2] user_id[2222] hit collaborate_recall_repeat_type[1]")()
        checkDbLogExprLogic("adv[3] user_id[3333] hit collaborate_recall_repeat_type[2]")()
        checkDbLogExprLogic("adv[1] user_id[1111] collaborate_recall_repeat_type[0] into simulation")()
        checkDbLogExprLogic("adv[2] user_id[2222] collaborate_recall_repeat_type[1] into simulation")()
        checkDbLogExprLogic("adv[3] user_id[3333] collaborate_recall_repeat_type[2] into simulation")()
        checkDbLogExprLogic("adv[4] user_id[4444] collaborate_recall_repeat_type[0] into simulation")()
        checkDbLogExprLogic("adv[11] user_id[1111] set asp collaborate_recall_repeat_type[0]")()
        checkDbLogExprLogic("adv[33] user_id[3333] set asp collaborate_recall_repeat_type[2]")()
