#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: mengxianggen
@copyright: Baidu Inc
@date: 2021.02.08
"""
from lib.feedasmodule.feedas_import import *
from lib.requestlib.request_import import *
import time

class TestBesNewStyle(FeedAsCase):
    """
    test_bes_new_style
    """
    OWNER = "mengxianggen"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """
        test
        """
        # req
        request = Request1288()
        self.t.feedas.setConfsValue("imas_tester", **request.get())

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
            "DYNC_component_mt": "1",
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

        # dict
        bes_newstyle_mt_whitelist_dict = BesNewstyleMtWhitelistDict()
        bes_newstyle_mt_whitelist_dict.append(**{ \
            "src_id": 1288, "tu": "*", "mt_id": 16515, "truncate_num": 1, "newstyle_mt_list": "[\t16578\t]" \
        })
        bes_newstyle_mt_whitelist_dict.append(**{ \
            "src_id": 1288, "tu": "*", "mt_id": 16513, "truncate_num": 1, "newstyle_mt_list": "[\t16578\t]" \
        })
        self.t.feedas.setReloadFile(BesNewstyleMtWhitelistDict, bes_newstyle_mt_whitelist_dict)

    def testBesCallToAction(self):
        """
        testBesCallToAction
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
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                        "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}]},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":3176,
                        "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}]},
                {"user_id":333333, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                        "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}],
                        "mt_json":"{'title':'zhenaihunlianhunjie','brand':'zhenaiwang',"
                                    "'desc':'xiangqinxiangaiyijiaren', 'url_type':2,"
                                    "'app_url':'http://www.app.com/1',"
                                    "'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914',"
                                    "'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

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
        exp_str = "reset adv[111111] newstyle_item[16578] status[1] successed"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "src[1288] adv[111111] newstyle_item[16578] is_filtered[0] hit bes newstyle whitelist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111111] newstyle[16578] anchorUrl[https://www.baidu.com]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111111] newstyle[16578] desc[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111111] mt[16515] newstyle[16578] buttonName[按钮文案]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111111] newstyle[16578] add newstyle_mt_json to mt_json"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "reset adv[222222] newstyle_item[16578] status[1] successed"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[222222] newstyle[16578] is filtered, skip bes call to action process"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "reset adv[333333] newstyle_item[16578] status[1] successed"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "src[1288] adv[333333] newstyle_item[16578] is_filtered[0] hit bes newstyle whitelist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333333] newstyle[16578] anchorUrl[http://www.app.com/1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333333] newstyle[16578] desc[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333333] mt[16513] newstyle[16578] url_type[2] use app download button"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333333] newstyle[16578] add newstyle_mt_json to mt_json"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testBesCompMtWhitelist(self):
        """
        testBesCompMtWhitelist
        """
        # switches
        confdict = {
            "DYNC_enable_call_to_action_exp":"1",
            "DYNC_enable_call_to_action_thompson_opt":"1",
            "DYNC_bes_call_to_action_random_button":"1",
            "DYNC_use_meg_user_trade_new":"1",
            "DYNC_enable_bes_single_mt":"1",
            "DYNC_enable_bes_comp_mt_whitelist":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "set mt_id[16515,16578] width[1080] height[1920]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set mt_id[16513,16578] width[1080] height[1920]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testCallToActionButtonNameFix1(self):
        """
        testCallToActionButtonNameFix1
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
            "DYNC_enable_fix_call_to_action_button":"1",
            "DYNC_get_enetity_id_from_proxy":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":23068108, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":3176,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":33255129, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 427460789,
                        "mt_json":"{'title':'zhenaihunlianhunjie','brand':'zhenaiwang',"
                                    "'desc':'xiangqinxiangaiyijiaren', 'url_type':2,"
                                    "'app_url':'http://www.app.com/1',"
                                    "'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914',"
                                    "'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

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
        exp_str = "entity[427460789] user_id[23068108] cmatch[700] need fix button name"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "entity[427460789] user_id[33255129] need fix button name"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "adv entity[427460789] user_id[23068108] cmatch[700] fix buttonname[立即领取]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "adv entity[427460789] user_id[33255129] cmatch[700] fix buttonname[下载立享]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testCallToActionButtonNameFix2(self):
        """
        testCallToActionButtonNameFix2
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
            "DYNC_enable_fix_call_to_action_button":"1",
            "DYNC_get_enetity_id_from_proxy":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":3176,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":333333, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                        "mt_json":"{'title':'zhenaihunlianhunjie','brand':'zhenaiwang',"
                                    "'desc':'xiangqinxiangaiyijiaren', 'url_type':2,"
                                    "'app_url':'http://www.app.com/1',"
                                    "'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914',"
                                    "'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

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
        exp_str = "entity[427460789] cmatch[700] need fix button name"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "adv entity[427460789] user_id[111111] cmatch[700] fix buttonname[立即体验]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "entity[632532322] need fix button name"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "adv entity[632532322] user_id[333333] cmatch[700] fix buttonname[下载查看]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testCallToActionButtonNameToAsp(self):
        """
        testCallToActionButtonNameFix2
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
            "DYNC_enable_fix_call_to_action_button":"1",
            "DYNC_get_enetity_id_from_proxy":"1",
            "DYNC_enable_cta_button_name_to_asp":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":3176,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":333333, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                        "mt_json":"{'title':'zhenaihunlianhunjie','brand':'zhenaiwang',"
                                    "'desc':'xiangqinxiangaiyijiaren', 'url_type':2,"
                                    "'app_url':'http://www.app.com/1',"
                                    "'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914',"
                                    "'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # # set cta button name fix dict
        # cta_button_name_fix_dict = CallToActionButtonNameFixDict()
        # cta_button_name_fix_dict.append(**{"customer_id":0, "user_id":111111, "cmatch":0, "content":"test"})
        # self.t.feedas.setReloadFile(CallToActionButtonNameFixDict, cta_button_name_fix_dict)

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

        exp_str = "adv[111111] entity[427460789] user_id[111111] cmatch[700] fix buttonname[立即体验]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333333] entity[632532322] user_id[333333] cmatch[700] fix buttonname[下载查看]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[111111] set asplog cta_button_name=dynamic_stepback_features[立即体验]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[333333] set asplog cta_button_name=dynamic_stepback_features[下载查看]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testCallToActionButtonNameToAspFix(self):
        """
        testCallToActionButtonNameFix2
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
            "DYNC_enable_fix_call_to_action_button":"1",
            "DYNC_get_enetity_id_from_proxy":"1",
            "DYNC_enable_cta_button_name_to_asp":"1",
            "DYNC_enable_cta_button_name_to_asp_fix":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":111111, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":3176,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":333333, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                        "mt_json":"{'title':'zhenaihunlianhunjie','brand':'zhenaiwang',"
                                    "'desc':'xiangqinxiangaiyijiaren', 'url_type':2,"
                                    "'app_url':'http://www.app.com/1',"
                                    "'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914',"
                                    "'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set cta button name fix dict
        cta_button_name_fix_dict = CallToActionButtonNameFixDict()
        cta_button_name_fix_dict.append(**{"customer_id":427460789, "user_id":0, "cmatch":0, "content":"立即体验"})
        cta_button_name_fix_dict.append(**{"customer_id":427460789, "user_id":23068108, "cmatch":700, "content":"立即体验"})
        cta_button_name_fix_dict.append(**{"customer_id":632532322, "user_id":23068108, "cmatch":700, "content":"立即体验"})
        self.t.feedas.setReloadFile(CallToActionButtonNameFixDict, cta_button_name_fix_dict)

        # set feed adrest stub
        # fadata = FeedAsAdrestStubData()
        # update_list = [
        # {"nst_items":[
        #         {"mt_id":16578, "json_id":1,
        #         "json":"{'actionCallType':1,"
        #                 "'words':'按钮文案'}"
        #         }
        #     ]
        # },
        # {"nst_items":[
        #         {"mt_id":16578, "json_id":1,
        #         "json":"{'actionCallType':1,"
        #                 "'words':'按钮文案'}"
        #         }
        #     ]
        # },
        # {"nst_items":[
        #         {"mt_id":16578, "json_id":2,
        #         "json":"{'actionCallType':0}"
        #         }
        #     ]
        # }]
        # fadata.setAdRest(len(update_list), update_list)
        # self.t.adreststub.setFBData(fadata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[111111] fix cta button name[立即体验]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[222222] fix cta button name[立即体验]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesUserMtUrlCase(self):
        """
        testBesUserMtUrlCase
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
            "DYNC_enable_user_mt_url":"0",
            "DYNC_enable_user_mt_url_1":"1",
            "DYNC_enable_mt_xiu":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":38433448, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":333333, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                        "mt_json":"{'title':'zhenaihunlianhunjie','brand':'zhenaiwang',"
                                    "'desc':'xiangqinxiangaiyijiaren', 'url_type':2,"
                                    "'app_url':'http://www.app.com/1',"
                                    "'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914',"
                                    "'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        bes_user_mt_url_dict = BesUserMtUrlDict()
        #bes_user_mt_url_dict.append(**{"user_id":333333, "mt_name":"rvideo_flig_card",\
#"url_list":"[\thttps://mobads-pre-config.cdn.bcebos.com/sdk/reward/rvideo_flip_card_finish_big_card.png\t\
#https://mobads-pre-config.cdn.bcebos.com/sdk/reward/rvideo_flip_card_finish_big_card.png1\t]"})

        bes_user_mt_url_dict.append(**{"user_id":333333, "mt_name":"rvideo_flig_card",\
"url_list":"[\t]"})

        bes_user_mt_url_dict.append(**{"user_id":333333, "mt_name":"insert_screen_atmosphere_image",\
"url_list":"[\thttps://mobads-pre-config.cdn.bcebos.com/sdk/int/atmosphereBrustBig_0.png\t\
https://mobads-pre-config.cdn.bcebos.com/sdk/int/atmosphereBrustBig_1.png\t]"})

        bes_user_mt_url_dict.append(**{"user_id":333333, "mt_name":"splash_atmosphere",\
"url_list":"[\thttps://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_red_package.png\t\
https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_coins.png\t]"})


#        bes_user_mt_url_dict.append(**{"user_id":333333, "mt_name":"splash_atmosphere",\
#"url_list":"[\t]"})
        self.t.feedas.setReloadFile(BesUserMtUrlDict, bes_user_mt_url_dict)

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

        #exp_str = "rvideo_flig_card_url:\
#[https://mobads-pre-config.cdn.bcebos.com/sdk/reward/rvideo_flip_card_finish_big_card.png]"
 #       AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "rvideo_flig_card_url_list:[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #exp_str = "rvideo_flig_card_url:\
#[https://mobads-pre-config.cdn.bcebos.com/sdk/reward/rvideo_flip_card_finish_big_card.png1]"
#        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "insert_screen_atmosphere_image_url:\
[https://mobads-pre-config.cdn.bcebos.com/sdk/int/atmosphereBrustBig_0.png]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "insert_screen_atmosphere_image_url:\
[https://mobads-pre-config.cdn.bcebos.com/sdk/int/atmosphereBrustBig_1.png]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "splash_atmosphere_url:\
[https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_red_package.png]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
 #       exp_str = "splash_atmosphere_url:[]"
  #      AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesMtUrlShowProbCase1(self):
        """
        testBesMtUrlShowProbCase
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
            "DYNC_enable_user_mt_url":"0",
            "DYNC_enable_user_mt_url_1":"1",
            "DYNC_enable_mt_xiu":"1",
            "DYNC_enable_mt_show_proba":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("bda_test", "yes")

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":38433448, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":333333, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                        "mt_json":"{'title':'zhenaihunlianhunjie','brand':'zhenaiwang',"
                                    "'desc':'xiangqinxiangaiyijiaren', 'url_type':2,"
                                    "'app_url':'http://www.app.com/1',"
                                    "'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914',"
                                    "'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        bes_user_mt_url_dict = BesUserMtUrlDict()
        bes_user_mt_url_dict.append(**{"user_id":333333, "mt_name":"rvideo_flig_card",
                "url_list":"[\t]"})
        bes_user_mt_url_dict.append(**{"user_id":333333, "mt_name":"insert_screen_atmosphere_image",
                "url_list":"[\thttps://mobads-pre-config.cdn.bcebos.com/sdk/int/atmosphereBrustBig_0.png\t"\
                "https://mobads-pre-config.cdn.bcebos.com/sdk/int/atmosphereBrustBig_1.png\t]"})
        bes_user_mt_url_dict.append(**{"user_id":333333, "mt_name":"splash_atmosphere",
                "url_list":"[\thttps://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_red_package.png\t"\
                "https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_coins.png\t]"})
        self.t.feedas.setReloadFile(BesUserMtUrlDict, bes_user_mt_url_dict)

        # tu生效概率词表
        bes_tu_mt_show_prob_dict = BesTuMtShowProbDict()
        bes_tu_mt_show_prob_dict.append(**{"tu":"1288_tu", "prob":33})
        self.t.feedas.setReloadFile(BesTuMtShowProbDict, bes_tu_mt_show_prob_dict)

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

        #tu生效概率低于随机数, 不执行后续逻辑
        exp_str = "tu[1288_tu] use rand_num[50] check enable_mt_show_proba"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu[1288_tu] show_prob[33] rand_num[50] set mt_need_show[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "rvideo_flig_card_url_list:[]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))


    def testBesMtUrlShowProbCase2(self):
        """
        testBesMtUrlShowProbCase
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
            "DYNC_enable_user_mt_url":"0",
            "DYNC_enable_user_mt_url_1":"1",
            "DYNC_enable_mt_xiu":"1",
            "DYNC_enable_mt_show_proba":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("bda_test", "yes")

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":38433448, "winfo_id":111111, "idea_id":111111, "mt_id": 16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":222222, "winfo_id":222222, "idea_id":222222, "mt_id":16515,
                "bid":100, "comp_info":[{"comp_json_id":1, "comp_mt_id":16578}], "entity_id": 427460789},
                {"user_id":333333, "winfo_id":333333, "idea_id":333333, "mt_id":16513,
                "bid":100, "comp_info":[{"comp_json_id":2, "comp_mt_id":16578}], "entity_id": 632532322,
                        "mt_json":"{'title':'zhenaihunlianhunjie','brand':'zhenaiwang',"
                                    "'desc':'xiangqinxiangaiyijiaren', 'url_type':2,"
                                    "'app_url':'http://www.app.com/1',"
                                    "'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914',"
                                    "'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        bes_user_mt_url_dict = BesUserMtUrlDict()
        bes_user_mt_url_dict.append(**{"user_id":333333, "mt_name":"rvideo_flig_card",
                "url_list":"[\t]"})
        bes_user_mt_url_dict.append(**{"user_id":333333, "mt_name":"insert_screen_atmosphere_image",
                "url_list":"[\thttps://mobads-pre-config.cdn.bcebos.com/sdk/int/atmosphereBrustBig_0.png\t"\
                "https://mobads-pre-config.cdn.bcebos.com/sdk/int/atmosphereBrustBig_1.png\t]"})
        bes_user_mt_url_dict.append(**{"user_id":333333, "mt_name":"splash_atmosphere",
                "url_list":"[\thttps://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_red_package.png\t"\
                "https://mobads-pre-config.cdn.bcebos.com/sdk/splash/bd_splash_coins.png\t]"})
        self.t.feedas.setReloadFile(BesUserMtUrlDict, bes_user_mt_url_dict)

        # tu生效概率词表
        bes_tu_mt_show_prob_dict = BesTuMtShowProbDict()
        bes_tu_mt_show_prob_dict.append(**{"tu":"1288_tu", "prob":88})
        self.t.feedas.setReloadFile(BesTuMtShowProbDict, bes_tu_mt_show_prob_dict)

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

        #tu生效概率高于随机数, 执行后续逻辑
        exp_str = "tu[1288_tu] use rand_num[50] check enable_mt_show_proba"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu[1288_tu] show_prob[88] rand_num[50] set mt_need_show[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "rvideo_flig_card_url_list:[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
