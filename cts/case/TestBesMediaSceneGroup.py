#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhangweidong04
@copyright: Baidu Inc
@date: 2020.12.2
"""
from lib.feedasmodule.feedas_import import *
import time


class TestBesMediaSceneGroupCase(FeedAsCase):
    """
    get bes media scene group
    """

    OWNER = "zhangweidong04"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

        
    def setUp(self):
        """common settings"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu_id"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"app_sid","value":"1288_appsid"},' \
                    '{"key":"","value":"1288_appsid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "bes_level":4,
            "req_num_0":4,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
            "DYNC_notice_add_tu_appsid_fix": "1",
            "DYNC_asp_bes_level":1,
            "DYNC_adjust_ratio_mingtou_dangxuan":"0",
            "DYNC_bes_mingtou_adjust_ratio":"1",
            "DYNC_enable_bes_ctrq_adjust":"1",
            "DYNC_feedproxy_switch": "1",
            "DYNC_stra_arch_merge_dnnbesq": "1",
            }
        self.t.feedas.setConfsValue("switches", **confdict)

        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[" + \
            "plugin_name=interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("bes_level_strategy", 
            "bes_level_stra_desc[strategy_tag=2].ignore_downstream_params.ignore_feeddnnbesq", 0)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feeddnnbesq].enabled", 1)

        self.t.feedas.restart()
       
    def testBesMediaSceneGroup(self):
        """ testBesMediaSceneGroup """
        confdict = {
            "DYNC_add_adx_trans":"1",
            "DYNC_adx_blacklist_info":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        confdict = {
            "adx_req_trans":"{\"id\":\"123\",\"adslot\":[ \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":11, \"sceneGroup\":1111}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":22, \"sceneGroup\":2222}}}, \
                    {\"adinfo\":{\"context\":{\"mediumGroup\":33, \"sceneGroup\":3333}}} \
            ]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":1, "unit_id": 11, "idea_id": 1, "ad_lib_src": 1},
                  {"user_id":2, "unit_id": 22, "idea_id": 2, "ad_lib_src": 2},
                  {"user_id":3, "unit_id": 33, "idea_id": 3, "ad_lib_src": 3}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.222, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.233, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.244, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setFeeddnnbesqData(results)

        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "bes media group is [11]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes scene group is [1111]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "init feeddnnbesq advlist in monitor_record_q_advlist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
