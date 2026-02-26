#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhangweidong04
@copyright: Baidu Inc
@date: 2021.03.08
"""

from lib.feedasmodule.feedas_import import FeedAsCase, FeedAsXboxStubData
from lib.feedasmodule.feedas_import import FeedAsLSRedisStubData, AssertTrue, FeedAsFeedProxyStubData
from lib.feedasmodule.reloadfile.strategy_plugin_dict import BesCtrqCalibrateDict
import time


class TestBesCtrqCalibrate(FeedAsCase):
    """
    test bes ctrq calibrate
    """

    OWNER = "zhangweidong04"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

        
    def setUp(self):
        """common settings"""
        pass
       
    def test_enable_bes_mtj_profile(self):
        """enable_bes_mtj_profile"""
        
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
                    '{"key":"app_sid","value":"1288_appsid"}]}]}'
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
            "DYNC_feedbs_qvalue": "1",
            "DYNC_enable_bes_ctrq_calibrate": "1",
            "DYNC_enable_bes_mtj_profile_xbox": "1",
            "DYNC_add_user_xbox_center": "1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        mapperdata = FeedAsXboxStubData()
        xboxData = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "bes_mtj_title_term_7day_profile": "test:1xbox:1"
                }
        }
        xboxInfo = [xboxData]
        mapperdata.setBesMtjProfile_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)


        besctrq_calibrate_dict = BesCtrqCalibrateDict()
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 11, 'level': 4, 
                'tu': '1288_tu_id', 'is_bes_cache_adv': '0', 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 22, 'level': 4, 
                'tu': '0', 'is_bes_cache_adv': '0',
                'bucket_item': "[\t0.9\t1.0\t0.1\t0.2\t]"
                    })
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 33, 'level': 4, 
                'tu': '1288_tu_id', 'is_bes_cache_adv': '0',
                'bucket_item': "[\t0.0\t0.2\t0.1\t0.2\t0.2\t0.6\t0.2\t0.3\t0.6\t1.0\t0.3\t0.4\t]"
                    })
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 44, 'level': 4, 
                'tu': '1288_tu_id', 'is_bes_cache_adv': '0',
                'bucket_item': "[\t0.0\t0.2\t0.1\t0.2\t0.2\t0.6\t0.2\t0.3\t]"
                    })
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 555, 'level': 3, 
                'tu': '1288_tu_id', 'is_bes_cache_adv': '0',
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 0, 'level': 0, 
                'tu': '0', 'is_bes_cache_adv': '0',
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 6, 'level': 2, 
                'tu': '1288_tu_id', 'is_bes_cache_adv': '0',
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })       
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 7, 'level': 2, 
                'tu': '0', 'is_bes_cache_adv': '0',
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })  
        
        
        self.t.feedas.setReloadFile(BesCtrqCalibrateDict, besctrq_calibrate_dict)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[" + \
            "plugin_name=interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=prepare].plugin_desc[plugin_name=transfer_ratio]"
            ".plugin_params.transfer_ratio", 1)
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
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":1, "unit_id": 11, "idea_id": 1, "ad_lib_src": 1, "q_value":111, "plan_id": 111},
                  {"user_id":2, "unit_id": 22, "idea_id": 2, "ad_lib_src": 2, "q_value":222, "plan_id": 222},
                  {"user_id":3, "unit_id": 33, "idea_id": 3, "ad_lib_src": 3, "q_value":333, "plan_id": 333},
                  {"user_id":4, "unit_id": 44, "idea_id": 4, "ad_lib_src": 4, "q_value":444, "plan_id": 444},
                  {"user_id":5, "unit_id": 55, "idea_id": 5, "ad_lib_src": 5, "q_value":555, "plan_id": 555},
                  {"user_id":6, "unit_id": 66, "idea_id": 6, "ad_lib_src": 5, "q_value":666, "plan_id": 666},
                  {"user_id":7, "unit_id": 77, "idea_id": 7, "ad_lib_src": 5, "q_value":777, "plan_id": 777},
                  {"user_id":8, "unit_id": 88, "idea_id": 8, "ad_lib_src": 5, "q_value":888, "plan_id": 888}]  
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        results = [{"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.8, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.7, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},          
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.7, "pv": 1, "is_pv_conf": False}]},
                   {"instance_error_no": 0, "instance_results": [
                       {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.4, "pv": 1, "is_pv_conf": False}]}]   
        self.t.new_predictor_stub.setFeeddnnbesqData(results)
        

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "get_bes_mtj_title_term_7day_profile [test:1\u0001xbox:1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



    def test_bes_kentity_profile(self):
        """bes_kentity_profile"""
        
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
                    '{"key":"app_sid","value":"1288_appsid"}]}]}'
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
            "DYNC_feedbs_qvalue": "1",
            "DYNC_enable_bes_ctrq_calibrate": "1",
            "DYNC_enable_bes_mtj_profile_xbox": "1",
            "DYNC_enable_bes_k_entity_profile_log": "1",
            "DYNC_add_user_xbox_center": "1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        mapperdata = FeedAsXboxStubData()
        xboxData = {
                "status":"0",
                "result_status":"0",
                "result":{
                    "bes_k_entity": "1",
                    "bes_k_root_cate": "2",
                    "bes_k_leaf_cate": "3"
                }
        }
        xboxInfo = [xboxData]
        mapperdata.setBesMtjProfile_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)


        besctrq_calibrate_dict = BesCtrqCalibrateDict()
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 11, 'level': 4, 
                'tu': '1288_tu_id', 'is_bes_cache_adv': '0', 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 22, 'level': 4, 
                'tu': '0', 'is_bes_cache_adv': '0',
                'bucket_item': "[\t0.9\t1.0\t0.1\t0.2\t]"
                    })
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 33, 'level': 4, 
                'tu': '1288_tu_id', 'is_bes_cache_adv': '0',
                'bucket_item': "[\t0.0\t0.2\t0.1\t0.2\t0.2\t0.6\t0.2\t0.3\t0.6\t1.0\t0.3\t0.4\t]"
                    })
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 44, 'level': 4, 
                'tu': '1288_tu_id', 'is_bes_cache_adv': '0',
                'bucket_item': "[\t0.0\t0.2\t0.1\t0.2\t0.2\t0.6\t0.2\t0.3\t]"
                    })
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 555, 'level': 3, 
                'tu': '1288_tu_id', 'is_bes_cache_adv': '0',
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 0, 'level': 0, 
                'tu': '0', 'is_bes_cache_adv': '0',
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 6, 'level': 2, 
                'tu': '1288_tu_id', 'is_bes_cache_adv': '0',
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })       
        besctrq_calibrate_dict.append(**{"cmatch": 700, "key": 7, 'level': 2, 
                'tu': '0', 'is_bes_cache_adv': '0',
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })  
        
        
        self.t.feedas.setReloadFile(BesCtrqCalibrateDict, besctrq_calibrate_dict)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[" + \
            "plugin_name=interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=prepare].plugin_desc[plugin_name=transfer_ratio]"
            ".plugin_params.transfer_ratio", 1)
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
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":1, "unit_id": 11, "idea_id": 1, "ad_lib_src": 1, "q_value":111, "plan_id": 111},
                {"user_id":2, "unit_id": 22, "idea_id": 2, "ad_lib_src": 2, "q_value":222, "plan_id": 222},
                {"user_id":3, "unit_id": 33, "idea_id": 3, "ad_lib_src": 3, "q_value":333, "plan_id": 333},
                {"user_id":4, "unit_id": 44, "idea_id": 4, "ad_lib_src": 4, "q_value":444, "plan_id": 444},
                {"user_id":5, "unit_id": 55, "idea_id": 5, "ad_lib_src": 5, "q_value":555, "plan_id": 555},
                {"user_id":6, "unit_id": 66, "idea_id": 6, "ad_lib_src": 5, "q_value":666, "plan_id": 666},
                {"user_id":7, "unit_id": 77, "idea_id": 7, "ad_lib_src": 5, "q_value":777, "plan_id": 777},
                {"user_id":8, "unit_id": 88, "idea_id": 8, "ad_lib_src": 5, "q_value":888, "plan_id": 888}]  
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        results = [{"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.8, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.7, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},          
                {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.7, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results": [
                    {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.4, "pv": 1, "is_pv_conf": False}]}]   
        self.t.new_predictor_stub.setFeeddnnbesqData(results)
        

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "bes_k_entity_profile set asplog: [1||2||3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "succ parse, bes_k_entity:[1],bes_k_root_cate:[2], bes_k_leaf_cate:[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
