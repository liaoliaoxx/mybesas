# -*- coding: gbk -*-
"""
@author: liupeisen
@copyright: Baidu Inc
@date: 2019.11.10
"""

from lib.feedasmodule.feedas_import import *
import time
class TestBesAdcpmLog(FeedAsCase):
    """
    test ori_adcpm in asp && adcpm_ratio in as notice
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_is_set_bes_ori_ad_cpm_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_is_set_ad_cpm_ratio_notice", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adjust_ad_cpm_cmatch_user_id", "1")
    def test_adcpm_type_1(self):
        """
        test adcpm_ratio in notice log && ori_adcpm in asp
         for src_id: 1288 (when DYNC_is_set_bes_ori_ad_cpm_asp is on) """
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
        exp_str = "im_ad_print:set_bes_ori_ad_cpm[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'adcpm_ratio=0.50,0.20,1.00'
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
