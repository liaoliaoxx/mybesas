#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: chengbowen
@copyright: Baidu Inc
@date: 2023.4.21
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesNewStyle(FeedAsCase):
    """
    test_bes_yao_lottie
    """
    OWNER = "chengbowen"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ["testBesCallToAction", "testBesSingleMt"]
    def setUp(self):
        """
        test
        """
        # req
        confdict = {
            "search_id": 1234567,
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 6,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"},"
                "{\"key\":\"refresh_state\",\"value\":\"2\"},"
                "{\"key\":\"refresh_count\",\"value\":\"5\"},"
                "{\"key\":\"tu\",\"value\":\"1288_tu\"},"
                "{\"key\":\"mt_group\",\"value\":\"["
                        "{'mt':'16515','size_group':[{'height':'1920','width':'1080'}]},"
                        "{'mt':'3176','size_group':[{'height':'1920','width':'1080'}]},"
                        "{'mt':'16513','size_group':[{'height':'1920','width':'1080'}]}"
                "]\"}"
            "]}",
            }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # strategy plugin
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288]"
                                        ".src_params.as_truncate_num", 6)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=remarket_audience_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=mt_filter].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "newstyle_mt_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=newstyle_mt_filter].alive", 1)
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "bes_newstyle_mt_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=bes_newstyle_mt_filter].alive", 1)
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "bes_mt_transform_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=bes_mt_transform_filter].alive", 1)
        
        # switches
        confdict = {
            "DYNC_use_adrest":"1",
            "DYNC_adrest_log":"1",
            "DYNC_move_downgrade_to_filter":"1",
            "DYNC_mt_mulit_size_info":"1",
            "DYNC_add_mt_whitelist_new":"1",
            "DYNC_update_newstyle_mt_filter":"1",
            "DYNC_fix_src_mt_newstyle":"1",
            "DYNC_enable_bes_base_mt_whitelist":"1",
            "DYNC_enable_bes_call_to_action":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

    def testBesYaoLottieCase(self):
        """
        testBesYaoLottieCase
        """
        # conf
        self.t.feedas.InsertConfByCfmod("style_plugin", \
                "[style_stage_desc[stage_name=adv_mt_json_process]" \
                ".style_strategy_desc[strategy_name=url_process]" \
                ".@style_plugin_desc]")
        self.t.feedas.InsertConfByCfmod("style_plugin", \
                "style_stage_desc[stage_name=adv_mt_json_process]" \
                ".style_strategy_desc[strategy_name=url_process]" \
                ".style_plugin_desc[-1].plugin_name", "bes_call_to_action_process")
        self.t.feedas.InsertConfByCfmod("style_plugin", \
                "style_stage_desc[stage_name=adv_mt_json_process]" \
                ".style_strategy_desc[strategy_name=url_process]" \
                ".style_plugin_desc[-1].alive", 1)

        # switches
        confdict = {
            "DYNC_enable_call_to_action_exp":"1",
            "DYNC_enable_call_to_action_thompson_opt":"1",
            "DYNC_bes_call_to_action_random_button":"1",
            "DYNC_use_meg_user_trade_new":"1",
            "DYNC_get_enetity_id_from_proxy":"1",
            "DYNC_enable_yao_blacklist":"1",
            "DYNC_enable_bes_yao_lottie":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":11111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":22222222, "winfo_id":222222, "idea_id":222222, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":33333333, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},
                {"user_id":44444444, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},
                {"user_id":55555555, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},      
                {"user_id":66666666, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        bes_yao_lottie_dict = BesYaoLottieDict() 
        bes_yao_lottie_dict.append(**{"user_id":11111111, 
        "shake_lottie":"https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_shake_lottie_gift_common.json", 
        "shake_text":"京东618"})
        bes_yao_lottie_dict.append(**{"user_id":22222222, 
        "shake_lottie":"https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_shake_lottie_gift_icon.json", 
        "shake_text":"美团618"})
        bes_yao_lottie_dict.append(**{"user_id":33333333, 
        "shake_lottie":"https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_shake_lottie_phone_common.json", 
        "shake_text":"淘宝618"})
        bes_yao_lottie_dict.append(**{"user_id":44444444,
        "shake_lottie":"https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_shake_lottie_phone_icon.json", 
        "shake_text":"天猫618"})
        bes_yao_lottie_dict.append(**{"user_id":55555555, 
        "shake_lottie":"https://mobads-pre-config.cdn.bcebos.com/sdk/splash/" + 
        "bd_splash_shake_lottie_red_package_common.json", 
        "shake_text":"拼多多618"})
        bes_yao_lottie_dict.append(**{"user_id":66666666, 
        "shake_lottie":"https://mobads-pre-config.cdn.bcebos.com/sdk/splash/" +
        "bd_splash_shake_lottie_red_package_icon.json", 
        "shake_text":"饿了么618"})



        self.t.feedas.setReloadFile(BesYaoLottieDict, bes_yao_lottie_dict)

        # set feed adrest stub
        fadata = FeedAsAdrestStubData()
        update_list = [
        {"nst_items":[
                {"mt_id":16578, "json_id":1,
                "json":"{'actionCallType':1,"
                        "'words':'按钮文案'}"
                }
            ]
        },
        {"nst_items":[
                {"mt_id":16578, "json_id":1,
                "json":"{'actionCallType':1,"
                        "'words':'按钮文案'}"
                }
            ]
        },
        {"nst_items":[
                {"mt_id":16578, "json_id":2,
                "json":"{'actionCallType':0}"
                }
            ]
        }]
        fadata.setAdRest(len(update_list), update_list)
        self.t.adreststub.setFBData(fadata)

        self.t.feedas.restart()
        self.t.tester.sendReq()


        exp_str = "yaoyiyao lottie user:11111111 \
lottie:https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_shake_lottie_gift_common.json text:京东618"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "yaoyiyao lottie user:22222222 \
lottie:https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_shake_lottie_gift_icon.json text:美团618"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "yaoyiyao lottie user:33333333 \
lottie:https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_shake_lottie_phone_common.json text:淘宝618"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "yaoyiyao lottie user:44444444 \
lottie:https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_shake_lottie_phone_icon.json text:天猫618"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "yaoyiyao lottie user:55555555 \
lottie:https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_shake_lottie_red_package_common.json text:拼多多618"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "yaoyiyao lottie user:66666666 \
lottie:https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_shake_lottie_red_package_icon.json text:饿了么618"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



    def testBesUseridYouhuiLottieCase(self):
        """
        testBesUseridYouhuiLottieCase
        """
        # conf
        self.t.feedas.InsertConfByCfmod("style_plugin", \
                "[style_stage_desc[stage_name=adv_mt_json_process]" \
                ".style_strategy_desc[strategy_name=url_process]" \
                ".@style_plugin_desc]")
        self.t.feedas.InsertConfByCfmod("style_plugin", \
                "style_stage_desc[stage_name=adv_mt_json_process]" \
                ".style_strategy_desc[strategy_name=url_process]" \
                ".style_plugin_desc[-1].plugin_name", "bes_call_to_action_process")
        self.t.feedas.InsertConfByCfmod("style_plugin", \
                "style_stage_desc[stage_name=adv_mt_json_process]" \
                ".style_strategy_desc[strategy_name=url_process]" \
                ".style_plugin_desc[-1].alive", 1)

        # switches
        confdict = {
            "DYNC_enable_call_to_action_exp":"1",
            "DYNC_enable_call_to_action_thompson_opt":"1",
            "DYNC_bes_call_to_action_random_button":"1",
            "DYNC_use_meg_user_trade_new":"1",
            "DYNC_get_enetity_id_from_proxy":"1",
            "DYNC_enable_user_mt_url_1":"1",
            "DYNC_enable_mt_xiu":"1",
            "DYNC_enable_yao_blacklist":"1",
            "DYNC_enable_bes_yao_lottie":"1",
        #     "DYNC_enable_bes_youhui_lottie":"1",
            "DYNC_enable_bes_youhui_lottie_new":"1",
            "DYNC_enable_bes_userid_lottie_params":"1",
            "DYNC_enable_style_optimization_log":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":11111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":22222222, "winfo_id":222222, "idea_id":222222, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":33333333, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},
                {"user_id":44444444, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},
                {"user_id":55555555, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322},      
                {"user_id":66666666, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        bes_user_mt_url_dict = BesUserMtUrlDict()
        bes_user_mt_url_dict.append(**{"user_id":11111111, "mt_name":"splash_atmosphere", "url_list":"[\t]"})
        self.t.feedas.setReloadFile(BesUserMtUrlDict, bes_user_mt_url_dict)

        bes_yao_lottie_dict = BesYaoLottieDict() 
        bes_yao_lottie_dict.append(**{"user_id":11111111, 
        "shake_lottie":"https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_shake_lottie_gift_common.json", 
        "shake_text":"京东618"})
        bes_yao_lottie_dict.append(**{"user_id":22222222, 
        "shake_lottie":"https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_shake_lottie_gift_icon.json", 
        "shake_text":"美团618"})
        self.t.feedas.setReloadFile(BesYaoLottieDict, bes_yao_lottie_dict)

        bes_userid_youhui_lottie_dict = BesUseridYouhuiLottieDict() 
        bes_userid_youhui_lottie_dict.append(**{"user_id":11111111, 
        "youhui_text":"满100减50",
        "youhui_lottie_url":"https://mobads-pre-config.cdn.bcebos.com/sdk/splash/1111aaa.json", 
        "youhui_image_url":"https://mobads-pre-config.cdn.bcebos.com/sdk/splash/1111bbb.json"})
        bes_userid_youhui_lottie_dict.append(**{"user_id":22222222, 
        "youhui_text":"",
        "youhui_lottie_url":"https://mobads-pre-config.cdn.bcebos.com/sdk/splash/2222aaa.json", 
        "youhui_image_url":"https://mobads-pre-config.cdn.bcebos.com/sdk/splash/2222bbb.json"})
        bes_userid_youhui_lottie_dict.append(**{"user_id":33333333, 
        "youhui_text":"满300减50",
        "youhui_lottie_url":"", 
        "youhui_image_url":"https://mobads-pre-config.cdn.bcebos.com/sdk/splash/3333bbb.json"})
        bes_userid_youhui_lottie_dict.append(**{"user_id":4444444, 
        "youhui_text":"",
        "youhui_lottie_url":"", 
        "youhui_image_url":""})
        self.t.feedas.setReloadFile(BesUseridYouhuiLottieDict, bes_userid_youhui_lottie_dict)

        bes_userid_lottie_params_dict = BesUseridLottieParamsDict() 
        bes_userid_lottie_params_dict.append(**{"user_id":11111111, 
        "params_key":"coupon_float_card_flag",
        "params_value":"@@", 
        "params_value_list":"1"})
        bes_userid_lottie_params_dict.append(**{"user_id":22222222, 
        "params_key":"coupon_float_card_flag2",
        "params_value":"@@", 
        "params_value_list":""})
        bes_userid_lottie_params_dict.append(**{"user_id":33333333, 
        "params_key":"coupon_float_card_flag3",
        "params_value":"https://mobads-pre-config.cdn.bcebos.com/sdk/splash/3333bbb.json", 
        "params_value_list":"@@"})
        bes_userid_lottie_params_dict.append(**{"user_id":44444444, 
        "params_key":"coupon_float_card_flag4",
        "params_value":"@@", 
        "params_value_list":"@@"})
        bes_userid_lottie_params_dict.append(**{"user_id":55555555, 
        "params_key":"coupon_float_card_flag5",
        "params_value":"", 
        "params_value_list":""})
        self.t.feedas.setReloadFile(BesUseridLottieParamsDict, bes_userid_lottie_params_dict)

        # set feed adrest stub
        fadata = FeedAsAdrestStubData()
        update_list = [
        {"nst_items":[
                {"mt_id":16578, "json_id":1,
                "json":"{'actionCallType':1,"
                        "'words':'按钮文案'}"
                }
            ]
        },
        {"nst_items":[
                {"mt_id":16578, "json_id":1,
                "json":"{'actionCallType':1,"
                        "'words':'按钮文案'}"
                }
            ]
        },
        {"nst_items":[
                {"mt_id":16578, "json_id":2,
                "json":"{'actionCallType':0}"
                }
            ]
        }]
        fadata.setAdRest(len(update_list), update_list)
        self.t.adreststub.setFBData(fadata)

        self.t.feedas.restart()
        self.t.tester.sendReq()


        exp_str = "yaoyiyao lottie user:11111111 "\
                "lottie:https://mobads-pre-config.cdn.bcebos.com/sdk/" \
                "splash/bd_splash_shake_lottie_gift_common.json text:京东618"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "bes_youhui_lottie_new start"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[11111111] add key[coupon_float_card_text] value[满100减50]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[11111111] add key[coupon_float_card_avatar] "\
                "value[https://mobads-pre-config.cdn.bcebos.com/sdk/splash/1111aaa.json]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[11111111] add key[coupon_float_card_button] "\
                "value[https://mobads-pre-config.cdn.bcebos.com/sdk/splash/1111bbb.json]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[22222222] add key[coupon_float_card_text] value[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[22222222] add key[coupon_float_card_avatar] "\
                "value[https://mobads-pre-config.cdn.bcebos.com/sdk/splash/2222aaa.json]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[22222222] add key[coupon_float_card_button] "\
                "value[https://mobads-pre-config.cdn.bcebos.com/sdk/splash/2222bbb.json]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[33333333] add key[coupon_float_card_text] value[满300减50]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[33333333] add key[coupon_float_card_avatar] value[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[33333333] add key[coupon_float_card_button] "\
                "value[https://mobads-pre-config.cdn.bcebos.com/sdk/splash/3333bbb.json]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "enable_bes_userid_lottie_params"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #11111111 set key:coupon_float_card_flag,  value_list:1
        exp_str = "found userid[11111111] params_key[coupon_float_card_flag] params_value[@@], params_value_list[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[11111111] add key[coupon_float_card_flag] value[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #22222222 set key:coupon_float_card_flag2,  value_list:https://mobads-pre-config.cdn.bcebos.com/sdk/splash/1111bbb.json
        exp_str = "found userid[22222222] params_key[coupon_float_card_flag2] params_value[@@], params_value_list[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[22222222] add key[coupon_float_card_flag2] value[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #3333333 set key:coupon_float_card_flag3, value:https://mobads-pre-config.cdn.bcebos.com/sdk/splash/3333bbb.json
        exp_str = "found userid[33333333] params_key[coupon_float_card_flag3] "\
                "params_value[https://mobads-pre-config.cdn.bcebos.com/sdk/splash/3333bbb.json], params_value_list[@@]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[33333333] set key[coupon_float_card_flag3] "\
                "value[https://mobads-pre-config.cdn.bcebos.com/sdk/splash/3333bbb.json]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #4444444 都是@@ 不填参数
        exp_str = "found userid[44444444] params_key[coupon_float_card_flag4] params_value[@@], params_value_list[@@]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #5555555 都是空参数
        exp_str = "found userid[55555555] params_key[coupon_float_card_flag5] params_value[], params_value_list[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[55555555] set key[coupon_float_card_flag5] value[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[55555555] add key[coupon_float_card_flag5] value[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
