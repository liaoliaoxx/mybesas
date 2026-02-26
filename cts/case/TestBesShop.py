#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhaoyang29
@copyright: Baidu Inc
@date: 2022-11-17
"""
from lib.feedasmodule.feedas_import import *

class TestBesShop(FeedAsCase):
    """
    test redis
    """
    OWNER = "zhaoyang29"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ common conf """
        pass
    
    def testBesShop(self):
        """ test bes shop"""
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"device_id", "value":"idfa_test_123" },'\
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fc_mt_whitelist_new","value_list":['\
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177"}]},' \
                                                 '{"key":"fenrun_1251","value_list":[' \
                                                     '{"key":"wi","value":"1251_wi"},' \
                                                     '{"key":"fn","value":"1251_fn"},' \
                                                     '{"key":"ctk","value":"1251_ctk"},' \
                                                     '{"key":"tu","value":"6522271"},' \
                                                     '{"key":"tm","value":"1251_tm"},' \
                                                     '{"key":"acid","value":"1251_acid"},' \
                                                     '{"key":"sdk_v","value":"1251_sdkv"},' \
                                                     '{"key":"ssp","value":"1251_ssp"},' \
                                                     '{"key":"td","value":"1251_td"},' \
                                                     '{"key":"ch","value":"1251_ch"},' \
                                                     '{"key":"nttp","value":"1251_nttp"},' \
                                                     '{"key":"app_sid","value":"d6396a13"}]}'\
                                                 ']}'
        confdict = {
                "DYNC_add_tu_rta_whitelist": 1,
                "DYNC_component_mt": 1,
                "DYNC_add_bes_cache": 1,
                "DYNC_fix_qimao_cache": 1,
                "DYNC_enable_redis": 1,
                "DYNC_notice_add_tu_appsid_fix": 1,
                "DYNC_add_litesearch_redis_module": 1,
                "DYNC_asp_bes_level":"1",
                "DYNC_adjust_ratio_mingtou_dangxuan":"0",
                "DYNC_bes_mingtou_adjust_ratio":"1",
                "DYNC_enable_bes_ctrq_adjust":"1",
                "DYNC_enable_feedbesroihq": "1",
                "DYNC_feedproxy_switch": "1",
                "DYNC_enable_feeddnnbesq": "1",
                "DYNC_stra_arch_merge_dnnbesq": "1",
                "DYNC_add_q_name_set":"1",
                "DYNC_add_new_intent":"1",
                "DYNC_enable_getui_add_active_from_intent":"1",
                "DYNC_enable_intentservice":"1",
                "DYNC_add_bes_cache_by_tu": 1,
                "DYNC_enable_cache_multi_product": 0,
                "DYNC_cache_tu_assemble": 1,
                "DYNC_enable_bes_mget_redis": 1,
                "DYNC_async_bes_cache_write_redis": 1,
                "DYNC_pre_generate_redis_key": 1,
                "DYNC_enable_bes_mget_redis_new": 1,
                "DYNC_enable_besctrq_cache_stat": 1,
                "DYNC_enable_bes_ctrq_cache_aware": 1,
                "DYNC_enable_bes_shop_xbox": 1
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "bes_level":6,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                    wosid:1; wbwsver:IE_explorer; wosver:windows; \
                    wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1251].product_type", "5")
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=0].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            ("gid_conf[gid=1].stra_desc[name=data_prepare]."
             "plugin_desc[plugin_name=set_status_before_predictor].alive"), 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_q_info_from_cache].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=process_xbox_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=feedbesroihq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_extract_url_apk_videoid_from_json", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_add_ad_app_id_to_asp_log", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_shop_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_dev_entity_shop_log", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_wangzhuan_feature", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "1")
        getui_apkname_appid_dict = GetuiApknameAppidDict()
        getui_apkname_appid_dict.append(**{"apkname":"com.artfactory.vsmode", "appid":74520101010})
        getui_apkname_appid_dict.append(**{"apkname":"ss.pomelo.com", "appid":74520666666})
        self.t.feedas.setReloadFile(GetuiApknameAppidDict, getui_apkname_appid_dict)

        mapperdata = FeedAsXboxStubData()
        bes_shop_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "bes_shop_bundle_id": "com.artfactory.vsmode", "bes_shop_market_id": "9", \
                        "bes_shop_app_name": "对战方块", "bes_shop_app_base_category": "休闲益智", \
                        "bes_shop_app_download_num": "0", "bes_shop_app_comment_score": "0", \
                        "bes_shop_app_comment_count": "0", "bes_shop_app_dev_name": "-", \
                        "bes_shop_app_size": "0", "bes_shop_is_sale": "0"
                }
            },
        ]
        mapperdata.setBesShopXbox_MapperData(len(bes_shop_xbox_data), bes_shop_xbox_data)
        self.t.xboxstub.setMapper(mapperdata)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            {"idea_id":111, "unit_id":111, "plan_id":11, "user_id":1, "bid":1000, \
            "title":"baichuan title", "desc":"baichuan ads desc",
            "target_url":"https://www.baidu.com",
            "show_url":"www.baidu.com",
            "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
            "mt_json": "{'title':'test_title', \
                    'brand':'jindong','desc':'test_desc', \
                    'videoid':'66666',\
                    'apk_name':'ss.baidu.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'zhitou_url':'market://details?id=com.baidu', \
                    'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}
            ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        redisStubData = FeedAsLSRedisStubData(self.mp.m.env_num)

        results = [{"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.011, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.012, "pv": 1, "is_pv_conf": False}]},
                    {"instance_error_no": 0, "instance_results":
                    [{"q_error_no": 0, "q_name": "feedbesroihq", "q": 0.013, "pv": 1, "is_pv_conf": False}]},
                   ]
        self.t.new_predictor_stub.setFeedBesRoiHqData(results)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str =  "bes_shop_bundle_id result[com.artfactory.vsmode]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str =  "[get_bes_shop_bundle_id] bes_shop_bundle_id:[com.artfactory.vsmode]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str =  "[get_bes_shop_market_id] bes_shop_market_id:[9]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str =  "[get_bes_shop_app_name] bes_shop_app_name:[对战方块]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str =  "[get_bes_shop_app_base_category] bes_shop_app_base_category:[休闲益智]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str =  "[get_bes_shop_app_download_num] bes_shop_app_download_num:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str =  "[get_bes_shop_app_comment_score] bes_shop_app_comment_score:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str =  "[get_bes_shop_app_comment_count] bes_shop_app_comment_count:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str =  "[get_bes_shop_app_dev_name] bes_shop_app_dev_name:[-]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str =  "[get_bes_shop_app_size] bes_shop_app_size:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str =  "[get_bes_shop_is_sale] bes_shop_is_sale:[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "[pack_ad_res_field] adv[111] set bes_shop_feautre[com.artfactory.vsmode||9||对战方块||休闲益智||"\
                    "0||0||0||-||0||0||1]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
