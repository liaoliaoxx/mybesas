# -*- coding: gbk -*-
"""
@author: wangkezhong
@copyright: Baidu Inc
@date: 2019.07.18
"""
from lib.feedasmodule.feedas_import import *
import time

class TestHuichuanMediaInfo(FeedAsCase):
    """
     test huichuan media_info
    """
    OWNER = "wangkezhong"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['testHuichuanMediaInfo']

    def setUp(self):
        """公用配置等可在这里写"""
        
    def testHuichuanMediaInfo(self):
        """测试 testHuichuanTu"""

        confdict = {
            "src_num":1, 
            "user_id":1, 
            "src_id_0":1416,
            "req_num_0":3,
            "passport":987654321,
            "target_url":"www.baidu.com",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"screen_direction\",\"value\":\"0\"},"
                "{\"key\":\"ios\",\"value\":\"123456789ABCD\"},"
                "{\"key\":\"tu\",\"value\":\"1416_tu\"},"
                "{\"key\":\"nttp\",\"value\":\"3\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"\
                    "wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;"\
                    "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }    
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {"DYNC_huichuan_media_info": "1",
	            "DYNC_monitor_url_add_media_id":"1",
                    "DYNC_tu_to_media_id_update":"1",
                    "DYNC_fill_option_media_id":"1",
                    "DYNC_bes_media_package": "1",
                    "DYNC_add_appsid_into_bes_fenrun": "1",
                    "DYNC_adv_add_ori_bid": "1",
                    "DYNC_multiadvlist_debugpf":"1",
                    "DYNC_multiadvlist_cpm_compare":"1",
                    "DYNC_calc_ad_cpm": "1",
                    "DYNC_cpm_adv_calc_cpm": "1",
                    "DYNC_ad_cpm_fix_bes": "1",
                    "DYNC_media_package_key_fix":"1",
                    "DYNC_monitor_url_add_media_id":"1",
                    "DYNC_bs_req_add_tu_appsid":"1",
                    "DYNC_chargelog_field":"1"}

        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 73)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1416)
        
        #tu to mediaid
        tu_to_media_id_dict = TuMappingMediaIdUpdate()
        tu_to_media_id_dict.append(**{"src_id": 1416, "tu": "test_tu", "media_id": "[\t10    002\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1416, "tu": "1416_tu", "media_id":
            "[\t14160\t14161\t14162\t14163\t14164\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1301, "tu": "*", "media_id": "[\t10001\t]"})
        self.t.feedas.setReloadFile(TuMappingMediaIdUpdate, tu_to_media_id_dict)

        #bes media package dict
	bes_media_package_use_media_id_dict = BesMediaPackageDict()
        bes_media_package_use_media_id_dict.append(**{"media_package_key":"14160", "tag_version":"1|2,3|4"})
        bes_media_package_use_media_id_dict.append(**{"media_package_key":"14161", "tag_version":"1|2,3|4"})
        bes_media_package_use_media_id_dict.append(**{"media_package_key":"14162", "tag_version":"1|2,3|4"})
        bes_media_package_use_media_id_dict.append(**{"media_package_key":"14163", "tag_version":"1|2,3|4"})
        bes_media_package_use_media_id_dict.append(**{"media_package_key":"14164", "tag_version":"1|2,3|4"})
        bes_media_package_use_media_id_dict.append(**{"media_package_key":"1288_tu", "tag_version":"5|6,7|8,9|10"})
        self.t.feedas.setReloadFile(BesMediaPackageDict, bes_media_package_use_media_id_dict)

        #tu to trade
        tu_trade_map_dict = TuTradeMapDict()
        tu_trade_map_dict.append(**{"tu": "1416_tu", "app_trade1": 21, "app_trade2": 2109, "site_trade": 0})
        self.t.feedas.setReloadFile(TuTradeMapDict, tu_trade_map_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300,
                "title":"篮球", "mt_id": 3, 
                "mt_json": "{'title':'篮球','brand':'弘成学历机构-哈里魔法科学-3-3-4',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                ]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        # 请求解析 
        exp_str = "tu_to_media_id_update: tu[1416_tu] to media_id[14162]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "use mediaid[14162] as media package key"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "media_package_tag[1] media_package_version[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "DYNC_huichuan_media_info is on and is feed huichuan"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "media_info ttp[3] app_trade1[21] app_trade2[2109] site_trade[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[set_query_asp_log] add huichuan field app_trade1[21],app_trade2[2109],site_trade[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesMediaInfo(self):
        """测试 testBesTu"""

        confdict = {
            "src_num":1, 
            "user_id":1, 
            "src_id_0":1301,
            "req_num_0":3,
            "passport":987654321,
            "target_url":"www.baidu.com",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"screen_direction\",\"value\":\"0\"},"
                "{\"key\":\"ios\",\"value\":\"123456789ABCD\"},"
                "{\"key\":\"app_sid\",\"value\":\"1301_appsid\"},"
                "{\"key\":\"tu\",\"value\":\"1301_tu\"},"
                "{\"key\":\"nttp\",\"value\":\"3\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"\
                    "wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;"\
                    "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }    
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {"DYNC_huichuan_media_info": "1",
	            "DYNC_monitor_url_add_media_id":"1",
                    "DYNC_tu_to_media_id_update":"1",
                    "DYNC_fill_option_media_id":"1",
                    "DYNC_bes_media_package": "1",
                    "DYNC_add_appsid_into_bes_fenrun": "1",
                    "DYNC_adv_add_ori_bid": "1",
                    "DYNC_multiadvlist_debugpf":"1",
                    "DYNC_multiadvlist_cpm_compare":"1",
                    "DYNC_calc_ad_cpm": "1",
                    "DYNC_cpm_adv_calc_cpm": "1",
                    "DYNC_ad_cpm_fix_bes": "1",
                    "DYNC_media_package_key_fix":"1",
                    "DYNC_monitor_url_add_media_id":"1",
                    "DYNC_bs_req_add_tu_appsid":"1",
                    "DYNC_chargelog_field":"1",
                    "DYNC_changshang_tradeid_fix":"1",
                    "DYNC_add_bes_field":"1",
                    "DYNC_media_cate_v2":"1"}

        self.t.feedas.setConfsValue("switches", **confdict)

        #self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 73)
        #self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1416)
        
        #tu to trade
        tu_trade_map_dict = TuTradeMapDict()
        tu_trade_map_dict.append(**{"tu": "1301_tu", "app_trade1": 24, "app_trade2": 2406, "site_trade": 0})
        self.t.feedas.setReloadFile(TuTradeMapDict, tu_trade_map_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300,
                "title":"篮球", "mt_id": 3, 
                "mt_json": "{'title':'篮球','brand':'弘成学历机构-哈里魔法科学-3-3-4',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                ]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        # 请求解析 
        exp_str = "huichuan trade info is app_trade1[24], app_trade2[2406], site_trade[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "app_sid[1301_appsid] media_cate1[8001] media_cate2[800102]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

