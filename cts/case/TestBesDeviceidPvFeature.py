#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wangwenjing05
@copyright: Baidu Inc
@date: 2021.09.13
"""
from lib.feedasmodule.feedas_import import *
import time


class TestBesMediaSceneGroupCase(FeedAsCase):
    """
    get bes media scene group
    """

    OWNER = "wangwenjing05"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    #ignorelist = ['testBesDeviceidPvGroup_RedisCluster', 'testBesDeviceidPvGroup_RedisClusterPost']
    ignorelist = []
    day_of_year = time.strftime("%Y-%m-%d", time.localtime())

        
    def setUp(self):
        """common settings"""
        redisdata = FeedAsRedisStubData(self.mp.m.env_num)
        self.day_of_year = time.strftime("%Y-%m-%d", time.localtime())
        pv_key = "idfa_test_123" + "_" + str(self.day_of_year)
        print pv_key
        redisdata.setIncrData(pv_key)

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"device_id","value":"idfa_test_123"},' \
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
            "DYNC_enable_redis_cluster": "1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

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
       
    def testBesDeviceidPvGroup_RedisCluster(self):
        """ testBesMediaSceneGroup """
        confdict = {
            "DYNC_add_adx_trans":"1",
            "DYNC_adx_blacklist_info":"1",
            "DYNC_enable_bes_deviceid_pv_group":"1"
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

        exp_str = "success execute cal_bes_pv_group in redis_cluster_process_module: "\
                "redis_pv_key[idfa_test_123_{}]".format(self.day_of_year)
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "redis_cluster_process_module bes_deviceid_pv:[2], "\
                "bes_deviceid_pv_group10:[0], bes_deviceid_pv_group100:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_data_src:bes"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_deviceid_pv:2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_deviceid_pv_group10:0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_deviceid_pv_group100:0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        

    def testBesDeviceidPvGroup_RedisClusterPost(self):
        """ testBesMediaSceneGroup """
        confdict = {
            "DYNC_add_adx_trans":"1",
            "DYNC_adx_blacklist_info":"1",
            "DYNC_enable_bes_deviceid_pv_group":"1",
            "DYNC_enable_redis_cluster":"0",
            "DYNC_enable_redis_cluster_async": "1",
            "DYNC_enable_bes_ctrq_split_tower_tag": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[10].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[10].module[-1].identifier", "RedisClusterPostProcessModule")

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

        exp_str = "redis_cluster_post_process_module bes_deviceid_pv:[2], "\
                "bes_deviceid_pv_group10:[0], bes_deviceid_pv_group100:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_data_src:bes"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_deviceid_pv:2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_deviceid_pv_group10:0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_deviceid_pv_group100:0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get bes_ctrq_split_tower_tag:700"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testBesRealtimeProfileFeature(self):
        """ testBesRealtimeProfileFeature """

        confdict = {
            "DYNC_add_adx_trans":"1",
            "DYNC_adx_blacklist_info":"1",
            "DYNC_enable_bes_deviceid_pv_group":"1",
            "DYNC_enable_intentservice":"1",
            "DYNC_intentservice_entity":"1",
            "DYNC_enable_get_bes_realtime_expand_info_features":"1",
            "DYNC_enable_add_bes_realtime_total_info_expand_to_asp_log":"1",
            "DYNC_enable_uc2intentserivce": "1",
            "DYNC_enable_freq_sess_intentserivce": "1",
            "DYNC_enable_show_sess_intentserivce":"1",
            "DYNC_enable_agg_sess_intentserivce":"1",
            "DYNC_enable_entity_intentserivce":"1",
            "DYNC_enable_bes_tag_intentserivce":"1",
            "DYNC_jump_usercenter":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params",
            "usercenter_srcids", "1092,1244,1253,1262,1263,1306,1288")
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

        intentservice_stubdata = FeedAsIntentServiceStubData()
        intentservice_data = {"behavior_response": {"ad_expose_list": [
                    {"cmatch": 672, "advs": [
                        {"ideaid": 9111, "unitid": 111, "is_click": True, "tu": "089",
                            "mt_id": [12, 224], "is_expose": True, "userid": 23444, "app_sid":"fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 9222, "unitid": 222, "is_click": False, "tu": "089",
                            "mt_id": [12, 223], "is_expose": True, "userid": 23444, "app_sid": "fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 9223, "unitid": 333, "is_click": False, "tu": "090", # tu over max_num
                            "mt_id": [12, 223], "is_expose": True, "userid": 2323344, "app_sid": "fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 9224, "unitid": 444, "is_click": False, "tu": "090",
                            "mt_id": [12, 223], "is_expose": True, "userid": 2323344, "app_sid": "fc9d1511",#userid not satisfiy eshownum
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 9225, "unitid": 444, "is_click": False, "tu": "090",
                            "mt_id": [12, 224], "is_expose": True, "userid": 23444, "app_sid": "fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 9226, "unitid": 444, "is_click": False, "tu": "090",
                            "mt_id": [12, 225], "is_expose": True, "userid": 23444, "app_sid": "fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 9227, "unitid": 444, "is_click": False, "tu": "088",
                            "mt_id": [12, 226], "is_expose": True, "userid": 23444, "app_sid": "fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832}
                    ], "pvs": []},
                    {"cmatch": 713, "advs": [
                        {"ideaid": 8111, "unitid": 111, "is_click": False, "tu": "090",
                            "mt_id": [12, 223], "is_expose": True, "userid": 33444, "app_sid": "fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 8222, "unitid": 222, "is_click": False, "tu": "088",
                            "mt_id": [12, 223], "is_expose": True, "userid": 33222, "app_sid": "fc9d1511",
                            "title_sign": 695529027662538572, "brand_sign": 140446667327832},
                        {"ideaid": 8223, "unitid": 333, "is_click": True, "tu": "088",
                            "mt_id": [12, 224], "is_expose": True, "userid": 23444, "app_sid": "fc9d1511",
                            "title_sign": 521209556008416130, "brand_sign": 140446667327832},#title over max_length
                        {"ideaid": 8225, "unitid": 444, "is_click": False, "tu": "088",
                            "mt_id": [12, 223], "is_expose": True, "userid": 23444, "app_sid": "fc9d1511",
                            "title_sign": 521209556008416130, "brand_sign": 140446667327832},
                    ], "pvs": []},
                    {"cmatch": 546, "advs": [
                        {"ideaid": 9333, "unitid": 333, "is_click": True,
                            "is_eplay": True, "play_time": 10, "video_time": 30}
                    ], "pvs": []},
                    {"cmatch": 669, "advs": [
                        {"ideaid": 9444, "unitid": 444, "is_click": True,
                            "is_eplay": False, "play_time": 0, "video_time": 30,
                            "is_expose": True},
                        {"ideaid": 9555, "unitid": 555, "is_click": False,
                            "is_eplay": True, "play_time": 10, "video_time": 0,
                            "is_expose": True},
                        {"ideaid": 9555, "unitid": 555, "is_click": True,
                            "is_eplay": True, "play_time": 1, "video_time": 10,
                            "is_expose": True}
                    ], "pvs": []}]},
                    "intent_response": {"intent_vec_list": [
                        {"src_value_int": 9111, "vector": [1.0, 1.0, 1.0, 1.0, 1.0, 1.0]},
                        {"src_value_int": 9223, "vector": [2.0, 2.0, 2.0, 2.0, 2.0, 2.0]},
                        {"src_value_int": 9225, "vector": [3.0, 3.0, 3.0, 3.0, 3.0, 3.0]},
                    ]}}
        intentservice_stubdata.setData(intentservice_data)
        self.t.intentservice_stub.setIntentServiceData(intentservice_stubdata)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "fea-extract bes_realtime_expand_info_cmatch[672:7:1,713:4:1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fea-extract bes_realtime_expand_info_tu[088:4:1,089:2:1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fea-extract bes_realtime_expand_info_appsid[fc9d1511:11:2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fea-extract bes_realtime_expand_info_ideaid[8223:1:1,9111:1:1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "fea-extract bes_realtime_expand_info_userid[23444:7:2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


