#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: youtao
@copyright: Baidu Inc
@date: 2019.04.11
"""
from lib.feedasmodule.feedas_import import *
import time

FTYPE_FOR_ALL = 65535

class TestBesUserAdjustBidCase(FeedAsCase):
    """
    adjust bid by user_id  and ftype
    """

    OWNER = "youtao"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['testBesTruncBidByBidtype', 'testBesTruncOcpcBidByDict', 'testBesTruncOcpcBidByFtypeDict']

    def setUp(self):
        """公用配置等可在这里写"""
         
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":6,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
       

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info",
               "src_infos[src_id=1288].product_type",
               "5")
         
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1288].gid",
                "43")
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43]."\
                                        "stra_desc[name=smart_bid]."\
                                        "plugin_desc[plugin_name=bes_user_adjust_bid]."\
                                        "alive", 1)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":51, "ad_lib_src":4, "bid":20, "bid_type":1, "ocpc_level":0, "ocpc_bid":200},
                  {"user_id":52, "ad_lib_src":4, "bid":20, "bid_type":1, "ocpc_level":0, "ocpc_bid":200,\
                          "entity_id": 12},
                  {"user_id":53, "ad_lib_src":4, "bid":20, "bid_type":3, "ocpc_level":1, "ocpc_bid":200},
                  {"user_id":54, "ad_lib_src":4, "bid":20, "bid_type":3, "ocpc_level":2, "ocpc_bid":200},
                  {"user_id":55, "ad_lib_src":4, "bid":20, "bid_type":2, "ocpc_level":0, "ocpc_bid":200},
                  {"user_id":56, "ad_lib_src":4, "bid":20, "bid_type":1, "ocpc_level":0, "ocpc_bid":200}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
    def testBesUserAdjustBidPriorityAll(self):
        """test BesAdjustBid For Highest priority and bid_type,bid_level"""
        
        bes_user_adjust_bid_dict = BesUserAdjustBidDict()
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":5.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":0, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":2.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":8.0})
        bes_user_adjust_bid_dict.append(**{"user_id":54, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":6.0})
        bes_user_adjust_bid_dict.append(**{"user_id":55, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":7.0})
        bes_user_adjust_bid_dict.append(**{"user_id":52, "ad_lib_src":4, "cmatch":545,
                                           "adv_bid_ratio":9.0})
        bes_user_adjust_bid_dict.append(**{"user_id":52, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":10.0})
        bes_user_adjust_bid_dict.append(**{"user_id":52, "ad_lib_src":0, "cmatch":0,
                                           "adv_bid_ratio":11.0})
        bes_user_adjust_bid_dict.append(**{"user_id":56, "ad_lib_src":4, "cmatch":545,
                                           "adv_bid_ratio":12.0})
        bes_user_adjust_bid_dict.append(**{"user_id":56, "ad_lib_src":0, "cmatch":0,
                                           "adv_bid_ratio":14.0})
        self.t.feedas.setReloadFile(BesUserAdjustBidDict, bes_user_adjust_bid_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()
         
        #test cal pricesort_score,multarget_score, minbid and highest priority use user_id(51)
        exp_str = "adv_bid_ratio seek user_id[51],ad_lib_src[4],cmatch[700],adv_bid_ratio[5.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        #test bid_type, bid_level use user_id(51,53,54,55)
        exp_str = "adv_bid_ratio seek user_id[53],ad_lib_src[4],cmatch[700],adv_bid_ratio[2.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv_bid_ratio seek user_id[55],ad_lib_src[4],cmatch[700],adv_bid_ratio[7.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "adv_bid_ratio: user_id[54], bid_type[3], ocpc_level[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        #test higher priority use user_id(52)
        exp_str = "adv_bid_ratio seek user_id[52],ad_lib_src[4],cmatch[ALL],adv_bid_ratio[10.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #test default priority use user_id(56)
        exp_str = "adv_bid_ratio seek user_id[56],ad_lib_src[4],cmatch[700]," \
                  "adv_bid_ratio(default)[1.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testBesUseridSetMinbid(self):
        """test testBesUseridSetMinbid"""
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_userid_set_minbid", "1")

        bes_user_adjust_bid_dict = BesUserAdjustBidDict()
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":5.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":0, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":2.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":8.0})
        bes_user_adjust_bid_dict.append(**{"user_id":54, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":6.0})
        self.t.feedas.setReloadFile(BesUserAdjustBidDict, bes_user_adjust_bid_dict)

        bes_userid_minbid_dict = BesUseridMInbidDict()
        bes_userid_minbid_dict.append(**{"user_id":51, "cmatch":700, "minbid":10})
        bes_userid_minbid_dict.append(**{"user_id":51, "cmatch":0, "minbid":30})
        bes_userid_minbid_dict.append(**{"user_id":52, "cmatch":672, "minbid":20})
        bes_userid_minbid_dict.append(**{"user_id":52, "cmatch":0, "minbid":20})
        bes_userid_minbid_dict.append(**{"user_id":54, "cmatch":0, "minbid":20})
        self.t.feedas.setReloadFile(BesUseridMInbidDict, bes_userid_minbid_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        ##51: 读词典userid+cmatch 更新minbid + bid打折调整minbid   
        exp_str = "before set adv[51] minbid[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_userid_set_minbid seek user_id[51],cmatch[700] minbid[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after set adv[51] minbid[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv_bid_ratio seek user_id[51],ad_lib_src[4],cmatch[700],adv_bid_ratio[5.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv bid ratio: user_id[51], minbid[50], minbid_before[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ##52: 读词典userid+0 更新minbid + 未bid打折调整minbid   
        exp_str = "before set adv[52] minbid[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_userid_set_minbid seek user_id[52], cmatch[ALL] minbid[20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after set adv[52] minbid[20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv_bid_ratio seek user_id[52],ad_lib_src[4],cmatch[700],adv_bid_ratio(default)[1.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv bid ratio: user_id[52], minbid[20], minbid_before[20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ##53: 未命中词典 + bid打折
        exp_str = "before set adv[53] minbid[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_userid_set_minbid not seek user_id[53], cmatch[700]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv_bid_ratio seek user_id[53],ad_lib_src[4],cmatch[700],adv_bid_ratio[2.0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv bid ratio: user_id[53], minbid[10], minbid_before[5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #54: ocpc二阶广告，跳过逻辑
        exp_str = "adv_bid_ratio: user_id[54], bid_type[3], ocpc_level[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #55、56: 都没有命中词典，使用默认minbid
        exp_str = "bes_userid_set_minbid not seek user_id[55], cmatch[700]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_userid_set_minbid not seek user_id[56], cmatch[700]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testBesUseridMaxbid(self):
        """test testBesUseridMaxbid"""
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_ocpc_add_bid_limit", "1")

        bes_user_adjust_bid_dict = BesUserAdjustBidDict()
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":5.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":0, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":2.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":8.0})
        bes_user_adjust_bid_dict.append(**{"user_id":54, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":6.0})
        self.t.feedas.setReloadFile(BesUserAdjustBidDict, bes_user_adjust_bid_dict)

        bes_userid_maxbid = BesUseridMaxbidDict()
        bes_userid_maxbid.append(**{"userid":51, "maxbid":10})
        bes_userid_maxbid.append(**{"userid":52, "maxbid":20})
        self.t.feedas.setReloadFile(BesUseridMaxbidDict, bes_userid_maxbid)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[bes_user_adjust_bid] bes change user[51] cpcbid limit from [18] to [10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_user_adjust_bid] bes limit cpc user[51] bid[10] from ori[100] with limit[10]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_user_adjust_bid] adv bid ratio: user_id[51], pricesort_score[121950], "\
                "pricesort_q[12195], bid[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_user_adjust_bid] bes change user[52] cpcbid limit from [18] to [20]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_user_adjust_bid] bes limit cpc user[52] bid[20] from ori[20] with limit[20]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_user_adjust_bid] adv bid ratio: user_id[52], pricesort_score[243900], "\
                "pricesort_q[12195], bid[20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testBesEntityMaxbid(self):
        """test testBesEntityMaxbid"""
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_cpc_entity_bid_limit", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_get_enetity_id_from_proxy", "1")

        bes_user_adjust_bid_dict = BesUserAdjustBidDict()
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":5.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":0, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":2.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":8.0})
        bes_user_adjust_bid_dict.append(**{"user_id":54, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":6.0})
        self.t.feedas.setReloadFile(BesUserAdjustBidDict, bes_user_adjust_bid_dict)

        bes_maxbid = BesUserEntityMaxbidDict()
        bes_maxbid.append(**{"dim":2, "adid":51, "maxbid":10})
        bes_maxbid.append(**{"dim":1, "adid":12, "maxbid":30})
        self.t.feedas.setReloadFile(BesUserEntityMaxbidDict, bes_maxbid)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[bes_user_adjust_bid] bes change user[51] cpcbid limit from [18] to [10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_user_adjust_bid] bes limit cpc user[51] bid[10] from ori[100] with limit[10]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_user_adjust_bid] adv bid ratio: user_id[51], pricesort_score[121950], "\
                "pricesort_q[12195], bid[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_user_adjust_bid] bes change entity[12] cpcbid limit from [18] to [30]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_user_adjust_bid] bes limit cpc user[52] bid[20] from ori[20] with limit[30]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_user_adjust_bid] adv bid ratio: user_id[52], pricesort_score[243900], "\
                "pricesort_q[12195], bid[20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testBesTruncBidByBidtype(self):
        """test testBesTruncBidByBidtype"""
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43]."\
                                        "stra_desc[name=smart_bid]."\
                                        "plugin_desc[plugin_name=bes_trunc_bid_by_bidtype]."\
                                        "alive", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_get_enetity_id_from_proxy", "1")
        
        bes_user_adjust_bid_dict = BesUserAdjustBidDict()
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":5.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":0, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":2.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":8.0})
        bes_user_adjust_bid_dict.append(**{"user_id":54, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":6.0})
        self.t.feedas.setReloadFile(BesUserAdjustBidDict, bes_user_adjust_bid_dict)

        bes_maxbid = BesUserEntityMaxbidDict()
        bes_maxbid.append(**{"dim":2, "adid":51, "maxbid":10})
        bes_maxbid.append(**{"dim":1, "adid":12, "maxbid":30})
        self.t.feedas.setReloadFile(BesUserEntityMaxbidDict, bes_maxbid)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[bes_trunc_bid_by_bidtype] bes change user[51] cpcbid limit from [18] to [10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_trunc_bid_by_bidtype] bes limit cpc user[51] bid[10] from ori[100] with limit[10]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_multarget_pricesort_score] adv[1] bid[10] pricesort_q[12195] pricesort_score[121950] "\
                "multarget_score[0.00] ue_loss[0.00] multarget_pricesort_score[121950.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_trunc_bid_by_bidtype] bes change entity[12] cpcbid limit from [18] to [30]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_trunc_bid_by_bidtype] bes limit cpc user[52] bid[20] from ori[20] with limit[30]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[bes_user_adjust_bid] adv bid ratio: user_id[52], pricesort_score[243900], "\
                "pricesort_q[12195], bid[20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testBesTruncOcpcBidByDict(self):
        """test BesTruncOcpcBidByDict"""
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43]."\
                                        "stra_desc[name=smart_bid]."\
                                        "plugin_desc[plugin_name=bes_trunc_bid_by_bidtype]."\
                                        "alive", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_get_enetity_id_from_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_ocpc_bid_limit", "1")
        
        bes_user_adjust_bid_dict = BesUserAdjustBidDict()
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":5.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":0, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":2.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":8.0})
        bes_user_adjust_bid_dict.append(**{"user_id":54, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":6.0})
        self.t.feedas.setReloadFile(BesUserAdjustBidDict, bes_user_adjust_bid_dict)

        bes_user_cm_maxbid = BesOcpcBidLimitDict()
        bes_user_cm_maxbid.append(**{"user_id": 54, "cmatch": 700, "max_bid": 10})
        self.t.feedas.setReloadFile(BesOcpcBidLimitDict, bes_user_cm_maxbid)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[bes_trunc_bid_by_bidtype] bes limit ocpc user[54] "\
                "cmatch[700] bid[10] from ori[20] with limit[10]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_multarget_pricesort_score] adv[6] bid[18] pricesort_q[12195] "\
                "pricesort_score[219510] multarget_score[0.00] ue_loss[0.00] "\
                "multarget_pricesort_score[219510.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesMaxbidTargetEcpmDict(self):
        """test BesMaxbidTargetEcpmDict"""
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43]."\
                                        "stra_desc[name=smart_bid]."\
                                        "plugin_desc[plugin_name=bes_trunc_bid_by_bidtype]."\
                                        "alive", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_get_enetity_id_from_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_ocpc_bid_limit", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_raise_max_bid", "1")

        
        bes_user_adjust_bid_dict = BesUserAdjustBidDict()
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":5.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":0, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":2.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":8.0})
        bes_user_adjust_bid_dict.append(**{"user_id":54, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":6.0})
        self.t.feedas.setReloadFile(BesUserAdjustBidDict, bes_user_adjust_bid_dict)

        
        bes_max_bid_target_ecpm_dict = BesMaxbidTargetEcpmDict()
        # cpc 52
        bes_max_bid_target_ecpm_dict.append(**{"user_id": 52, "media_key": "700", "maxbid": 10, 
                "target_ecpm": 100000, "ee_fc_ratio_min": 0.3})
        # ocpc 54
        bes_max_bid_target_ecpm_dict.append(**{"user_id": 54, "media_key": "700", "maxbid": 10, 
                "target_ecpm": 100000, "ee_fc_ratio_min": 0.3})
        self.t.feedas.setReloadFile(BesMaxbidTargetEcpmDict, bes_max_bid_target_ecpm_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # before_raise_max_bid
        exp_str = "[bes_trunc_bid_by_bidtype] [before_raise_max_bid] adv[51] cmatch[700], appsid[], tu[] "\
                "before_bid[100], hit_raise_maxbid_flag[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_trunc_bid_by_bidtype] [before_raise_max_bid] adv[52] cmatch[700], appsid[], tu[] "\
                "before_bid[20], hit_raise_maxbid_flag[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_trunc_bid_by_bidtype] [before_raise_max_bid] adv[54] cmatch[700], appsid[], tu[] "\
                "before_bid[20], hit_raise_maxbid_flag[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        # seek BesMaxbidTargetEcpmDict
        exp_str = "[bes_trunc_bid_by_bidtype] adv[54] bid[20] get in BesMaxbidTargetEcpmDict, "\
                "max_bid[10], target_ecpm[100000], ee_fc_ratio_min[0.30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_trunc_bid_by_bidtype] adv[52] bid[20] get in BesMaxbidTargetEcpmDict, "\
                "max_bid[10], target_ecpm[100000], ee_fc_ratio_min[0.30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        
        # max_bid from BesMaxbidTargetEcpmDict and bid上截断
        exp_str = "[bes_trunc_bid_by_bidtype] adv[52] cmatch[700] "\
                "Truncate before_bid[20] to new_bid[10], hit_raise_maxbid_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_trunc_bid_by_bidtype] adv[54] cmatch[700] "\
                "Truncate before_bid[20] to new_bid[10], hit_raise_maxbid_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 重新计算multarget_pricesort_score
        exp_str = "[bes_trunc_bid_by_bidtype] adv[51] raise max_bid[4294967295] and get bid[100] "\
                "pricesort_score[1219500] multarget_pricesort_score[1219500.00]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_trunc_bid_by_bidtype] adv[52] raise max_bid[10] and get bid[10] "\
                "pricesort_score[121950] multarget_pricesort_score[121950.00]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_trunc_bid_by_bidtype] adv[54] raise max_bid[10] and get bid[10] "\
                "pricesort_score[121950] multarget_pricesort_score[121950.00]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        # adv 52跳过原有bid上截断
        exp_str = "[bes_trunc_bid_by_bidtype] adv[52] cmatch[700] hit_raise_maxbid_flag[1], "\
                "so not seek BesUserEntityMaxbidDict, and continue"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # adv 54跳过原有bid上截断
        exp_str = "[bes_trunc_bid_by_bidtype] adv[54] cmatch[700] hit_raise_maxbid_flag[1], "\
                "so not seek BesOcpcBidLimitDict, and continue"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesTruncOcpcBidByFtypeDict(self):
        """test BesTruncOcpcBidByFtypeDict"""
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43]."\
                                        "stra_desc[name=smart_bid]."\
                                        "plugin_desc[plugin_name=bes_trunc_bid_by_bidtype]."\
                                        "alive", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_get_enetity_id_from_proxy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_ocpc_bid_limit", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_ocpc_bid_limit_ftype", "1")
        
        bes_user_adjust_bid_dict = BesUserAdjustBidDict()
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":5.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":51, "ad_lib_src":0, "cmatch":0,
                                           "adv_bid_ratio":3.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":2.0})
        bes_user_adjust_bid_dict.append(**{"user_id":53, "ad_lib_src":4, "cmatch":0,
                                           "adv_bid_ratio":8.0})
        bes_user_adjust_bid_dict.append(**{"user_id":54, "ad_lib_src":4, "cmatch":700,
                                           "adv_bid_ratio":6.0})
        self.t.feedas.setReloadFile(BesUserAdjustBidDict, bes_user_adjust_bid_dict)

        bes_user_ftype_maxbid = BesOcpcBidLimitFtypeDict()
        bes_user_ftype_maxbid.append(**{"user_id": 54, "cmatch": 700, "ftype": 4, "max_bid": 10})
        self.t.feedas.setReloadFile(BesOcpcBidLimitFtypeDict, bes_user_ftype_maxbid)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[bes_trunc_bid_by_bidtype] limit ocpc user[54] cmatch[700] ftype[4] "\
                "bid[10] from ori[20] with limit[10]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_multarget_pricesort_score] adv[6] bid[18] pricesort_q[12195] "\
                "pricesort_score[219510] multarget_score[0.00] ue_loss[0.00] "\
                "multarget_pricesort_score[219510.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        

