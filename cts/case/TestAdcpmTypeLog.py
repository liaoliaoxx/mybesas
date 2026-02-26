# -*- coding: gbk -*-
"""
@author: liupeisen
@copyright: Baidu Inc
@date: 2019.11.10
"""
from lib.feedasmodule.feedas_import import *
import time

class TestAdcpmTypeLog(FeedAsCase):
    """
    test adcpm_type in as notice
    """

    OWNER = "liupeisen"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置

        t_pass = int(time.time()) - 29900
        t_accept = int(time.time()) - 20
        shown_info = "{'pv': [{'ad': [{'uid': 32, 'wdid': 1}], 't': %s}, " \
        "{'ad': [{'uid': 33, 'wdid': 133}, {'uid': 132, 'wdid': 32}], " \
        "'t': %s}]}" % (t_pass, t_accept)
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":6,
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_component_mt", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_feedproxy_switch", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_is_set_adcpm_type", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_notice_add_tu_appsid_fix", "1")


    def test_adcpm_type_1(self):
        """
        test adcpm_type in notice log for src_id: 1288 (when DYNC_is_set_adcpm_type is on) """

        general_trans_data = '{"data_type":"feedas",'\
                '"trans_info_list":[{"key":"refresh_state","value":"2"},'\
                '{"key":"refresh_count","value":"5"},'\
                '{"key":"ssp_protection_setting", "value_list":[{"key":"s1", "value":"11"}]},'\
                '{"key": "fenrun_1288", "value_list":['\
                    '{"key":"wi","value":"1288_wi"},'\
                    '{"key":"fn","value":"1288_fn"},'\
                    '{"key":"ctk","value":"1288_ctk"},'\
                    '{"key":"tu","value":"1288_tu"},'\
                    '{"key":"adclass", "value":"1288_adclass"},'\
                    '{"key":"tm","value":"1288_tm"},'\
                    '{"key":"acid","value":"1288_acid"},'\
                    '{"key":"sdk_v","value":"1288_sdkv"},'\
                    '{"key":"ssp","value":"1288_ssp"},'\
                    '{"key":"td","value":"1288_td"},'\
                    '{"key":"ch","value":"1288_ch"},'\
                    '{"key":"nttp","value":"1288_nttp"},'\
                    '{"key":"app_sid","value":"1288_appsid"}]},' \
                '{"key":"fc_mt_whitelist_new","value_list":[' \
                '{"key":"mt_id_1", "value":"3176"},' \
                '{"key":"mt_id_2", "value":"3176,16524"}]}]}'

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
        confdict = {
                    "DYNC_ssp_protection": "1",
                    }

        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", \
                6)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", \
                1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                 "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                 ".plugin_desc[plugin_name=set_status].alive",
                 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                ".plugin_desc[plugin_name=set_status].plugin_params.is_set_src_id_priority", \
                1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                ".plugin_desc[plugin_name=set_status].plugin_params.src_id_priority_list", \
                '1288')
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", \
                1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_adcpm_for_adx].alive", 1)

                # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300,
                "title":"篮球", "mt_id": 3,
                "mt_json": "{'title':'篮球','brand':'弘成学历机构-哈里魔法科学-3-3-4',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2,
                "idea_id": 2, "bid": 300,
                "title":"篮球", "mt_id": 3,
                "mt_json": "{'title':'篮球','brand':'TapTap-嗳尚啵仔鱼-2-3-5',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300,
                "title":"篮球", "mt_id": 3,
                "mt_json": "{'title':'篮球','brand':'精时恒达-吉林禹王防水-2-2-7',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4,
                "idea_id": 7, "bid": 300,
                "title":"篮球", "mt_id": 3,
                "mt_json": "{'title':'篮球','brand':'天使口腔医院-欧蔓朵-3-3',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        ## eshow ok, std ok, compute adcpm_ratio
        exp_str = "set tu_ideaid[1288_tu_1]'s adcpm_type is [5]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ## eshow ok, std not ok, compute adcpm_ratio and max
        exp_str = "set tu_ideaid[1288_tu_2]'s adcpm_type is [4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ## eshow not ok
        exp_str = "set tu_ideaid[1288_tu_3]'s adcpm_type is [2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_adcpm_type_2(self):
        """
        test setid in notice log for src_id: 1288 (when set_adcpm_for_adx is not alive) """

        general_trans_data = '{"data_type":"feedas",'\
                '"trans_info_list":[{"key":"refresh_state","value":"2"},'\
                '{"key":"refresh_count","value":"5"},'\
                '{"key":"ssp_protection_setting", "value_list":[{"key":"s1", "value":"11"}]},'\
                '{"key": "fenrun_1288", "value_list":['\
                    '{"key":"wi","value":"1288_wi"},'\
                    '{"key":"fn","value":"1288_fn"},'\
                    '{"key":"ctk","value":"1288_ctk"},'\
                    '{"key":"tu","value":"1288_tu"},'\
                    '{"key":"adclass", "value":"1288_adclass"},'\
                    '{"key":"tm","value":"1288_tm"},'\
                    '{"key":"acid","value":"1288_acid"},'\
                    '{"key":"sdk_v","value":"1288_sdkv"},'\
                    '{"key":"ssp","value":"1288_ssp"},'\
                    '{"key":"td","value":"1288_td"},'\
                    '{"key":"ch","value":"1288_ch"},'\
                    '{"key":"nttp","value":"1288_nttp"},'\
                    '{"key":"app_sid","value":"1288_appsid"}]},' \
                '{"key":"fc_mt_whitelist_new","value_list":[' \
                '{"key":"mt_id_1", "value":"3176"},' \
                '{"key":"mt_id_2", "value":"3176,16524"}]}]}'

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
        confdict = {
                    "DYNC_ssp_protection": "1",
                    }

        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", \
                6)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", \
                1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                 "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                 ".plugin_desc[plugin_name=set_status].alive",
                 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                ".plugin_desc[plugin_name=set_status].plugin_params.is_set_src_id_priority", \
                1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                ".plugin_desc[plugin_name=set_status].plugin_params.src_id_priority_list", \
                '1288')
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", \
                1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_adcpm_for_adx].alive", 0)


        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300,
                "title":"篮球", "mt_id": 3,
                "mt_json": "{'title':'篮球','brand':'弘成学历机构-哈里魔法科学-3-3-4',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2,
                "idea_id": 2, "bid": 300,
                "title":"篮球", "mt_id": 3,
                "mt_json": "{'title':'篮球','brand':'TapTap-嗳尚啵仔鱼-2-3-5',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300,
                "title":"篮球", "mt_id": 3,
                "mt_json": "{'title':'篮球','brand':'精时恒达-吉林禹王防水-2-2-7',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4,
                "idea_id": 7, "bid": 300,
                "title":"篮球", "mt_id": 3,
                "mt_json": "{'title':'篮球','brand':'天使口腔医院-欧蔓朵-3-3',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        
    def test_adcpm_type_3(self):
        """
        test adcpm_type=GLOBAL_RATIO
        """
        general_trans_data = '{"data_type":"feedas",'\
                '"trans_info_list":[{"key":"refresh_state","value":"2"},'\
                '{"key":"refresh_count","value":"5"},'\
                '{"key":"ssp_protection_setting", "value_list":[{"key":"s1", "value":"11"}]},'\
                '{"key": "fenrun_1288", "value_list":['\
                    '{"key":"wi","value":"1288_wi"},'\
                    '{"key":"fn","value":"1288_fn"},'\
                    '{"key":"ctk","value":"1288_ctk"},'\
                    '{"key":"tu","value":"1288_tu"},'\
                    '{"key":"adclass", "value":"1288_adclass"},'\
                    '{"key":"tm","value":"1288_tm"},'\
                    '{"key":"acid","value":"1288_acid"},'\
                    '{"key":"sdk_v","value":"1288_sdkv"},'\
                    '{"key":"ssp","value":"1288_ssp"},'\
                    '{"key":"td","value":"1288_td"},'\
                    '{"key":"ch","value":"1288_ch"},'\
                    '{"key":"nttp","value":"1288_nttp"},'\
                    '{"key":"app_sid","value":"1288_appsid"}]},' \
                '{"key":"fc_mt_whitelist_new","value_list":[' \
                '{"key":"mt_id_1", "value":"3176"},' \
                '{"key":"mt_id_2", "value":"3176,16524"}]}]}'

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
        confdict = {
                    "DYNC_ssp_protection": "1",
                    "DYNC_bes_mingtou_adjust_ratio":"1",
                    }

        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", \
                6)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", \
                1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                 "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                 ".plugin_desc[plugin_name=set_status].alive",
                 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                ".plugin_desc[plugin_name=set_status].plugin_params.is_set_src_id_priority", \
                1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                ".plugin_desc[plugin_name=set_status].plugin_params.src_id_priority_list", \
                '1288')
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", \
                1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_adcpm_for_adx].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1]."\
                                        "stra_desc[name=price]."\
                                        "plugin_desc[plugin_name=bes_adjust_price]."\
                                        "alive", 1)
        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1": 1, "key_2": "1288_tu", "ad_lib_src": 65535, \
                                    "ad_cpm_ratio": 3.0, "adv_sort_ratio": 2.0, "adv_price_ratio": 2.1})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1": 2, "key_2": "1288_tu", "ad_lib_src": 65535, \
                                    "ad_cpm_ratio": 3.1, "adv_sort_ratio": 2.5, "adv_price_ratio": 2.4})
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1": 4, "key_2": "4", "ad_lib_src": 4, \
                                    "ad_cpm_ratio": 2.1, "adv_sort_ratio": 1.5, "adv_price_ratio": 1.4})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300,
                "title":"篮球", "mt_id": 3,
                "mt_json": "{'title':'篮球','brand':'弘成学历机构-哈里魔法科学-3-3-4',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2,
                "idea_id": 2, "bid": 300,
                "title":"篮球", "mt_id": 3,
                "mt_json": "{'title':'篮球','brand':'TapTap-嗳尚啵仔鱼-2-3-5',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300,
                "title":"篮球", "mt_id": 3,
                "mt_json": "{'title':'篮球','brand':'精时恒达-吉林禹王防水-2-2-7',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4,
                "idea_id": 7, "bid": 300,
                "title":"篮球", "mt_id": 3,
                "mt_json": "{'title':'篮球','brand':'天使口腔医院-欧蔓朵-3-3',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "set adcpm_type is [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    #def test_adcpm_type_4(self):
    #    """
    #    test adcpm_type=MAX_RATIO
    #    """

    #    general_trans_data = '{"data_type":"feedas",'\
    #            '"trans_info_list":[{"key":"refresh_state","value":"2"},'\
    #            '{"key":"refresh_count","value":"5"},'\
    #            '{"key":"ssp_protection_setting", "value_list":[{"key":"s1", "value":"11"}]},'\
    #            '{"key": "fenrun_1288", "value_list":['\
    #                '{"key":"wi","value":"1288_wi"},'\
    #                '{"key":"fn","value":"1288_fn"},'\
    #                '{"key":"ctk","value":"1288_ctk"},'\
    #                '{"key":"tu","value":"1288_tu"},'\
    #                '{"key":"adclass", "value":"1288_adclass"},'\
    #                '{"key":"tm","value":"1288_tm"},'\
    #                '{"key":"acid","value":"1288_acid"},'\
    #                '{"key":"sdk_v","value":"1288_sdkv"},'\
    #                '{"key":"ssp","value":"1288_ssp"},'\
    #                '{"key":"td","value":"1288_td"},'\
    #                '{"key":"ch","value":"1288_ch"},'\
    #                '{"key":"nttp","value":"1288_nttp"},'\
    #                '{"key":"app_sid","value":"1288_appsid"}]},' \
    #            '{"key":"fc_mt_whitelist_new","value_list":[' \
    #            '{"key":"mt_id_1", "value":"3176"},' \
    #            '{"key":"mt_id_2", "value":"3176,16524"}]}]}'

    #    confdict = {
    #        "src_num":1,
    #        "src_id_0":1288,
    #        "req_num_0":3,
    #        "passport":987654321,
    #        "refer":"https://xianzhao.refer",
    #        "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
    #        "general_trans_data":general_trans_data,
    #        "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
    #                "wnettype:2;ua:liuxianzhao_ua_11;" \
    #                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
    #                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
    #    }
    #    self.t.feedas.setConfsValue("imas_tester", **confdict)
    #    confdict = {
    #                "DYNC_ssp_protection": "1",
    #                "DYNC_protect_ad_cpm_by_maxcpm":"1",
    #                "DYNC_proctect_ad_cpm_by_mincpm":"1",
    #                "DYNC_proctect_ad_cpm_by_mincpm_fix": "1", 
    #                }

    #    self.t.feedas.setConfsValue("switches", **confdict)
    #    self.t.feedas.ModifyConfByCfmod("src_info", \
    #            "src_infos[src_id=1288].product_type", \
    #            "5")
    #    self.t.feedas.ModifyConfByCfmod("show_control_exp", \
    #            "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", \
    #            6)
    #    self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", \
    #            1288)
    #    self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
    #             "gid_conf[gid=1].stra_desc[name=data_prepare]" \
    #             ".plugin_desc[plugin_name=set_status].alive",
    #             1)
    #    self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
    #            "gid_conf[gid=1].stra_desc[name=data_prepare]" \
    #            ".plugin_desc[plugin_name=set_status].plugin_params.is_set_src_id_priority", \
    #            1)
    #    self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
    #            "gid_conf[gid=1].stra_desc[name=data_prepare]" \
    #            ".plugin_desc[plugin_name=set_status].plugin_params.src_id_priority_list", \
    #            '1288')
    #    self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
    #            "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
    #            ".plugin_desc[plugin_name=default_show_control].alive", \
    #            1)
    #    self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
    #            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_adcpm_for_adx].alive", 0)


    #    # set feedbs stub
    #    feedbsdata = FeedAsFeedProxyStubData()
    #    update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
    #            "idea_id": 1, "bid": 300,
    #            "title":"篮球", "mt_id": 3,
    #            "mt_json": "{'title':'篮球','brand':'弘成学历机构-哈里魔法科学-3-3-4',"
    #            "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
    #            {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2,
    #            "idea_id": 2, "bid": 300,
    #            "title":"篮球", "mt_id": 3,
    #            "mt_json": "{'title':'篮球','brand':'TapTap-嗳尚啵仔鱼-2-3-5',"
    #            "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
    #            {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
    #            "idea_id": 3, "bid": 300,
    #            "title":"篮球", "mt_id": 3,
    #            "mt_json": "{'title':'篮球','brand':'精时恒达-吉林禹王防水-2-2-7',"
    #            "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
    #            {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4,
    #            "idea_id": 7, "bid": 300,
    #            "title":"篮球", "mt_id": 3,
    #            "mt_json": "{'title':'篮球','brand':'天使口腔医院-欧蔓朵-3-3',"
    #            "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
    #            ]
    #    feedbsdata.setAd(len(update), update)
    #    self.t.feedproxystub.setFPData(feedbsdata)


    #    bes_media_max_cpm_dict = BesMediaMaxCpmDict();
    #    bes_media_max_cpm_dict.append(**{"appsid":"1288_appsid", "tu":"1288_tu", "max_adcpm":-1})
    #    self.t.feedas.setReloadFile(BesMediaMaxCpmDict, bes_media_max_cpm_dict)

    #    self.t.feedas.restart()
    #    self.t.tester.sendReq()


