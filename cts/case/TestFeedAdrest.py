#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yangziqiang
@copyright: Baidu Inc
@date: 2017.11.08
"""
from lib.feedasmodule.feedas_import import *
import time

class TestFeedAdrestCase(FeedAsCase):
    """
     feed adrest  case
    """
    OWNER = "yangziqiang"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        confdict = {
                    "DYNC_use_adrest":"1",
                    "DYNC_adrest_log":"1",
                    
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":4,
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

        # set strategy_plugin.conf
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=dedup].plugin_desc[plugin_name=dedup_proc].alive",
            0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=filter].plugin_desc[plugin_name=thr_filter].alive",0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=filter].plugin_desc[plugin_name=blacklist_status_filter].alive",0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"
            ".plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
            "show_src_exp_conf[src_id=1092].exper[exper_id=0].truncate_num", 7)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1092].stra_desc[name=filter].plugin_desc[plugin_name=newstyle_mt_filter].alive",
            1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1092].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive",
            "1")

    def test_close_adrest(self):

        """test close adrest"""
        confdict = {"DYNC_use_adrest":"0"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "use_adrest is off, not request feed adrest"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_adrest_ovlexp(self):
        """test adrest ovlexp"""

        self.t.feedas.restart()
        self.t.tester.sendReq('-e 1001#1#src_item_desc[0].select_exp:200@feedadrest') 

        exp_str = 'ovlexp params[0]: name[src_item_desc[0].select_exp], value[200], adrest_ovlexp'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_interact_with_adrest(self):
        """test interact with adrest"""

        self.t.feedas.setGflag("enable_pa_mixer")
        confdict = {
            "DYNC_set_bda_nodiff_dtime":"1",
            "DYNC_enable_pa_mixer":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":51, "winfo_id":51, "user_id":51, "bid":10, "comp_info":[{"comp_json_id":1, "comp_mt_id":16524}, {"comp_json_id":2, "comp_mt_id":16524}]}, 
                {"idea_id":52, "winfo_id":52, "user_id":52, "bid":10, "comp_info":[{"comp_json_id":3, "comp_mt_id":16524}]},
                {"idea_id":204, "winfo_id":1723349, "user_id":784, "unit_id":199, "plan_id":623, "bid":10, "ad_type":1000, "comp_info":[{"comp_json_id":4, "comp_mt_id":16533}]}] 
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":51, "ctrq":20})
        idea_ctrq_dict.append(**{"idea_id":52, "ctrq":10})
        idea_ctrq_dict.append(**{"idea_id":204, "ctrq":100})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set feed adrest stub
        fadata = FeedAsAdrestStubData()
        update_list = [{"nst_items":[{"mt_id":16524, "json_id":1, "json":"{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}"}, {"mt_id":16524, "json_id":2, "json":"{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}"}]}, {"nst_items":[{"mt_id":16524, "json_id":3, "json":"{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}"}]}, {"nst_items":[{"mt_id":16533, "json_id":4, "json":"{'schema':'baiduboxapp://swan','from':'5002'}"}]}]
        fadata.setAdRest(len(update_list), update_list)
        self.t.adreststub.setFBData(fadata) 

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[make_adrest_request] adrest_request add adv[51] idea_id[51], winfo_id[51], unit_id[1], plan_id[1], user_id[51]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[make_adrest_request] adrest_request add adv[52] idea_id[52], winfo_id[52], unit_id[2], plan_id[2], user_id[52]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[make_adrest_request] adrest_request add adv[204] idea_id[204], winfo_id[1723349], unit_id[199], plan_id[623], user_id[784]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[make_adrest_request] adrest_request add src_id[1092]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[handle_response] adrest_response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[parse_adrest_response] adrest adv[51] add newstyle[16524] json_id[1] mt_json[{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[parse_adrest_response] adrest adv[52] add newstyle[16524] json_id[3] mt_json[{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_interact_with_adrest_using_comp_info(self):
        """test interact with adrest using comp info"""

        self.t.feedas.setGflag("enable_pa_mixer")
        confdict = {
            "DYNC_set_bda_nodiff_dtime":"1",
            "DYNC_enable_pa_mixer":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":51, "winfo_id":51, "user_id":51, "bid":10,"comp_info":[{"comp_json_id":1, "comp_mt_id":16524},{"comp_json_id":2, "comp_mt_id":16524}]}, 
                {"idea_id":52, "winfo_id":52, "user_id":52, "bid":10,"comp_info":[{"comp_json_id":3, "comp_mt_id":16524}]},
                  {"idea_id":204, "winfo_id":1723349, "user_id":784, "unit_id":199, "plan_id":623, "bid":10, "ad_type":1000}] 
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":51, "ctrq":20})
        idea_ctrq_dict.append(**{"idea_id":52, "ctrq":10})
        idea_ctrq_dict.append(**{"idea_id":204, "ctrq":100})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        # set feed adrest stub
        fadata = FeedAsAdrestStubData()
        update_list = [{"nst_items":[{"mt_id":16524, "json_id":1, "json":"{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}"}, {"mt_id":16524, "json_id":2, "json":"{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}"}]}, {"nst_items":[{"mt_id":16524, "json_id":3, "json":"{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}"}]}, {"nst_items":[{"mt_id":16533, "json_id":4, "json":"{'schema':'baiduboxapp://swan','from':'5002'}"}]}]
        fadata.setAdRest(len(update_list), update_list)
        self.t.adreststub.setFBData(fadata) 

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adrest_request add adv[51] comp_json_id[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adrest_request add adv[51] comp_json_id[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[make_adrest_request] adrest_request add adv[51] idea_id[51], winfo_id[51], unit_id[1], plan_id[1], user_id[51]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adrest_request add adv[52] comp_json_id[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[make_adrest_request] adrest_request add adv[52] idea_id[52], winfo_id[52], unit_id[2], plan_id[2], user_id[52]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[make_adrest_request] adrest_request add adv[204] idea_id[204], winfo_id[1723349], unit_id[199], plan_id[623], user_id[784]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[make_adrest_request] adrest_request add src_id[1092]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[handle_response] adrest_response"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adrest adv[51] get_mt_id[16524] from_json_id[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adrest adv[51] get_mt_id[16524] from_json_id[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adrest adv[51] do dedup newstyle_mt_id[16524]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[parse_adrest_response] adrest adv[51] add newstyle[16524] json_id[1] mt_json[{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[parse_adrest_response] adrest adv[51] add newstyle[16524] json_id[2] mt_json[{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adrest adv[52] get_mt_id[16524] from_json_id[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[parse_adrest_response] adrest adv[52] add newstyle[16524] json_id[3] mt_json[{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_request_adrest_update1(self):
        """test request_adrest_update 1092"""
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adrest_request_update", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq() 
        
        exp_str = "src_id[1092] is_req_adrest true"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "use_adrest is on, request feed adrest"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set adrest_timeout[10000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_request_adrest_update2(self):
        """test request_adrest_update 1288"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"asdfasdfasdfasdfa123"},' \
                '{"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"123"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"}]} ]}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adrest_request_update", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq() 
        
        exp_str = "tu[123] is in req_adrest_tu_list[123,321]" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "src_id[1288] is_req_adrest true"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "use_adrest is on, request feed adrest"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_void_req_adrest(self):
        """test request_adrest_update 1288"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"asdfasdfasdfasdfa123"},' \
                '{"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"123"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"}]} ]}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_req_adrest_when_cta_included", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adrest_request_update", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq() 
        
        #exp_str = "adv comp_mt_id[16578], allow cta to req adrest" 
        exp_str = "request adrest failed because cta is not included" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



    def test_allow_cta_to_req_adrest(self):
        """test request_adrest_update 1288"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"asdfasdfasdfasdfa123"},' \
                '{"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"123"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"}]} ]}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_req_adrest_when_cta_included", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adrest_request_update", "1")

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":51, "winfo_id":51, "user_id":51, "bid":10, "comp_info": \
        [{"comp_json_id":1, "comp_mt_id":16578}, {"comp_json_id":2, "comp_mt_id":16524}]}, 
                {"idea_id":52, "winfo_id":52, "user_id":52, "bid":10,\
                "comp_info":[{"comp_json_id":3, "comp_mt_id":16524}]},
                {"idea_id":204, "winfo_id":1723349, "user_id":784, "unit_id":199, "plan_id":623, "bid":10,\
                "ad_type":1000, "comp_info":[{"comp_json_id":4, "comp_mt_id":16533}]}] 

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.feedas.restart()
        self.t.tester.sendReq() 
        
        exp_str = "adv comp_mt_id[16578], allow cta to req adrest" 
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

