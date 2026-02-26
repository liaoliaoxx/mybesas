#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: chendongdong02
@copyright: Baidu Inc
@date: 2019.11.18
"""

from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue, AssertFalse
from lib.feedasmodule.feedas_import import BidLayerCpmThrDict 
from lib.feedasmodule.feedas_import import idea_ctrq

class TestNovelBidLayerInfo(FeedAsCase):
    """
    test novel bid layer info
    """
    OWNER = "chendongdong02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common configuration can be written here"""

        # switches
        confdict = {
            "DYNC_component_mt":"1",
            "DYNC_enable_novel_bid_layer":"1",
            "DYNC_calc_ad_cpm": "1",
            "DYNC_ad_cpm_layer_fix": "1",
            "DYNC_novel_bid_layer_new": "1",
            "DYNC_get_pic_size_from_feedbs_res":"1",
            "DYNC_add_bes_ad_cpm_log":"1",
            "DYNC_is_set_bes_ori_ad_cpm_asp":"1",
            "DYNC_is_set_ad_cpm_ratio_notice":"1",
            "DYNC_adjust_ad_cpm_cmatch_user_id":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", 5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", \
                1288)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", \
                6)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                 "gid_conf[gid=43].stra_desc[name=data_prepare]" \
                 ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                 "gid_conf[gid=43].stra_desc[name=data_prepare]" \
                 ".plugin_desc[plugin_name=set_status].alive", 1)
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":1000}) 
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":3000}) 
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":5000}) 
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'width':370, 'height':245, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

    def test_parse_bid_layer_info_empty(self):
        """ test parse res empty"""

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3177\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"bid_layer_info\",\"value\":\"\"},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
       
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "parse res is empty"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bid_layer_info or ratio is empty"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_parse_divide_ratio(self):
        """ratio is 0.0"""

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3177\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[100,200,300,350,400],'ratio':0.0}\"},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
       
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "parse res info[{'layer':[100,200,300,350,400],'ratio':0.0}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bid_layer_info or ratio is empty"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_parse_bid_layer_dict(self):
        """not found in dict"""

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3177\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[100,200,300,350,400],'ratio':0.55}\"},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
       
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "parse res info[{'layer':[100,200,300,350,400],'ratio':0.55}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "found cpm_thr empty"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_ad_cpm_bid_layer_1(self):
        """
        deliver 0 bid layer
        not filter lowest adv
        pares expected min cpm empty
        """
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3177\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[0,100,200,300],'ratio':0.55}\"},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        bid_layer_cpm_thr = BidLayerCpmThrDict()
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"100", "ad_cpm_thr":"100"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"200", "ad_cpm_thr":"200"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"300", "ad_cpm_thr":"300"})
        self.t.feedas.setReloadFile(BidLayerCpmThrDict, bid_layer_cpm_thr)
        self.t.feedas.restart()
        self.t.tester.sendReq()
         
        exp_str = "res=(3,)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "parse res info[{'layer':[0,100,200,300],'ratio':0.55}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'ad_cpm=530570,352218,6245'
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = 'ept_cpm=0'
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        
        exp_str = "cpm_tag=200,100,0"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "parse expected min cpm on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "expected_min_cpm[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_ad_cpm[6245], bid_layer[0], new_ad_cpm[6245]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_ad_cpm[352218], bid_layer[100], new_ad_cpm[352218]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_ad_cpm[530570], bid_layer[200], new_ad_cpm[530570]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_ad_print:set_novel_price_tag:[200_0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_ad_print:set_novel_price_tag:[100_0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_ad_print:set_novel_price_tag:[0_0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def test_ad_cpm_bid_layer_2(self):
        """
        parse expected min cpm
        filter lowest adv
        """
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3177\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[100,200,300,400],'ratio':0.55}\"},"
                "{\"key\":\"expected_minimum_cpm\",\"value\":\"200\"},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        bid_layer_cpm_thr = BidLayerCpmThrDict()
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"100", "ad_cpm_thr":"100"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"200", "ad_cpm_thr":"260"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"300", "ad_cpm_thr":"300"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"400", "ad_cpm_thr":"380"})
        self.t.feedas.setReloadFile(BidLayerCpmThrDict, bid_layer_cpm_thr)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "parse res info[{'layer':[100,200,300,400],'ratio':0.55}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse expected min cpm on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "expected_min_cpm[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_ad_cpm[530570], bid_layer[200], new_ad_cpm[530570]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_ad_cpm[352218], bid_layer[100], new_ad_cpm[352218]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'ad_cpm=530570,352218'
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "cpm_tag=200,100"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = 'ept_cpm=200'
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "ad_cpm_layer_filter ad_cpm[6245] and bid_layer[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "delete adv[1], reason[183]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_ad_print:set_novel_price_tag:[200_200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_ad_print:set_novel_price_tag:[100_200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def test_ad_cpm_bid_layer_3(self):
        """
        parse expected min cpm
        filter lowest adv
        """
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3177\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[100,200,300,400],'ratio':0.55}\"},"
                "{\"key\":\"expected_minimum_cpm\",\"value\":\"200\"},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        bid_layer_cpm_thr = BidLayerCpmThrDict()
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"100", "ad_cpm_thr":"100"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"400", "ad_cpm_thr":"400"})
        self.t.feedas.setReloadFile(BidLayerCpmThrDict, bid_layer_cpm_thr)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "parse res info[{'layer':[100,200,300,400],'ratio':0.55}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_ad_cpm[530570], bid_layer[100], new_ad_cpm[361600]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_ad_cpm[352218], bid_layer[100], new_ad_cpm[352218]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'ad_cpm=530570,352218'
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "cpm_tag=100,100"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "im_ad_print:set_novel_price_tag:[100_200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_ad_print:set_novel_price_tag:[100_200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def test_ad_cpm_bid_layer_4(self):
        """
        parse expected min cpm
        filter lowest adv
        """
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3177\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[0,100,200,300,400],'ratio':0.55}\"},"
                "{\"key\":\"expected_minimum_cpm\",\"value\":\"200\"},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        bid_layer_cpm_thr = BidLayerCpmThrDict()
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"100", "ad_cpm_thr":"100"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"200", "ad_cpm_thr":"260"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"400", "ad_cpm_thr":"380"})
        self.t.feedas.setReloadFile(BidLayerCpmThrDict, bid_layer_cpm_thr)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "parse res info[{'layer':[0,100,200,300,400],'ratio':0.55}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_ad_cpm[530570], bid_layer[200], new_ad_cpm[530570]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_ad_cpm[352218], bid_layer[100], new_ad_cpm[352218]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'ad_cpm=530570,352218,6245'
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "cpm_tag=200,100,0"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "im_ad_print:set_novel_price_tag:[200_200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "im_ad_print:set_novel_price_tag:[100_200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv idea_id[2] set asplog bes_ori_ad_cpm[352218]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "adv idea_id[1] set asplog bes_ori_ad_cpm[6245]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
