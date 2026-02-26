#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: gaoyinglei
@copyright: Baidu Inc
@date: 2023-07-31
"""
from lib.feedasmodule.feedas_import import *

class TestBesAigcTitle(FeedAsCase):
    """
    test redis
    """
    OWNER = "gaoyinglei"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """ common conf """
        pass
    
    def testBesAigcTitle(self):
        """ testBesAigcTitle """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"device_id", "value":"idfa_test_123" },'\
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"bes_arti_category", "value":"1111,2222,3333"},' \
                                                 '{"key":"fc_mt_whitelist_new","value_list":['\
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"16525"}]},' \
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
                "DYNC_add_user_xbox_center": 1,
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
                "DYNC_prog_super_framework": 1,
                "DYNC_bes_page_attention": 1,
                "DYNC_enable_aigc_title": 1,
                "DYNC_aigc_title_replace_for_model": 1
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
                "gid_conf[gid=1].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=process_xbox_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_srcids", '1251')
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", '0')
        self.t.feedas.ModifyConfByCfmod("style_plugin",
            "style_stage_desc[stage_name=adv_mt_json_process]."
            "style_strategy_desc[strategy_name=title_process]."
            "style_plugin_desc[plugin_name=aigc_title_replace]."
            "alive", 1)

        mapperdata = FeedAsXboxStubData()
        bes_aigc_title_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "title_list": 
                        [
                            "第一个title", 
                            "第二个title"
                        ]
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "title_list": 
                        [
                            "第三个title", 
                            "第四个title"
                        ]
                }
            }
        ]
        mapperdata.setBesAigcTitle_MapperData(len(bes_aigc_title_data), bes_aigc_title_data)
        self.t.xboxstub.setMapper(mapperdata)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            {"idea_id":111, "unit_id":111, "plan_id":11, "user_id":1, "com_idea_id":0, "bid":1000, \
            "mt_id":16518, "title":"baichuan title", "desc":"baichuan ads desc",
            "target_url":"https://www.baidu.com",
            "show_url":"www.baidu.com",
            "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
            "mt_json": "{'title':'test_title', \
                    'brand':'jindong','desc':'test_desc', \
                    'videoid':'66666',\
                    'apk_name':'ss.baidu.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"},
            {"idea_id":222, "unit_id":222, "plan_id":22, "user_id":2, "com_idea_id":333, "bid":1000, \
            "mt_id":16525, "subject":"222", "title":"baichuan title", "desc":"baichuan ads desc",
            "target_url":"https://www.baidu.com",
            "show_url":"www.baidu.com",
            "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
            "mt_json": "{'title':'test_title', \
                    'brand':'jindong','desc':'test_desc', \
                    'videoid':'66666',\
                    'apk_name':'ss.baidu.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}",
            "general_trans_info":{"compose_id":123, "title_element_id":456, "media_element_id":789,
                    "program_strategy":111, "is_prog_adv":True}}
            ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str =  "category[1111] style[3333] score[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "category[2222] style[4444] score[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "select aigc_style[3333]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "AigcTitleParllelRequest add xbox key[333_3333] succ"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "adv[111] aigc_title[第一个title]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "adv[333] aigc_title[第三个title]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "adv[333] aigc_title[第三个title]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str =  "ideaid[111] title[第一个title] json_title[第一个title]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        confdict = {
            "DYNC_aigc_title_style_sort": 1
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str =  "select aigc_style[4444]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesAigcProductTitle(self):
        """ testBesAigcProductTitle """
        self.t.feedas.setGflag("bda_test")
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"device_id", "value":"idfa_test_123" },'\
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"bes_arti_category", "value":"1111,2222,3333"},' \
                                                 '{"key":"fc_mt_whitelist_new","value_list":['\
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"16525"}]},' \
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
                                                     '{"key":"app_sid","value":"appsid_123"}]}'\
                                                 ']}'
        confdict = {
                "DYNC_add_tu_rta_whitelist": 1,
                "DYNC_add_user_xbox_center": 1,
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
                "DYNC_prog_super_framework": 1,
                "DYNC_bes_page_attention": 1,
                "DYNC_enable_duxiaodian_order_optimize":1,
                "move_plugin_to_data_prepare_parallel": 1,
                "DYNC_enable_aigc_product_title": 1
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
                "gid_conf[gid=1].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=process_xbox_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_srcids", '1251')
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", '0')
        self.t.feedas.ModifyConfByCfmod("style_plugin",
            "style_stage_desc[stage_name=adv_mt_json_process]."
            "style_strategy_desc[strategy_name=title_process]."
            "style_plugin_desc[plugin_name=aigc_product_title_replace]."
            "alive", 1)

        mapperdata = FeedAsXboxStubData()
        bes_aigc_title_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "title_list": 
                        [
                            "第一个title", 
                            "第二个title"
                        ]
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "title_list": 
                        [
                            "第三个title", 
                            "第四个title"
                        ]
                }
            }
        ]
        mapperdata.setBesAigcTitle_MapperData(len(bes_aigc_title_data), bes_aigc_title_data)
        self.t.xboxstub.setMapper(mapperdata)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
            {"idea_id":111, "unit_id":111, "plan_id":11, "user_id":1, "com_idea_id":0, "bid":1000, \
            "mt_id":16518, "title":"baichuan title", "desc":"baichuan ads desc",
            "target_url":"https://www.baidu.com",
            "show_url":"www.baidu.com",
            "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
            "mt_json": "{'title':'test_title', \
                    'brand':'jindong','desc':'test_desc', \
                    'videoid':'66666',\
                    'apk_name':'ss.baidu.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}",
            "general_trans_info":{"product_ids":"111", "compose_id":123, "title_element_id":456, "media_element_id":789,
                    "program_strategy":111, "is_prog_adv":True}},
            {"idea_id":222, "unit_id":222, "plan_id":22, "user_id":2, "com_idea_id":333, "bid":1000, \
            "mt_id":16525, "subject":"222", "title":"baichuan title", "desc":"baichuan ads desc",
            "target_url":"https://www.baidu.com",
            "show_url":"www.baidu.com",
            "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":100, 'trans_type': 4,
            "mt_json": "{'title':'test_title', \
                    'brand':'jindong','desc':'test_desc', \
                    'videoid':'66666',\
                    'apk_name':'ss.baidu.com', \
                    'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                    'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                    {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}",
            "general_trans_info":{"product_ids":"222", "compose_id":123, "title_element_id":456, "media_element_id":789,
                    "program_strategy":111, "is_prog_adv":True}}
            ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ratio_dict = AigcProductTitleDict()
        ratio_dict.append(**{"product_id":"111", "com_idea_id":0,
                          "aigc_title_weight":"[\t\"title_111_1\"\t0.79\t\"title_111_2\"\t0.21\t]"})
        ratio_dict.append(**{"product_id":"222", "com_idea_id":0,
                          "aigc_title_weight":"[\t\"title_222_1\"\t0.81\t\"title_222_2\"\t0.19\t]"})
        self.t.feedas.setReloadFile(AigcProductTitleDict, ratio_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = ["aigc_pro_tit_2 function read_agic_product_title running, aigc_srcids[1251,1293]" \
            " aigc_black_appsids[d591da7c,d09479c2,c757fe0a,d6396a13,c887a676,d6481129]",
            "aigc_pro_tit_2 query aigc_product_title_dict with dxd_product_id[111] com_idea_id[111] as key",
            "aigc_pro_tit_2 get title[\"title_111_1\"] weight[0.790000] from aigc_product_title_dict",
            "aigc_pro_tit_2 get title[\"title_111_2\"] weight[0.210000] from aigc_product_title_dict",
            "aigc_pro_tit_2 query aigc_product_title_dict hits, title_vec_size[2]",
            "aigc_pro_tit_2 function selectIndex hit randomValue[0.800000] cumulative[1.000000] hit_index[1]",
            "aigc_pro_tit_2 aigc_prod_title is initialized to [\"title_111_2\"], target_index[1]",
            "aigc_pro_tit_2 query aigc_product_title_dict with dxd_product_id[222] com_idea_id[333] as key",
            "aigc_pro_tit_2 get title[\"title_222_1\"] weight[0.810000] from aigc_product_title_dict",
            "aigc_pro_tit_2 get title[\"title_222_2\"] weight[0.190000] from aigc_product_title_dict",
            "aigc_pro_tit_2 query aigc_product_title_dict hits, title_vec_size[2]",
            "aigc_pro_tit_2 function selectIndex hit randomValue[0.800000] cumulative[0.810000] hit_index[0]",
            "aigc_pro_tit_2 aigc_prod_title is initialized to [\"title_222_1\"], target_index[0]",
            "aigc_pro_tit_2 predict get_title return[\"title_111_2\"]",
            "aigc_pro_tit_2 predict get_title return[\"title_222_1\"]",
            "aigc_pro_tit_2 predict get_title return[\"title_111_2\"]",
            "aigc_pro_tit_2 predict get_title return[\"title_222_1\"]",
            "aigc_pro_tit_2 function aigc_product_title_replace running",
            "aigc_pro_tit_2 aigc_product_title_replace, new_title[\"title_111_2\"]",
            "aigc_pro_tit_2 function aigc_product_title_replace running",
            "aigc_pro_tit_2 aigc_product_title_replace, new_title[\"title_222_1\"]"]
        for exp in exp_str:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp))

        
