#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: yuyang37
@copyright: Baidu Inc
@date: 2023.06.07
"""
from lib.feedasmodule.feedas_import import *
import time

class TestStylePluginProcessExp(FeedAsCase):
    """
    test style plugin process exp
    """

    OWNER = "yuyang37"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        confdict = {
                    "DYNC_use_adrest":"1",
                    "DYNC_adrest_log":"1",
                    "DYNC_bes_style_plugin_process_exp":"1",
                    "DYNC_protect_ad_cpm_by_maxcpm_new":"1",
                    "DYNC_calc_ad_cpm": "1",
                    "DYNC_bes_proctect_ad_cpm_online": "1",
                    "DYNC_bes_proctect_ad_cpm": "0",
                    "DYNC_proctect_ad_cpm_by_mincpm_fix": "1",
                    "DYNC_bs_req_add_tu_appsid": "1",
                    "DYNC_protect_ad_cpm_by_maxcpm": "1",
                    "DYNC_enable_apk_name_pv_filter":"1"
                }
        
        self.t.feedas.setConfsValue("switches", **confdict)
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:"\
                "IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "request_time":12345678
        }

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "pc_bes_dmp_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_protect_adcpm_srcids", "1288")

        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]"
                ".style_strategy_desc[strategy_name=truncate].style_plugin_desc[plugin_name=multiadvlist_pv_truncate]"
                ".alive", "0")
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]"
                ".style_strategy_desc[strategy_name=truncate].style_plugin_desc[plugin_name=exp]"
                ".plugin_name_exp", "multiadvlist_pv_truncate")
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]"
                ".style_strategy_desc[strategy_name=truncate].style_plugin_desc[plugin_name=exp]"
                ".alive", "1")

        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                                        "show_src_exp_conf[src_id=1288].exper[exper_id=0]" \
                                        ".truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].src_params.as_truncate_num", "3")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                                        "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                                        ".plugin_desc[plugin_name=default_show_control].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                                        "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                                        ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                                        "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                                        ".plugin_desc[plugin_name=set_status]" \
                                        ".plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                                        "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                                        ".plugin_desc[plugin_name=set_status]" \
                                        ".plugin_params.src_id_priority_list", '1288')

    def test_apk_dedup_func_style_plugin(self):
        """test_apk_dedup_func_style_plugin"""
        
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]"
                ".style_strategy_desc[strategy_name=truncate].style_plugin_desc[plugin_name=apk_name_dedup_func]"
                ".alive", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_apk_name_dedup_2_style_process_exp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_apkname_dedup_tu", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_multiadvlist_pv_truncate_advlist_exp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_pack_src_adv_add_adv_cmatch_exp", "1")

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"1288_app_sid"},' \
                '{"key":"tu", "value":"1288_tu_2"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu_2"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_app_sid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":1,
            "passport":987654421,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C444A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        bes_apkname_dedup_tu_dict = BesApknameDedupTuDict()
        bes_apkname_dedup_tu_dict.append(**{"tu": "1288_tu_2"})
        self.t.feedas.setReloadFile(BesApknameDedupTuDict, bes_apkname_dedup_tu_dict)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1111, "plan_id": 1111, "unit_id": 1111, "winfo_id": 1111,
                "idea_id": 1111, "bid": 300, "ad_type": 5001, "apk_name": "com.jiubang.bookv1",
                "title":"basketball", "mt_id": 3,
                "mt_json": "{'title':'basketball','brand':'弘成学历机构',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}],'reserved':{'siteid':666888, 'isC2s':1}}"},
                {"user_id": 2222, "plan_id": 2222, "unit_id": 2222, "winfo_id": 2222,
                "idea_id": 2222, "bid": 300, "ad_type": 5001, "apk_name": "com.jiubang.bookv1",
                "title":"basketball", "mt_id": 16515,
                "mt_json": "{'title':'basketball','user_name':'燕之屋官方旗舰店','brand':'弘成学历机构',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}],'reserved':{'siteid':666888, 'isC2s':1}}"},
                {"user_id": 3333, "plan_id": 3333, "unit_id": 3333, "winfo_id": 3333,
                "idea_id": 3333, "bid": 300, "ad_type": 5001, "apk_name": "com.jiubang.bookv2",
                "title":"basketball", "mt_id": 16515,
                "mt_json": "{'title':'basketball','user_name':'燕之屋官方旗舰店','brand':'弘成学历机构',"
                "'url':'http://m.zh?appKey=bf1089b00&appEntrance=20&useid=47605154&aid=604286010397&bd_vid=Pj63n1Wb',"
                "'pictures':[{'image':'60.jpg'}],'reserved':{'siteid':666888, 'isC2s':1}}"},
                {"user_id": 4444, "plan_id": 4444, "unit_id": 4444, "winfo_id": 4444,
                "idea_id": 4444, "bid": 500, "ad_type": 5001, "apk_name": "com.jiubang.bookv2",
                "title":"basketball", "mt_id": 16513,
                "mt_json": "{'title':'basketball','user_name':'燕之屋官方旗舰店','brand':'弘成学历机构',"
                "'url':'http://m.zh?appKey=bf1089b00&appEntrance=20','pictures':[{'image':'60.jpg'}],"
                "'reserved':{'siteid':666888, 'isC2s':1}}"}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "besas: pack_src_adv add adv cmatch[700]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "StylePluginManager run plugin[bes_protect_adcpm_func]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_proctect_ad_cpm_online: switch on"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "StylePluginManager run plugin[apk_name_dedup_func]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: do apk_name_dedup_func in style process"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: style process apk_name_dedup for tu[1288_tu_2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: style process apk_name_dedup for apk_name[com.jiubang.bookv1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: style process apk_name_dedup for apk_name[com.jiubang.bookv2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: style process apk_name_dedup filter adv, apk_name[com.jiubang.bookv1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: style process apk_name_dedup filter adv, apk_name[com.jiubang.bookv2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))   
        exp_str = "besas: style process insert_apk_name_set, apk_name[com.jiubang.bookv1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))   
        exp_str = "besas: style process insert_apk_name_set, apk_name[com.jiubang.bookv2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))   

        exp_str = "besas: use style_plugin_desc->plugin_name_exp [multiadvlist_pv_truncate]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "final_truncate_num[1] = min(as_truncate_num[3], truncate_num[1])"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "besas: style process multiadvlist_pv_truncate exp"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



     

        

    
