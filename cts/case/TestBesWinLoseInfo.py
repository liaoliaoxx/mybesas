#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yuheng02
@copyright: Baidu Inc
@date: 2024.03.09
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesWinLoseInfo(FeedAsCase):
    """
    TestBesWinLoseInfo
    """
    OWNER = "yuheng02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ set up """
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"templateAdNum", "value":"6"},' \
                '{"key":"A", "value":"1ss"},' \
                '{"key":"B", "value":"3900.123"},' \
                '{"key":"C", "value":"2"},' \
                '{"key":"S", "value":"1"},' \
                '{"key":"E", "value":"拼多多"},' \
                '{"key":"F", "value":"拼多多，惊喜多多"},' \
                '{"key":"ee_fc_label", "value":"2"},' \
                '{"key":"ee_ratio", "value":"0.9"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1408", "value_list":[' \
                    '{"key":"wi","value":"1408_wi"},' \
                    '{"key":"fn","value":"1408_fn"},' \
                    '{"key":"ctk","value":"1408_ctk"},' \
                    '{"key":"tu","value":"1408_tu"},' \
                    '{"key":"adclass", "value":"1408_adclass"},' \
                    '{"key":"tm","value":"1408_tm"},' \
                    '{"key":"acid","value":"1408_acid"},' \
                    '{"key":"sdk_v","value":"1408_sdkv"},' \
                    '{"key":"ssp","value":"1408_ssp"},' \
                    '{"key":"td","value":"1408_td"},' \
                    '{"key":"ch","value":"1408_ch"},' \
                    '{"key":"nttp","value":"1408_nttp"},' \
                    '{"key":"app_sid","value":"1408_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1408,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "_bes_flow_price_methon":"FIRST_PRICE",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 72)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1408].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1408].gid",
                "72")
        self.t.feedas.InsertConfByCfmod("global_params", "encourage_pics_inside_srcids", 1408)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_boost_bid_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_check_encourage_pics].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=filter]." \
                "plugin_desc[plugin_name=encourage_pics_blacklist_filter].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gfp_bes].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_smart_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 1)
        self.t.feedas.InsertConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].plugin_params.encourage_vido_price_adjust_srcids", 1408)
        self.t.feedas.InsertConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].plugin_params.is_active_price_adjust", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=truncate]." \
                "plugin_desc[plugin_name=default_show_control].alive", 1)

        confdict = {
            "DYNC_notice_add_tu_appsid_fix": "1",
            "DYNC_bes_change_gfp": "1",
            "DYNC_enable_encourage_pics": "1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        
    def _get_intentservice_data(self):
        return {
            "behavior_response": {"bes_win_lose": [
            {"timestamp": 1234, "log_type": 0, "ec": 203, "win_info": "1234"}, 
            {"timestamp": 1234, "log_type": 0, "ec": 203, "win_info": "134000#3#abcd#3210"}, 
            {"timestamp": 1234, "log_type": 0, "ec": 203, "win_info": "134000"} 
            ]},
            "user_profile_response":{
                "basic_profile":{
                    "age_stage":2,
                    "age_v2_stage":2,
                    "gender":1,
                    "age_point":26,
                    "trade":70111500,
                    "asset":70130202,
                    "job":70120200,
                    "marriage":70010200,
                    "income_level":70280001,
                    "consumption_level":70050200,
                    "age_stage_weight":40,
                    "gender_weight":30,
                    "constellation":70301200,
                    "life_stage":70111700,
                    "education":4,
                    "consume_intent":[
                        70240100,
                        70240300
                    ],
                    "life_stage_weight":95,
                    "education_weight":83,
                    "car_level":[
                        {
                            "id":70130305,
                            "weight":99
                        }
                    ],
                    "house_level":[
                        {
                            "id":50060100,
                            "weight":88
                        },
                        {
                            "id":50060200,
                            "weight":77
                        },
                        {
                            "id":50060100,
                            "weight":66
                        },
                        {
                            "id":50060200,
                            "weight":55
                        }
                    ]
                },
                "devices":[
                    {
                        "brand":"vivo",
                        "series":"Y70s",
                        "os_version":"10"
                    },
                    {
                        "brand":"oppo",
                        "series":"reno7",
                        "os_version":"10"
                    }
                ],
                "financial_profile":[
                    {
                        "id":50010100,
                        "weight":50
                    },
                    {
                        "id":50010300,
                        "weight":10
                    }
                ]
            }
        }

    def testBesWinLoseGet(self):
        """testBesWinLoseGet"""
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
        idea_ctrq_dict.append(**{"idea_id":77, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":88, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":99, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":101, "ctrq":20000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "mt_id": 16518,
                "idea_id": 1, "bid": 3000, "bid_type": 1},
                {"idea_id":2222, "unit_id":456, "user_id":2, "bid":3000, "ad_type":4, "bid_type":3,
                "ocpc_bid":500, "ocpc_level":2, "trans_type":1, "trans_form":1, "mt_id": 3176},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300, "bid_type": 1, "mt_id": 3176},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "mt_id": 3176,
                "idea_id": 4, "bid": 300, "bid_type": 1},
                {"user_id": 77, "plan_id": 77, "unit_id": 77, "winfo_id": 77, "mt_id": 3176,
                "idea_id": 77, "bid": 300, "bid_type": 1},
                {"user_id": 99, "plan_id": 99, "unit_id": 99, "winfo_id": 99, "mt_id": 3176,
                "idea_id": 99, "bid": 300, "bid_type": 1},
                {"user_id": 88, "plan_id": 88, "unit_id": 88, "winfo_id": 88, "mt_id": 3176,
                "idea_id": 88, "bid": 300, "bid_type": 1},
                {"user_id": 101, "plan_id": 101, "unit_id": 101, "winfo_id": 101, "mt_id": 3176,
                "idea_id": 101, "bid": 300, "bid_type": 1},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_stra_advlist_split", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_parse_competition_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_adx_ee_fc_label", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_bidding_ee_v1", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_change_winlose_source", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adx_dmp_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_intentservice", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"bes_win_lose": [
            {"timestamp": 1234, "log_type": 0, "ec": 203, "win_info": "1234"}, 
            {"timestamp": 1234, "log_type": 0, "ec": 203, "win_info": "134000#3#abcd#3210"}, 
            {"timestamp": 1234, "log_type": 0, "ec": 203, "win_info": "134000"} 
            ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1408].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306,1408")
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "compet_dsp[65535] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_ecpm[3900] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_behavior_response] bes_win_lose_info get request result from intentservice response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_bes_win_lose_info] bes_win_info[1234] not right for winlose with log_type[0] ec[203]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_bes_win_lose_info] bes_win_info[134000#3#abcd#3210] set "\
                "compet_ecpm[134000] compet_dsp[3] compet_log[1] for winlose with log_type[0] ec[203]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesWinLoseGetAdx(self):
        """testBesWinLoseGetAdx"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"templateAdNum", "value":"6"},' \
                '{"key":"A", "value":"1ss"},' \
                '{"key":"B", "value":"3900.123"},' \
                '{"key":"C", "value":"2"},' \
                '{"key":"S", "value":"1"},' \
                '{"key":"E", "value":"拼多多"},' \
                '{"key":"F", "value":"拼多多，惊喜多多"},' \
                '{"key":"ee_fc_label", "value":"2"},' \
                '{"key":"ee_ratio", "value":"0.9"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1408", "value_list":[' \
                    '{"key":"wi","value":"1408_wi"},' \
                    '{"key":"fn","value":"1408_fn"},' \
                    '{"key":"ctk","value":"1408_ctk"},' \
                    '{"key":"tu","value":"1408_tu"},' \
                    '{"key":"adclass", "value":"1408_adclass"},' \
                    '{"key":"tm","value":"1408_tm"},' \
                    '{"key":"acid","value":"1408_acid"},' \
                    '{"key":"sdk_v","value":"1408_sdkv"},' \
                    '{"key":"ssp","value":"1408_ssp"},' \
                    '{"key":"td","value":"1408_td"},' \
                    '{"key":"ch","value":"1408_ch"},' \
                    '{"key":"nttp","value":"1408_nttp"},' \
                    '{"key":"app_sid","value":"1408_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1408,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "_bes_flow_price_methon":"FIRST_PRICE",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "adx_req_trans":"{\"id\":\"123\","
                "\"is_intent_feature\":true,"
                "\"is_intent_prefetch\":false,"
                + "\"intent_all_response\":%s" % (
                    json.dumps(self._get_intentservice_data(), ensure_ascii=False)).replace(" ", "") \
            + "}"
            
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
        idea_ctrq_dict.append(**{"idea_id":77, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":88, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":99, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":101, "ctrq":20000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "mt_id": 16518,
                "idea_id": 1, "bid": 3000, "bid_type": 1},
                {"idea_id":2222, "unit_id":456, "user_id":2, "bid":3000, "ad_type":4, "bid_type":3,
                "ocpc_bid":500, "ocpc_level":2, "trans_type":1, "trans_form":1, "mt_id": 3176},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300, "bid_type": 1, "mt_id": 3176},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "mt_id": 3176,
                "idea_id": 4, "bid": 300, "bid_type": 1},
                {"user_id": 77, "plan_id": 77, "unit_id": 77, "winfo_id": 77, "mt_id": 3176,
                "idea_id": 77, "bid": 300, "bid_type": 1},
                {"user_id": 99, "plan_id": 99, "unit_id": 99, "winfo_id": 99, "mt_id": 3176,
                "idea_id": 99, "bid": 300, "bid_type": 1},
                {"user_id": 88, "plan_id": 88, "unit_id": 88, "winfo_id": 88, "mt_id": 3176,
                "idea_id": 88, "bid": 300, "bid_type": 1},
                {"user_id": 101, "plan_id": 101, "unit_id": 101, "winfo_id": 101, "mt_id": 3176,
                "idea_id": 101, "bid": 300, "bid_type": 1},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_stra_advlist_split", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_parse_competition_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_adx_ee_fc_label", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_bidding_ee_v1", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_change_winlose_source", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adx_dmp_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_intentservice", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_adx_trans", "1")
        
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"bes_win_lose": [
            {"timestamp": 1234, "log_type": 0, "ec": 203, "win_info": "1234"}, 
            {"timestamp": 1234, "log_type": 0, "ec": 203, "win_info": "134000#3#abcd#3210"}, 
            {"timestamp": 1234, "log_type": 0, "ec": 203, "win_info": "134000"} 
            ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1408].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306,1408")
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "[parse_dmp_info_data] req parse_bes_win_lose from behavior_response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[parse_bes_win_lose_info] bes_win_info[1234] not right for winlose with log_type[0] ec[203]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[parse_bes_win_lose_info] bes_win_info[134000#3#abcd#3210] set compet_ecpm[134000] "\
                "compet_dsp[3] compet_log[1] for winlose with log_type[0] ec[203]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[parse_competition_info] compet_ecpm[134000] and compet_dsp[3] already "\
                "get from bes_win_lose and set compet_log[1]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_behavior_response] bes_win_lose_info get request result from intentservice response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_bes_win_lose_info] bes_win_info[1234] not right for winlose with log_type[0] ec[203]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_bes_win_lose_info] bes_win_info[134000#3#abcd#3210] set "\
                "compet_ecpm[134000] compet_dsp[3] compet_log[1] for winlose with log_type[0] ec[203]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesWinLoseDecode(self):
        """testBesWinLoseDecode"""
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
        idea_ctrq_dict.append(**{"idea_id":77, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":88, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":99, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":101, "ctrq":20000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "mt_id": 16518,
                "idea_id": 1, "bid": 3000, "bid_type": 1},
                {"idea_id":2222, "unit_id":456, "user_id":2, "bid":3000, "ad_type":4, "bid_type":3,
                "ocpc_bid":500, "ocpc_level":2, "trans_type":1, "trans_form":1, "mt_id": 3176},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300, "bid_type": 1, "mt_id": 3176},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "mt_id": 3176,
                "idea_id": 4, "bid": 300, "bid_type": 1},
                {"user_id": 77, "plan_id": 77, "unit_id": 77, "winfo_id": 77, "mt_id": 3176,
                "idea_id": 77, "bid": 300, "bid_type": 1},
                {"user_id": 99, "plan_id": 99, "unit_id": 99, "winfo_id": 99, "mt_id": 3176,
                "idea_id": 99, "bid": 300, "bid_type": 1},
                {"user_id": 88, "plan_id": 88, "unit_id": 88, "winfo_id": 88, "mt_id": 3176,
                "idea_id": 88, "bid": 300, "bid_type": 1},
                {"user_id": 101, "plan_id": 101, "unit_id": 101, "winfo_id": 101, "mt_id": 3176,
                "idea_id": 101, "bid": 300, "bid_type": 1},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_stra_advlist_split", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_parse_competition_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_adx_ee_fc_label", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_bidding_ee_v1", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_change_winlose_source", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adx_dmp_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_intentservice", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_winserver", "1")
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_winserver_appsid", "1")
        
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"bes_win_lose": [
            {"timestamp": 1234, "log_type": 0, "ec": 203, "app_id": "test_appsid", \
            "win_info": "134000%233%23abcd%233210"}, 
            ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1408].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306,1408")
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "compet_dsp[65535] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_ecpm[3900] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_bes_win_lose_info] bes_win_info[134000%233%23abcd%233210] set compet_ecpm[134000] "\
            "compet_dsp[3] compet_log[1] for winlose with log_type[0] ec[203]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testBesWinLoseDefault(self):
        """testBesWinLoseDefault"""
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
        idea_ctrq_dict.append(**{"idea_id":77, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":88, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":99, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":101, "ctrq":20000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "mt_id": 16518,
                "idea_id": 1, "bid": 3000, "bid_type": 1},
                {"idea_id":2222, "unit_id":456, "user_id":2, "bid":3000, "ad_type":4, "bid_type":3,
                "ocpc_bid":500, "ocpc_level":2, "trans_type":1, "trans_form":1, "mt_id": 3176},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300, "bid_type": 1, "mt_id": 3176},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "mt_id": 3176,
                "idea_id": 4, "bid": 300, "bid_type": 1},
                {"user_id": 77, "plan_id": 77, "unit_id": 77, "winfo_id": 77, "mt_id": 3176,
                "idea_id": 77, "bid": 300, "bid_type": 1},
                {"user_id": 99, "plan_id": 99, "unit_id": 99, "winfo_id": 99, "mt_id": 3176,
                "idea_id": 99, "bid": 300, "bid_type": 1},
                {"user_id": 88, "plan_id": 88, "unit_id": 88, "winfo_id": 88, "mt_id": 3176,
                "idea_id": 88, "bid": 300, "bid_type": 1},
                {"user_id": 101, "plan_id": 101, "unit_id": 101, "winfo_id": 101, "mt_id": 3176,
                "idea_id": 101, "bid": 300, "bid_type": 1},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_stra_advlist_split", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_parse_competition_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_adx_ee_fc_label", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_bidding_ee_v1", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_change_winlose_source", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adx_dmp_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_intentservice", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_winserver", "1")
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_winserver_appsid", "1")
        
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"bes_win_lose": [
            {"timestamp": 1234, "log_type": 0, "ec": 203, "app_id": "test_appsid", \
            "win_info": "${AUCTION_WININFO}"}, 
            ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1408].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306,1408")
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "compet_dsp[65535] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_ecpm[3900] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_bes_win_lose_info] win_lose_info.win_info[${AUCTION_WININFO}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesWinLoseDefault2(self):
        """testBesWinLoseDefault"""
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
        idea_ctrq_dict.append(**{"idea_id":77, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":88, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":99, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":101, "ctrq":20000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "mt_id": 16518,
                "idea_id": 1, "bid": 3000, "bid_type": 1},
                {"idea_id":2222, "unit_id":456, "user_id":2, "bid":3000, "ad_type":4, "bid_type":3,
                "ocpc_bid":500, "ocpc_level":2, "trans_type":1, "trans_form":1, "mt_id": 3176},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300, "bid_type": 1, "mt_id": 3176},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "mt_id": 3176,
                "idea_id": 4, "bid": 300, "bid_type": 1},
                {"user_id": 77, "plan_id": 77, "unit_id": 77, "winfo_id": 77, "mt_id": 3176,
                "idea_id": 77, "bid": 300, "bid_type": 1},
                {"user_id": 99, "plan_id": 99, "unit_id": 99, "winfo_id": 99, "mt_id": 3176,
                "idea_id": 99, "bid": 300, "bid_type": 1},
                {"user_id": 88, "plan_id": 88, "unit_id": 88, "winfo_id": 88, "mt_id": 3176,
                "idea_id": 88, "bid": 300, "bid_type": 1},
                {"user_id": 101, "plan_id": 101, "unit_id": 101, "winfo_id": 101, "mt_id": 3176,
                "idea_id": 101, "bid": 300, "bid_type": 1},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_stra_advlist_split", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_parse_competition_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_adx_ee_fc_label", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_bidding_ee_v1", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_change_winlose_source", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adx_dmp_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_intentservice", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_winserver", "1")
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_winserver_appsid", "1")
        
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"bes_win_lose": [
            {"timestamp": 1234, "log_type": 0, "ec": 203, "app_id": "test_appsid", \
            "win_info": "${ECPM}#${ADN}#${AD_T}#${AD_N}#${AD_TIME}#5#${REASON}#${IS_S}#${IS_C}#${AD_TI}"}, 
            ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1408].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306,1408")
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "compet_dsp[65535] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_ecpm[3900] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_bes_win_lose_info] win_lose_info.win_info[${ECPM}#${ADN}#"\
            "${AD_T}#${AD_N}#${AD_TIME}#5#${REASON}#${IS_S}#${IS_C}#${AD_TI}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesWinLoseDefault3(self):
        """testBesWinLoseDefault"""
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
        idea_ctrq_dict.append(**{"idea_id":77, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":88, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":99, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":101, "ctrq":20000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "mt_id": 16518,
                "idea_id": 1, "bid": 3000, "bid_type": 1},
                {"idea_id":2222, "unit_id":456, "user_id":2, "bid":3000, "ad_type":4, "bid_type":3,
                "ocpc_bid":500, "ocpc_level":2, "trans_type":1, "trans_form":1, "mt_id": 3176},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300, "bid_type": 1, "mt_id": 3176},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "mt_id": 3176,
                "idea_id": 4, "bid": 300, "bid_type": 1},
                {"user_id": 77, "plan_id": 77, "unit_id": 77, "winfo_id": 77, "mt_id": 3176,
                "idea_id": 77, "bid": 300, "bid_type": 1},
                {"user_id": 99, "plan_id": 99, "unit_id": 99, "winfo_id": 99, "mt_id": 3176,
                "idea_id": 99, "bid": 300, "bid_type": 1},
                {"user_id": 88, "plan_id": 88, "unit_id": 88, "winfo_id": 88, "mt_id": 3176,
                "idea_id": 88, "bid": 300, "bid_type": 1},
                {"user_id": 101, "plan_id": 101, "unit_id": 101, "winfo_id": 101, "mt_id": 3176,
                "idea_id": 101, "bid": 300, "bid_type": 1},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_stra_advlist_split", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_parse_competition_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_adx_ee_fc_label", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_bidding_ee_v1", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_change_winlose_source", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adx_dmp_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_intentservice", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_winserver", "1")
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_winserver_appsid", "1")
        
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"bes_win_lose": [
            {"timestamp": 1234, "log_type": 0, "ec": 203, "app_id": "test_appsid", \
            "win_info": "4000#${ADN}#${AD_T}#${AD_N}#${AD_TIME}#5#${REASON}#${IS_S}#${IS_C}#${AD_TI}"}, 
            ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1408].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306,1408")
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "compet_dsp[65535] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_ecpm[3900] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_bes_win_lose_info] win_lose_info.win_info[4000#${ADN}#${AD_T}#"\
            "${AD_N}#${AD_TIME}#5#${REASON}#${IS_S}#${IS_C}#${AD_TI}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_bes_win_lose_info] bes_win_info[4000#${ADN}#${AD_T}#${AD_N}#${AD_TIME}#5#"\
            "${REASON}#${IS_S}#${IS_C}#${AD_TI}] set compet_ecpm[4000] compet_dsp[65535] compet_log[1] "\
            "for winlose with log_type[0] ec[203]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testBesWinLoseDefault4(self):
        """testBesWinLoseDefault"""
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
        idea_ctrq_dict.append(**{"idea_id":77, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":88, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":99, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":101, "ctrq":20000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "mt_id": 16518,
                "idea_id": 1, "bid": 3000, "bid_type": 1},
                {"idea_id":2222, "unit_id":456, "user_id":2, "bid":3000, "ad_type":4, "bid_type":3,
                "ocpc_bid":500, "ocpc_level":2, "trans_type":1, "trans_form":1, "mt_id": 3176},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300, "bid_type": 1, "mt_id": 3176},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "mt_id": 3176,
                "idea_id": 4, "bid": 300, "bid_type": 1},
                {"user_id": 77, "plan_id": 77, "unit_id": 77, "winfo_id": 77, "mt_id": 3176,
                "idea_id": 77, "bid": 300, "bid_type": 1},
                {"user_id": 99, "plan_id": 99, "unit_id": 99, "winfo_id": 99, "mt_id": 3176,
                "idea_id": 99, "bid": 300, "bid_type": 1},
                {"user_id": 88, "plan_id": 88, "unit_id": 88, "winfo_id": 88, "mt_id": 3176,
                "idea_id": 88, "bid": 300, "bid_type": 1},
                {"user_id": 101, "plan_id": 101, "unit_id": 101, "winfo_id": 101, "mt_id": 3176,
                "idea_id": 101, "bid": 300, "bid_type": 1},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_stra_advlist_split", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_parse_competition_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_adx_ee_fc_label", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_bidding_ee_v1", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_change_winlose_source", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adx_dmp_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_intentservice", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_winserver", "1")
        # self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_winserver_appsid", "1")
        
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"bes_win_lose": [
            {"timestamp": 1234, "log_type": 0, "ec": 203, "app_id": "test_appsid", \
            "win_info": "4000#3#${AD_T}#${AD_N}#${AD_TIME}#5#${REASON}#${IS_S}#${IS_C}#${AD_TI}"}, 
            ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1408].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306,1408")
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "compet_dsp[65535] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_ecpm[3900] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_bes_win_lose_info] bes_win_info[4000#3#${AD_T}#${AD_N}#${AD_TIME}#5#"\
            "${REASON}#${IS_S}#${IS_C}#${AD_TI}] set compet_ecpm[4000] compet_dsp[3] "\
            "compet_log[1] for winlose with log_type[0] ec[203]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testBesWinLoseDecodeAppid(self):
        """testBesWinLoseDecode"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"1408_appsid"},' \
                '{"key":"templateAdNum", "value":"6"},' \
                '{"key":"A", "value":"1ss"},' \
                '{"key":"B", "value":"3900.123"},' \
                '{"key":"C", "value":"2"},' \
                '{"key":"S", "value":"1"},' \
                '{"key":"E", "value":"拼多多"},' \
                '{"key":"F", "value":"拼多多，惊喜多多"},' \
                '{"key":"ee_fc_label", "value":"2"},' \
                '{"key":"ee_ratio", "value":"0.9"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1408", "value_list":[' \
                    '{"key":"wi","value":"1408_wi"},' \
                    '{"key":"fn","value":"1408_fn"},' \
                    '{"key":"ctk","value":"1408_ctk"},' \
                    '{"key":"tu","value":"1408_tu"},' \
                    '{"key":"adclass", "value":"1408_adclass"},' \
                    '{"key":"tm","value":"1408_tm"},' \
                    '{"key":"acid","value":"1408_acid"},' \
                    '{"key":"sdk_v","value":"1408_sdkv"},' \
                    '{"key":"ssp","value":"1408_ssp"},' \
                    '{"key":"td","value":"1408_td"},' \
                    '{"key":"ch","value":"1408_ch"},' \
                    '{"key":"nttp","value":"1408_nttp"},' \
                    '{"key":"app_sid","value":"1408_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1408,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "_bes_flow_price_methon":"FIRST_PRICE",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "adx_req_trans":"{\"id\":\"123\","
                "\"is_intent_feature\":true,"
                "\"is_intent_prefetch\":false,"
                + "\"intent_all_response\":%s" % (
                    json.dumps(self._get_intentservice_data(), ensure_ascii=False)).replace(" ", "") \
            + "}"
            
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
        idea_ctrq_dict.append(**{"idea_id":77, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":88, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":99, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":101, "ctrq":20000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "mt_id": 16518,
                "idea_id": 1, "bid": 3000, "bid_type": 1},
                {"idea_id":2222, "unit_id":456, "user_id":2, "bid":3000, "ad_type":4, "bid_type":3,
                "ocpc_bid":500, "ocpc_level":2, "trans_type":1, "trans_form":1, "mt_id": 3176},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300, "bid_type": 1, "mt_id": 3176},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "mt_id": 3176,
                "idea_id": 4, "bid": 300, "bid_type": 1},
                {"user_id": 77, "plan_id": 77, "unit_id": 77, "winfo_id": 77, "mt_id": 3176,
                "idea_id": 77, "bid": 300, "bid_type": 1},
                {"user_id": 99, "plan_id": 99, "unit_id": 99, "winfo_id": 99, "mt_id": 3176,
                "idea_id": 99, "bid": 300, "bid_type": 1},
                {"user_id": 88, "plan_id": 88, "unit_id": 88, "winfo_id": 88, "mt_id": 3176,
                "idea_id": 88, "bid": 300, "bid_type": 1},
                {"user_id": 101, "plan_id": 101, "unit_id": 101, "winfo_id": 101, "mt_id": 3176,
                "idea_id": 101, "bid": 300, "bid_type": 1},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_stra_advlist_split", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_parse_competition_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_adx_ee_fc_label", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_bidding_ee_v1", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_change_winlose_source", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adx_dmp_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_intentservice", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_winserver", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_winserver_appsid", "1")
        
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"bes_win_lose": [
            {"timestamp": 1234, "log_type": 0, "ec": 203, "app_id": "1408_appsid", \
            "win_info": "134000%233%23abcd%233210"}, 
            ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1408].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306,1408")
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "compet_dsp[65535] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_ecpm[3900] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_bes_win_lose_info] after filter, win_lose_info.app_id[1408_appsid]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_bes_win_lose_info] bes_win_info[134000%233%23abcd%233210] set compet_ecpm[134000] "\
            "compet_dsp[3] compet_log[1] for winlose with log_type[0] ec[203]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesWinLoseStrategy(self):
        """testBesWinLoseDecode"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"1408_appsid"},' \
                '{"key":"templateAdNum", "value":"6"},' \
                '{"key":"A", "value":"1ss"},' \
                '{"key":"B", "value":"3900.123"},' \
                '{"key":"C", "value":"2"},' \
                '{"key":"S", "value":"1"},' \
                '{"key":"E", "value":"拼多多"},' \
                '{"key":"F", "value":"拼多多，惊喜多多"},' \
                '{"key":"ee_fc_label", "value":"2"},' \
                '{"key":"ee_ratio", "value":"0.9"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1408", "value_list":[' \
                    '{"key":"wi","value":"1408_wi"},' \
                    '{"key":"fn","value":"1408_fn"},' \
                    '{"key":"ctk","value":"1408_ctk"},' \
                    '{"key":"tu","value":"1408_tu"},' \
                    '{"key":"adclass", "value":"1408_adclass"},' \
                    '{"key":"tm","value":"1408_tm"},' \
                    '{"key":"acid","value":"1408_acid"},' \
                    '{"key":"sdk_v","value":"1408_sdkv"},' \
                    '{"key":"ssp","value":"1408_ssp"},' \
                    '{"key":"td","value":"1408_td"},' \
                    '{"key":"ch","value":"1408_ch"},' \
                    '{"key":"nttp","value":"1408_nttp"},' \
                    '{"key":"app_sid","value":"1408_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1408,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "_bes_flow_price_methon":"FIRST_PRICE",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "adx_req_trans":"{\"id\":\"123\","
                "\"is_intent_feature\":true,"
                "\"is_intent_prefetch\":false,"
                + "\"intent_all_response\":%s" % (
                    json.dumps(self._get_intentservice_data(), ensure_ascii=False)).replace(" ", "") \
            + "}"
            
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
        idea_ctrq_dict.append(**{"idea_id":77, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":88, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":99, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":101, "ctrq":20000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "mt_id": 16518,
                "idea_id": 1, "bid": 3000, "bid_type": 1},
                {"idea_id":2222, "unit_id":456, "user_id":2, "bid":3000, "ad_type":4, "bid_type":3,
                "ocpc_bid":500, "ocpc_level":2, "trans_type":1, "trans_form":1, "mt_id": 3176},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300, "bid_type": 1, "mt_id": 3176},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "mt_id": 3176,
                "idea_id": 4, "bid": 300, "bid_type": 1},
                {"user_id": 77, "plan_id": 77, "unit_id": 77, "winfo_id": 77, "mt_id": 3176,
                "idea_id": 77, "bid": 300, "bid_type": 1},
                {"user_id": 99, "plan_id": 99, "unit_id": 99, "winfo_id": 99, "mt_id": 3176,
                "idea_id": 99, "bid": 300, "bid_type": 1},
                {"user_id": 88, "plan_id": 88, "unit_id": 88, "winfo_id": 88, "mt_id": 3176,
                "idea_id": 88, "bid": 300, "bid_type": 1},
                {"user_id": 101, "plan_id": 101, "unit_id": 101, "winfo_id": 101, "mt_id": 3176,
                "idea_id": 101, "bid": 300, "bid_type": 1},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_stra_advlist_split", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_parse_competition_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_adx_ee_fc_label", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_bidding_ee_v1", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_change_winlose_source", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adx_dmp_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_intentservice", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_winserver", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_winserver_appsid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_price", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_compet_boost_v3", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=bes_boost_set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=72].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_boost_bid_support].alive", 1)
        
        #######词表
        bes_compet_winserver_dict = BesCompetWinserverDict()
        bes_compet_winserver_dict.append(**{"cmatch": 794, "app_sid":"*", "tu": "*", "compet_dsp": 3, "user_id": 0,
            "compet_winserver_info":"[\t1\t150000000\t1\t1.1\t0.3\t0\t]"})
        self.t.feedas.setReloadFile(BesCompetWinserverDict, bes_compet_winserver_dict)
        
        
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"bes_win_lose": [
            {"timestamp": 1234, "log_type": 0, "ec": 203, "app_id": "1408_appsid", \
            "win_info": "134000%233%23abcd%233210"}, 
            ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1408].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306,1408")
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "compet_dsp[65535] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_ecpm[3900] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_bes_win_lose_info] after filter, win_lose_info.app_id[1408_appsid]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_bes_win_lose_info] bes_win_info[134000%233%23abcd%233210] set compet_ecpm[134000] "\
            "compet_dsp[3] compet_log[1] for winlose with log_type[0] ec[203]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_boost_set_status_new] adv[1] compet_dsp[3], _compet_status[1], _compet_price[134000], "\
            "_compet_back_type[2], is_type[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_boost_set_status_new] adv->compet_info_simu[2_0_1_1_150000000_1_1.10#1_1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_boost_bid_support] Compet_adv_top1_bid before compet_bid_ratio: [3000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_boost_bid_support] Compet_adv_top1_bid: [3300], compet_bid_ratio: [1.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def _get_intentservice_date_for_winserver_info(self):
        return {
            "behavior_response": {"bes_win_lose": [{
                "s": "1234", 
                "wnid": "1234", 
                "app_sid": "1234", 
                "ad_block_id": "1234", 
                "buyer_id": 1234, 
                "win_info": "134000#3#abcd#3210"
            }]},
            "user_profile_response":{
                "basic_profile":{
                    "age_stage":2,
                    "age_v2_stage":2,
                    "gender":1,
                    "age_point":26,
                    "trade":70111500,
                    "asset":70130202,
                    "job":70120200,
                    "marriage":70010200,
                    "income_level":70280001,
                    "consumption_level":70050200,
                    "age_stage_weight":40,
                    "gender_weight":30,
                    "constellation":70301200,
                    "life_stage":70111700,
                    "education":4,
                    "consume_intent":[
                        70240100,
                        70240300
                    ],
                    "life_stage_weight":95,
                    "education_weight":83,
                    "car_level":[
                        {
                            "id":70130305,
                            "weight":99
                        }
                    ],
                    "house_level":[
                        {
                            "id":50060100,
                            "weight":88
                        },
                        {
                            "id":50060200,
                            "weight":77
                        },
                        {
                            "id":50060100,
                            "weight":66
                        },
                        {
                            "id":50060200,
                            "weight":55
                        }
                    ]
                },
                "devices":[
                    {
                        "brand":"vivo",
                        "series":"Y70s",
                        "os_version":"10"
                    },
                    {
                        "brand":"oppo",
                        "series":"reno7",
                        "os_version":"10"
                    }
                ],
                "financial_profile":[
                    {
                        "id":50010100,
                        "weight":50
                    },
                    {
                        "id":50010300,
                        "weight":10
                    }
                ]
            }
        }

    def testBesWinServerInfo(self):
        """test BesWinServerInfo """
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"templateAdNum", "value":"6"},' \
                '{"key":"A", "value":"1ss"},' \
                '{"key":"B", "value":"3900.123"},' \
                '{"key":"C", "value":"2"},' \
                '{"key":"S", "value":"1"},' \
                '{"key":"E", "value":"拼多多"},' \
                '{"key":"F", "value":"拼多多，惊喜多多"},' \
                '{"key":"ee_fc_label", "value":"2"},' \
                '{"key":"ee_ratio", "value":"0.9"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1408", "value_list":[' \
                    '{"key":"wi","value":"1408_wi"},' \
                    '{"key":"fn","value":"1408_fn"},' \
                    '{"key":"ctk","value":"1408_ctk"},' \
                    '{"key":"tu","value":"1408_tu"},' \
                    '{"key":"adclass", "value":"1408_adclass"},' \
                    '{"key":"tm","value":"1408_tm"},' \
                    '{"key":"acid","value":"1408_acid"},' \
                    '{"key":"sdk_v","value":"1408_sdkv"},' \
                    '{"key":"ssp","value":"1408_ssp"},' \
                    '{"key":"td","value":"1408_td"},' \
                    '{"key":"ch","value":"1408_ch"},' \
                    '{"key":"nttp","value":"1408_nttp"},' \
                    '{"key":"app_sid","value":"1408_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1408,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "_bes_flow_price_methon":"FIRST_PRICE",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "adx_req_trans":"{\"id\":\"123\","
                "\"is_intent_feature\":true,"
                "\"is_intent_prefetch\":false,"
                + "\"intent_all_response\":%s" % (
                    json.dumps(self._get_intentservice_date_for_winserver_info(), ensure_ascii=False)).replace(" ", "") \
            + "}"
            
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
        idea_ctrq_dict.append(**{"idea_id":77, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":88, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":99, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":101, "ctrq":20000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "mt_id": 16518,
                "idea_id": 1, "bid": 3000, "bid_type": 1},
                {"idea_id":2222, "unit_id":456, "user_id":2, "bid":3000, "ad_type":4, "bid_type":3,
                "ocpc_bid":500, "ocpc_level":2, "trans_type":1, "trans_form":1, "mt_id": 3176},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300, "bid_type": 1, "mt_id": 3176},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "mt_id": 3176,
                "idea_id": 4, "bid": 300, "bid_type": 1},
                {"user_id": 77, "plan_id": 77, "unit_id": 77, "winfo_id": 77, "mt_id": 3176,
                "idea_id": 77, "bid": 300, "bid_type": 1},
                {"user_id": 99, "plan_id": 99, "unit_id": 99, "winfo_id": 99, "mt_id": 3176,
                "idea_id": 99, "bid": 300, "bid_type": 1},
                {"user_id": 88, "plan_id": 88, "unit_id": 88, "winfo_id": 88, "mt_id": 3176,
                "idea_id": 88, "bid": 300, "bid_type": 1},
                {"user_id": 101, "plan_id": 101, "unit_id": 101, "winfo_id": 101, "mt_id": 3176,
                "idea_id": 101, "bid": 300, "bid_type": 1},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_stra_advlist_split", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_parse_competition_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_adx_ee_fc_label", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_bidding_ee_v1", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_change_winlose_source", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adx_dmp_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_intentservice", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_winserver", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_adx_trans", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_winserver_info_to_adx", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_winserver_info", "1")
        
        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"bes_win_lose": [
            {"timestamp": 1234, "log_type": 0, "ec": 203, "s": "1234", \
             "wnid": "1234", "app_id": "1234", "ad_block_id": "1234", 
             "buyer_id": 1234, "win_info": "134000#3#abcd#3210"}, ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.client_id", "1")
        self.t.feedas.ModifyConfByCfmod("intentservice_req_conf",
                "intentservice_req[intent_id=3].intent_all_request.dmp_request.features[1].type", "201")
        self.t.feedas.InsertConfByCfmod("src_info",
                "src_infos[src_id=1408].intentservice_id", "3")
        self.t.feedas.ModifyConfByCfmod("global_params",
            "intentservice_realtime_ad_srcids", "1251,1244,1253,1262,1263,1306,1408")
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "[parse_dmp_info_data] req parse_bes_win_lose from behavior_response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[parse_behavior_response] bes_win_lose_info get request result from intentservice response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "winserver_info set win_idx[1] win_size[1] wins_s[1234] win_wnid[1234] win_app_sid[1234] " \
            "win_tu[1234] win_inner_dsp[1234] win_ecpm[134000] win_ourter_dsp[3]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "asp_res_idl set winserver_info[1_1_1234_1234_1234_1234_1234_134000_3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        