#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: chendongdong02
@copyright: Baidu Inc
@date: 2020.07.12
"""

from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue, AssertFalse
from lib.feedasmodule.feedas_import import BidLayerCpmThrDict, BesAdjustRatioSupportDict 
from lib.feedasmodule.feedas_import import idea_ctrq

class TestBesGspPriceUpdate(FeedAsCase):
    """
    test GSP price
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
            "DYNC_bes_gsp_update":"1",
            "DYNC_feedbes_roiq": "1",
            "DYNC_is_set_ad_cpm_ratio_notice":"1",
            "DYNC_proctect_ad_cpm_by_mincpm":"1",
            "DYNC_proctect_ad_cpm_by_mincpm_fix": "1",
            "DYNC_bes_proctect_ad_cpm":"1",
            "DYNC_bes_mingtou_adjust_ratio":"1",
            "DYNC_adjust_ad_cpm_cmatch_user_id":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", 5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", \
                1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                 "gid_conf[gid=43].stra_desc[name=data_prepare]" \
                 ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1288].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gsp_bes].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1288].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gsp_bes].plugin_params.is_use_cpm_thr_price", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", 1)
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":1000}) 
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":3000}) 
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":5000}) 
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'bid_type':1, 'width':370, 'height':245, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':3177, 'bid_type':3,\
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, 'bid_type':1,\
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.ModifyConfByCfmod("predictor_models",
                "predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)

    def test_gsp_price_update_1(self):
        """min_cpm"""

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
                "{\"key\":\"min_cpm\",\"value\":\"400\"},"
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
    
        exp_str = "adv[2] set price_cpm[40000.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1] set price_cpm[0.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] set gsp_score[104994.95]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] before gsp_score[28077.94]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] set gsp_score[40000.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_cpm=1054898,404676"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
    
    def test_gsp_price_update_2(self):
        """下发价格标签流量"""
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
                "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[80,100,200,300],'ratio':0.55}\"},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        bid_layer_cpm_thr = BidLayerCpmThrDict()
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"80", "ad_cpm_thr":"80"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"100", "ad_cpm_thr":"100"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"200", "ad_cpm_thr":"280"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"300", "ad_cpm_thr":"300"})
        self.t.feedas.setReloadFile(BidLayerCpmThrDict, bid_layer_cpm_thr)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = " ad_cpm=1054898,550809,184852"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = 'cpm_tag=300,300,100'
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "set cpm_thr_list[4] end"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] before gsp_score[28077.94]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] set price_cpm[54545.45]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1] set price_cpm[18181.82]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] set gsp_score[104994.95]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def test_gsp_price_update_3(self):
        """下发min_cpm流量同时有报价系数ad_cpm_ratio"""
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
                "{\"key\":\"min_cpm\",\"value\":\"250\"},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"1288_tu", "ad_lib_src":65535,
            "ad_cpm_ratio": 0.5, "adv_sort_ratio": 1.0, "adv_price_ratio": 1.0})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":3, "key_2":"*", "ad_lib_src":65535,
            "ad_cpm_ratio": 0.6, "adv_sort_ratio": 1.0, "adv_price_ratio": 1.0})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":1, "key_2":"*", "ad_lib_src":65535,
            "ad_cpm_ratio": 1.6, "adv_sort_ratio": 1.0, "adv_price_ratio": 1.0})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict) 

        self.t.feedas.restart()
        self.t.tester.sendReq()
       
        exp_str = "adv[3] set price_cpm[41666.67]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] set price_cpm[50000.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1] set price_cpm[15625.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] set gsp_score[104994.95]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] set gsp_score[50000.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_cpm=632938,252922,253796"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "adcpm_ratio=0.60,0.50,1.60"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
     
    def test_gsp_price_update_4(self):
        """min_cpm和价格标签同时下发"""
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
                "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[150,250,300,400],'ratio':0.55}\"},"
                "{\"key\":\"min_cpm\",\"value\":\"100\"},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        bid_layer_cpm_thr = BidLayerCpmThrDict()
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"150", "ad_cpm_thr":"150"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"250", "ad_cpm_thr":"250"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"300", "ad_cpm_thr":"300"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"400", "ad_cpm_thr":"400"})
        self.t.feedas.setReloadFile(BidLayerCpmThrDict, bid_layer_cpm_thr)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "l_info=(150,250,300,400,0.55)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "min_cpm=100"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "ad_cpm=1054898,730665,276029"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "adv[3] set price_cpm[72727.27]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] set gsp_score[72727.27]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[1] set price_cpm[27272.73]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[3] before gsp_score[104994.95]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
