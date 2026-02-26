#!/usr/bin/env python
# -*- coding:gbk -*-
"""
@author: xiaenyong
@copyright:Baidu Inc
@date: 2022.12.27
"""
from lib.feedasmodule.feedas_import import *

class TestEshoptTongtouLogPrint(FeedAsCase):
    """test eshop_type tongtou log print"""
    OWNER = "xiaenyong"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ set up env """
        confdict = {
                    "DYNC_calc_ad_cpm": "1",
                    "DYNC_ignore_provider":"1",
                    "DYNC_component_mt": "1",
                    "DYNC_add_eshop_type": "1",
                    "DYNC_add_ecom_store_type_to_k_field": "1",
                    "DYNC_nad_enable_eshoptype": "1",
                    "DYNC_enable_duxiaodian_order_optimize": "1",
                    "DYNC_enable_liveroom_sep_set": "1",
                    "DYNC_enable_unified_feedroiq_liveroom": "1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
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

    def testEshopTongtouLogPrint(self):
        """test eshop_type tongtou log print"""
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                             '{"key":"refresh_count","value":"5"},' \
                             '{"key":"min_cpm", "value":"0.003"},' \
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"adclass","value":"1288_adclass"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177,3177"}]}]}'

        confdict = {"src_num":1,
                    "src_id_0":1288,
                    "req_num_0":3,
                    "passport":987654321,
                    "refer":"https://xianzhao.refer",
                    "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                    "general_trans_data":general_trans_data,
                    "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                                "wnettype:2;ua:hewu_ua_11;" \
                                "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                                "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
            "DYNC_eshop_tongtou_log_print": "1",
            "DYNC_live_ads_use_passid": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "unified_feedroiq_livevideo_transtype_list", "89")
        self.t.feedas.ModifyConfByCfmod("global_params", "unified_feedroiq_livevideo_srcids", "1092,1306,1244,1288")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]"
                ".plugin_desc[plugin_name=process_xbox_before_predictor]"
                ".alive", 1) 

        # set bsstub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, "bid": 300,
                   "title": "i am title_1", "desc": "baichuan ads desc", "ad_type": 187,
                   "target_url": "https://www.baidu.com",
                   "show_url": "www.baidu.com", "trans_type":90, "bid_type":3,
                   "mt_id": 2, "mt_json": "{'brand':'珍爱网','desc':'abc',\
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914',\
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}",
                   "general_trans_info":{"has_league": 1, "app_info": "test_app_info", "eshop_type": "1", \
                   "etrade": 3, "product_ids": "2708566241"}
                   },
                   {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id": 2, "bid": 300,
                   "title": "i am title_2", "desc":"baichuan ads desc", "ad_type": 187,
                   "target_url":"https://www.baidu.com",
                   "show_url":"www.baidu.com", "trans_type":89, "bid_type":3,
                   "mt_id": 2, "mt_json": "{'brand':'珍爱网','desc':'abc',\
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914',\
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}",
                   "general_trans_info":{"has_league": 1, "eshop_type": "1", "passid": 12345, "etrade": 3}
                   }]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        AssertFalse(self.t.checker.checkFatal())

        exp_str = "adv unit[1] got etrade[3] from bs"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv unit[2] got passid[12345] from bs."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[pack_ad_res_field] adv unitid[1] set etrade[3]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[pack_feedas_adv_ext_pb] ad_extra_info_pb set etrade[3], adv[1]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[build_rcv_url_k] kfield add asr[3] esr[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[build_rcv_url_k] kfield add esp[2708566241]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[general_add_k_field] general add k_field[aid]=[12345]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
       
