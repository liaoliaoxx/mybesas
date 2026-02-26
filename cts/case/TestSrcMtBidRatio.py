#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: fanxiaoyu01
@copyright: Baidu Inc  
@date: 2023.10.30
"""

from lib.feedasmodule.feedas_import import *
import time

class TestSrcMtBidRatio(FeedAsCase): 
    """
    set different bid ratio with different src_id
    """
    OWNER = "fanxiaoyu01"
    RESTART = False
    quick = ["ALL"]
    slow = []  
    daily = [] 
    ignorelist = [] 

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                                        "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "ocpx_process_post_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_new].plugin_params.minbid", 10)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_ocpc_bid_ratio_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_ocpc_bid_ratio_support]."\
                "plugin_params.ocpc_bid_ratio", 1.0)

        confdict = {
                    "DYNC_ocpc_feedback": "1",
                    "DYNC_seperate_roiq_model": "1",
                   }
        self.t.feedas.setConfsValue("switches", **confdict)

        confdict = {
            "search_id":1,
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"device_id\",\"value\":\"idfa_test_123\"}"
            "]}",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def test_set_diff_bid_ratio_ocpc_src_mt_id(self):
        """set diff bid_ratio with diff src_id"""
        confdict = {
            "DYNC_src_mt_bid_ratio_ocpc":"1",
            "DYNC_ocpc_feedback":"1",
        } 
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()

        update = [{"idea_id":1111, "unit_id":101, "plan_id":201, "user_id":301, \
                "bid":4000, "ad_type":4, "bid_type": 3, "ocpc_bid": 300, "ocpc_level": 2}]
        feedbsdata.setAd(len(update), update) 
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.feedas.restart()
        self.t.tester.sendReq() 

        exp_str = "[bes_ocpc_bid_ratio_support] adv[1111] original ocpc bid_ratio[1.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "[bes_ocpc_bid_ratio_support] adv[1111] change bid_ratio with src_mt_bid_ratio[0.600000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 


    def test_set_diff_ocpc_bid_ratio_with_diff_src_mt_id_form_prepose(self):
        """测试set diff bid_ratio with diff src_id"""
        
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":6,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
                        "wbwsver:IE_explorer;wosver:windows;wbwsid:800;"
                        "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1092].stra_desc[name=smart_bid].plugin_desc[plugin_name=bes_ocpc_bid_ratio_support]"\
                        ".alive", 1)
        confdict = {
            "DYNC_src_mt_bid_ratio_adjust":"1",
            "DYNC_src_mt_form_prepose_ratio_adjust_ocpc":"1",
            "DYNC_src_mt_form_prepose_ratio_adjust":"1",
            "DYNC_set_bda_nodiff_dtime":"1",
            "DYNC_use_adrest":"1",
            "DYNC_adrest_log":"1",
            "DYNC_form_prepose_comment":"1",
            "DYNC_ocpc_feedback":"1",
        } 
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()

        update = [
                {"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, "bid":4000, 
                "ad_type":4, "bid_type": 3, "ocpc_bid": 300, "ocpc_level": 2, 
                "title":"title_t", "desc":"baichuan ads desc", 
                "target_url": "https://www.baidu.com", 
                "show_url": "www.baidu.com",
                "mt_id": 16515, "mt_json": "{'title':'test_title','brand':'jfjd','desc':'test_desc',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id": 2, "bid":4000, 
                "ad_type":4, "bid_type": 3, "ocpc_bid": 300, "ocpc_level": 2,
                "title":"fdsl", "desc":"baichuan ads desc", 
                "target_url": "https://www.baidu.com?test=a", 
                "show_url": "www.baidu.com",
                "mt_id": 16515, "mt_json": "{'title':'fsdlk','brand':'fdsf','desc':'test_desc',"
                "'url':'http://m.4','pictures':[{'image':'86.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id": 3, "bid":4000, 
                "ad_type":4, "bid_type": 3, "ocpc_bid": 300, "ocpc_level": 2,
                "title":"fdsfs", "desc":"baichuan ads desc", 
                "target_url": "https://www.sougou.com", 
                "show_url": "www.baidu.com",
                "mt_id": 16515, "mt_json": "{'title':'fsdfds','brand':'','desc':'test_desc',"
                "'url':'http://m.4','pictures':[{'image':'86.jpg'}]}"},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "idea_id": 4, "bid":4000, 
                "ad_type":4, "bid_type": 3, "ocpc_bid": 300, "ocpc_level": 2,
                "title":"fsdfkjl", "desc":"baichuan ads desc", 
                "target_url": "https://www.baidu.com", 
                "show_url": "www.baidu.com",
                "mt_id": 16515, "mt_json": "{'title':'fsdlfkj','brand':'jflskdfj','desc':'test_desc',"
                "'url':'http://m.4','pictures':[{'image':'86.jpg'}]}"},
                {"user_id": 5, "plan_id": 5, "unit_id": 5, "winfo_id": 5, "idea_id": 5, "bid":4000, 
                "ad_type":4, "bid_type": 3, "ocpc_bid": 300, "ocpc_level": 2,
                "title":"fdsfjlk", "desc":"baichuan ads desc", 
                "target_url": "https://www.baidu.com", 
                "show_url": "www.baidu.com",
                "mt_id": 16525, "mt_json": "{'title':'fsdjlfkj','brand':'','desc':'test_desc',"
                "'url':'http://m.4','pictures':[{'image':'86.jpg'}]}"},
        ]


        feedbsdata.setAd(len(update), update) 
        self.t.feedproxystub.setFPData(feedbsdata) 

        form_prepose_info = FormPreposeInfo()
        form_prepose_info.append(**{"url_sign":18267849082150560108, "newstyle_mt_id":16545, "json_id":1, \
                "newstyle_json":"{'buttonName':'buttion_name', 'formTitle':'form_title'}", \
                "comment":'5 pinglun', "add_param_to_lp_url":1})
        self.t.feedas.setReloadFile(FormPreposeInfo, form_prepose_info)

        # set feed adrest stub
        fadata = FeedAsAdrestStubData()
        update_list = [{"status": 0, "nst_items":[]}, {"status": 0, "nst_items":[]}, {"status": 0, "nst_items":[]}, \
                {"status": 1, "nst_items":[{"mt_id":16524, "json_id":1, \
                "json":"{'phone':'010-666888','desc':'fsdjlj','btntext':'fdsjlkj'}"},\
                {"mt_id":16525, "json_id":2, "json":"{'phone':'010-666888','desc':'fsdkfjl','btntext':'lsfkjdl'}"}]}, \
                {"status": 0, "nst_items":[{"mt_id":16524, "json_id":1, \
                
                "json":"{'phone':'010-666888','desc':'fjlksdj','btntext':'jfdkslj'}"}, \
                {"mt_id":16525, "json_id":2, "json":"{'phone':'010-666888','desc':'fsdjlfk','btntext':'fsjdlj'}"}]}]
        fadata.setAdRest(len(update_list), update_list)
        self.t.adreststub.setFBData(fadata) 

        self.t.feedas.restart()
        self.t.tester.sendReq() 

        exp_str = "[bes_ocpc_bid_ratio_support] adv[1] original bid_ratio[1.000000], src_id[1092]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "[get_src_mt_newstyle_info_desc] src_mt_info_conf search src_id[1092] "\
                "mt_id[16515] newstyle_id[16545] success"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
        exp_str = "[bes_ocpc_bid_ratio_support] adv[1] change bid_ratio "\
                "with src_mt_form_prepose_ratio_adjust_ocpc[1.600000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str)) 
