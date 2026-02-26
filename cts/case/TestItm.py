#! /usr/bin/env python:
# -*- coding: gbk -*-

"""
@author: youtao
@copyright: Baidu Inc
@date: 2019.04.24
"""
from lib.feedasmodule.feedas_import import *
import time

class TestItmCase(FeedAsCase):
    """ bes req itm test """

    OWNER = "youtao"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"},' \
                '{"key":"raw_sid","value":"20180730_test"},' \
                '{"key":"bes_pic_height","value":"200"},' \
                '{"key":"bes_pic_width","value":"300"},' \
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
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"itm","value":"1288_itm"} ]},' \
                '{\"key\":\"fc_mt_whitelist\", \"value_list\":[' \
                    '{\"key\":\"mt_whitelist_id_1\", \"value\":\"3176\"},' \
                    '{\"key\":\"mt_whitelist_id_2\", \"value\":\"3177\"},' \
                    '{\"key\":\"mt_whitelist_id_3\", \"value\":\"789\"}]},' \
                '{"key":"fc_mt_whitelist_new","value_list":[' \
                    '{"key":"mt_id_1", "value":"3176"},' \
                    '{"key":"mt_id_2", "value":"3176,16524"}]}' \
                    ' ]}'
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

    def testUseItmAndAddToKField(self):
        """test itm (from afd) and set it to k_field"""

        confdict = {
                    "DYNC_calc_ad_cpm": "1",
                    "DYNC_bes_req_pic_size": "1",
                    "DYNC_use_itm_from_req":"1",
                    "DYNC_component_mt":"1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":1, "ctrq":35000}) #weight 0.4
        idea_ctrq_dict.append(**{"idea_id":2, "ctrq":30000}) #weight 0.3+0.4+0.4
        idea_ctrq_dict.append(**{"idea_id":3, "ctrq":25000}) #weight 0.2+0.4+0.3
        idea_ctrq_dict.append(**{"idea_id":4, "ctrq":20000}) #weight 0.1+0.4+0.2
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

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
                "idea_id": 4, "bid": 300,
                "title":"篮球", "mt_id": 3,
                "mt_json": "{'title':'篮球','brand':'天使口腔医院-欧蔓朵-3-3',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "src_id[1288] [valid=1,wi=1288_wi,fn=1288_fn,ctk=1288_ctk,tu=1288_tu," \
                  "adclass=1288_adclass,tm=1288_tm,acid=1288_acid,sdk_v=1288_sdkv," \
                  "ssp=1288_ssp,td=1288_td,ch=1288_ch,nttp=1288_nttp,app_sid=1288_appsid," \
                  "itm=1288_itm]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv\[1\]'s k_field: .*itm=1288_itm.*"
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
