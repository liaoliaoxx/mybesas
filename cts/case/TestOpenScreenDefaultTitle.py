# -*- coding: gbk -*-
"""
@author: gaoyinglei
@copyright: Baidu Inc
@date: 2022.12.22
"""
from lib.feedasmodule.feedas_import import *
import time

class TestOpenScreenDefaultTitle(FeedAsCase):
    """
     test open screen default title
    """
    OWNER = "gaoyinglei"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("style_plugin",
            "style_stage_desc[stage_name=adv_mt_json_process]."
            "style_strategy_desc[strategy_name=title_process]."
            "style_plugin_desc[plugin_name=open_screen_default_title]."
            "alive", 1)

        confdict = {
            "DYNC_style_plugin_manager_upgrade":"1",
            "DYNC_prog_super_framework": "1",
            "DYNC_fix_style_prog_check": "1"
        }

        self.t.feedas.setConfsValue("switches", **confdict)

    def test_open_screen_default_title(self):
        """test full width title"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"ce5c15da"}]} ]}'

        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].src_params.need_full_width_title", \
                "1")
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", \
                6)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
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

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300,
                "title":"DFT,", "mt_id": 16540, "ori_mt_id": 16540,
                "mt_json": "{'title':'a篮球,','brand':'弘成学历机构-哈里魔法科学-3-3-4',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2,
                "idea_id": 2, "bid": 300,
                "title":"aaaaa", "mt_id": 16542, "ori_mt_id": 16542,
                "mt_json": "{'title':'篮球','brand':'TapTap-嗳尚啵仔鱼-2-3-5',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 300,
                "title":"篮球", "mt_id": 3,
                "mt_json": "{'title':'篮球a!','brand':'精时恒达-吉林禹王防水-2-2-7',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}",
                "general_trans_info":{"compose_id":123, "title_element_id":456, "media_element_id":789,
                    "program_strategy":111, "is_prog_adv":True}}
                ]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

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

        # 自定义进入函数，修改title，程序化不进入函数
        self.t.feedas.ModifyConfByCfmod("style_plugin",
            "style_stage_desc[stage_name=adv_mt_json_process]."
            "style_strategy_desc[strategy_name=title_process]."
            "style_plugin_desc[plugin_name=open_screen_default_title]."
            "program_idea_level", 2)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "ideaid[1] title[精选推荐] json_title[精选推荐]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "ideaid[2] title[精选推荐] json_title[精选推荐]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "StylePluginManager plugin[open_screen_default_title] not allow program_idea[3]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        # 自定义不进入函数，程序化进入函数
        self.t.feedas.ModifyConfByCfmod("style_plugin",
            "style_stage_desc[stage_name=adv_mt_json_process]."
            "style_strategy_desc[strategy_name=title_process]."
            "style_plugin_desc[plugin_name=open_screen_default_title]."
            "program_idea_level", 1)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "StylePluginManager plugin[open_screen_default_title] not allow not_program_idea[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "StylePluginManager idea[3] run plugin[open_screen_default_title]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
