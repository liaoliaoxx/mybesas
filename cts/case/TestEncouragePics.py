#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: hongzhiyu
@copyright: Baidu Inc
@date: 2022.08.11
"""
from lib.feedasmodule.feedas_import import *
import time

class TestEncouragePics(FeedAsCase):
    """
    TestEncouragePics
    """
    OWNER = "hongzhiyu"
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

    def testEncouragePicsWithFairBidding1(self):
        """testEncouragePics, hit bes_encourage_pics_adcpm_dict and return video"""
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

        # set feed dict stub
        ### gfp -- first price
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 794, "app_sid": "1408_appsid", \
                "tu":"1408_tu"})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        bes_encourage_pics_adcpm_dict = BesEncouragePicsAdcpmDict()
        bes_encourage_pics_adcpm_dict.append(**{"cmatch": 794, "tu": "1408_tu",
                "total_adcpm_ratio": 1.0, "pics_adcpm_ratio_vec": "[\t0.10\t0.10\t0.10\t0.10\t0.10\t]"})
        self.t.feedas.setReloadFile(BesEncouragePicsAdcpmDict, bes_encourage_pics_adcpm_dict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_stra_advlist_split", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_parse_competition_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_adx_ee_fc_label", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_bidding_ee_v1", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "_is_support_encourage_pics[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "enter bes_check_encourage_pics"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "td.aspreq_data.is_contain_video[1] && td.aspreq_data.template_ad_num[6]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "encourage pics return pics[0], filter pic adv[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "compet_dsp[65535] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_ecpm[3900] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_type[2] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_status[1] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ee_fc_label[2] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ee_ratio[0.900000] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testEncouragePicsWithFairBidding2(self):
        """testEncouragePics, return pics"""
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

        # set feed dict stub
        ### gfp -- first price
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 794, "app_sid": "1408_appsid", \
                "tu":"1408_tu"})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        bes_encourage_pics_adcpm_dict = BesEncouragePicsAdcpmDict()
        bes_encourage_pics_adcpm_dict.append(**{"cmatch": 794, "tu": "1408_tu",
                "total_adcpm_ratio": 1.0, "pics_adcpm_ratio_vec": "[\t0.90\t0.80\t0.80\t0.90\t0.90\t]"})
        self.t.feedas.setReloadFile(BesEncouragePicsAdcpmDict, bes_encourage_pics_adcpm_dict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_stra_advlist_split", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "_is_support_encourage_pics[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "enter bes_check_encourage_pics"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "td.aspreq_data.is_contain_video[1] && td.aspreq_data.template_ad_num[6]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "encourage pics return pics[1], filter video adv[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "default_show_control set truncate_num to templateAdNum[6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testEncouragePics2(self):
        """testEncouragePics2: without video """
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "mt_id": 16511,
                "idea_id": 1, "bid": 3000, "bid_type": 1},
                {"idea_id":2222, "unit_id":456, "user_id":2, "bid":3000, "ad_type":4, "bid_type":3,
                "ocpc_bid":500, "ocpc_level":2, "trans_type":1, "trans_form":1, "mt_id": 3176},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300, "bid_type": 1, "mt_id": 3176},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "mt_id": 3176,
                "idea_id": 4, "bid": 300, "bid_type": 1},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp -- first price
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 794, "app_sid": "1408_appsid", \
                "tu":"1408_tu"})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        bes_user_mt_blacklist_dict = BesUserMtBlackListDict()
        bes_user_mt_blacklist_dict.append(**{"user_id":2, "mt_id":3176, "cmatch":794})
        bes_user_mt_blacklist_dict.append(**{"user_id":1, "mt_id":16511, "cmatch":794})
        bes_user_mt_blacklist_dict.append(**{"user_id":4, "mt_id":3176, "cmatch":794})
        self.t.feedas.setReloadFile(BesUserMtBlackListDict, bes_user_mt_blacklist_dict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_stra_advlist_split", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "default_show_control set truncate_num to templateAdNum[6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "userid[2] mtid[3176] cmatch[794] in encourage_pics_blacklist, " \
                "filter adv[2222] unitid[456], userid[2], mtid[3176], cmatch[794]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testEncouragePics4(self):
        """testEncouragePics4: adcpm for encourage pics"""
        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":35000})
        idea_ctrq_dict.append(**{"idea_id":2222, "ctrq":30000})
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":25000})
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "mt_id": 16511,
                "idea_id": 1, "bid": 3000, "bid_type": 1},
                {"idea_id":2222, "unit_id":456, "user_id":2, "bid":3000, "ad_type":4, "bid_type":3,
                "ocpc_bid":500, "ocpc_level":2, "trans_type":1, "trans_form":1, "mt_id": 3176},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300, "bid_type": 1, "mt_id": 3176},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "mt_id": 3176,
                "idea_id": 4, "bid": 300, "bid_type": 1},
                {"user_id": 55, "plan_id": 55, "unit_id": 55, "winfo_id": 55, "mt_id": 3176,
                "idea_id": 55, "bid": 300, "bid_type": 1},
                {"user_id": 66, "plan_id": 66, "unit_id": 66, "winfo_id": 66, "mt_id": 3176,
                "idea_id": 66, "bid": 300, "bid_type": 1},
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

        ### gfp -- first price
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 794, "app_sid": "1408_appsid", \
                "tu":"1408_tu"})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        bes_user_mt_blacklist_dict = BesUserMtBlackListDict()
        bes_user_mt_blacklist_dict.append(**{"user_id":1, "mt_id":16511, "cmatch":794})
        self.t.feedas.setReloadFile(BesUserMtBlackListDict, bes_user_mt_blacklist_dict)

        bes_media_max_cpm_dict = BesMediaMaxCpmDict()
        bes_media_max_cpm_dict.append(**{"appsid": "1408_appsid", "tu": "1408_tu", "max_adcpm": 20})
        self.t.feedas.setReloadFile(BesMediaMaxCpmDict, bes_media_max_cpm_dict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_stra_advlist_split", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_protect_ad_cpm_by_maxcpm", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_calc_ad_cpm", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_add_boost_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_parse_competition_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_proctect_ad_cpm_online", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_proctect_ad_cpm", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adcpm_unify_framework", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "default_show_control set truncate_num to templateAdNum[6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "userid[1] mtid[16511] cmatch[794] in encourage_pics_blacklist, " \
                "filter adv[1] unitid[1], userid[1], mtid[16511], cmatch[794]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "after adjust ad_cpm[20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "ProtectAdcpmNew ad_cpm_sum[120] is greater than min_cpm[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "ProtectAdcpmNew: switch on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testCompetitionInfoSupplement(self):
        """testEncouragePics, hit bes_encourage_pics_adcpm_dict and return video"""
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

        # set feed dict stub
        ### gfp -- first price
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 794, "app_sid": "1408_appsid", \
                "tu":"1408_tu"})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        bes_encourage_pics_adcpm_dict = BesEncouragePicsAdcpmDict()
        bes_encourage_pics_adcpm_dict.append(**{"cmatch": 794, "tu": "1408_tu",
                "total_adcpm_ratio": 1.0, "pics_adcpm_ratio_vec": "[\t0.10\t0.10\t0.10\t0.10\t0.10\t]"})
        self.t.feedas.setReloadFile(BesEncouragePicsAdcpmDict, bes_encourage_pics_adcpm_dict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_stra_advlist_split", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_parse_competition_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_compet_info_asp_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_parse_competition_info_supplement", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "compet_dsp[65535] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_ecpm[3900] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_brand[拼多多] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "compet_title[拼多多，惊喜多多] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

