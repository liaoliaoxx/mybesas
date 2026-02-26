#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: xujiaheng01
@copyright: Baidu Inc
@date: 2022.08.17
"""
from lib.feedasmodule.feedas_import import *
import time

class TestWechat(FeedAsCase):
    """
    test_wechat
    """
    OWNER = "xujiaheng01"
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
        confdict = {
            "search_id": 1234567,
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 6,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            
            }
        self.message = 12
        self.opensdk = 2048
        self.appid = 4096


        self.t.feedas.setConfsValue("imas_tester", **confdict)


        self.general_trans_data = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "media_support_ability", "value": "%d" % (self.opensdk)},
                    {"key": "wechat_appid", "value": "wx111"},
                    {"key": "sdk_version", "value": "11.1"},
                    {"key": "iadex", "value": "137440002049,1"},
                    {"key": "mt_group", "value": "[{'mt':'3176','size_group':[{'width':'720','height':'1280'}]}]"},
                ]
        }

        self.general_trans_data_with_zero_msa = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "media_support_ability", "value": "0"},
                    {"key": "wechat_appid", "value": "wx111"},
                    {"key": "iadex", "value": "137440002049,1"},
                    {"key": "mt_group", "value": "[{'mt':'3176','size_group':[{'width':'720','height':'1280'}]}]"},
                ]
        }

        self.general_trans_data_without_appid = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "media_support_ability", "value": "%d" % (self.opensdk)},
                    {"key": "sdk_version", "value": "11.1"},
                    {"key": "iadex", "value": "137440002049,1"},
                    {"key": "mt_group", "value": "[{'mt':'3176','size_group':[{'width':'720','height':'1280'}]}]"},
                ]
        }

        self.general_trans_data_without_appid_but_low_sdk_version = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "media_support_ability", "value": "%d" % (self.opensdk)},
                    {"key": "sdk_version", "value": "0.9"},
                    {"key": "iadex", "value": "137440002049,1"},
                    {"key": "mt_group", "value": "["
                        '{"mt":"16515","size_group":[{"height":"1920","width":"1080"}]},'
                        '{"mt":"3176","size_group":[{"height":"1920","width":"1080"}]},'
                        '{"mt":"16513","size_group":[{"height":"1920","width":"1080"}]},'
                    "]"}
                ]
        }

        self.general_trans_data_with_ios_uninstall_wechat = {
                "data_type": "feedas",
                "trans_info_list": [
                    {"key": "media_support_ability", "value": "%d" % (self.opensdk)},
                    {"key": "sdk_version", "value": "0.9"},
                    {"key": "iadex", "value": "1,1"},
                    {"key": "mt_group", "value": "["
                        '{"mt":"16515","size_group":[{"height":"1920","width":"1080"}]},'
                        '{"mt":"3176","size_group":[{"height":"1920","width":"1080"}]},'
                        '{"mt":"16513","size_group":[{"height":"1920","width":"1080"}]},'
                    "]"}
                ]
        }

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
            "DYNC_use_adrest":"1",
            "DYNC_adrest_log":"1",
            "DYNC_move_downgrade_to_filter":"1",
            "DYNC_mt_mulit_size_info":"1",
            "DYNC_add_mt_whitelist_new":"1",
            "DYNC_update_newstyle_mt_filter":"1",
            "DYNC_fix_src_mt_newstyle":"1",
            "DYNC_enable_bes_base_mt_whitelist":"1",
            "DYNC_enable_bes_single_mt":"1",
            "DYNC_enable_bes_call_to_action":"1",
            
            "DYNC_support_wechat_miniapp":"1",
            "DYNC_wechat_appid":"1",

            # feedproxy
            "DYNC_feedproxy_switch":"1",
            "DYNC_add_getui_iad_ex":"0",

            # iad_ex_list 
            "DYNC_enable_getui_add_active_from_intent":"1",
            "DYNC_enable_intentservice":"0",
            "DYNC_add_new_intent":"1",
            "DYNC_enable_videoq_title_emb":"0",
            "DYNC_add_iad_ex": "1",
            "DYNC_fix_iad_ex": "1",
            "DYNC_enable_get_besprofile_activeapp_isin_features":"1",

            # adrest
            "DYNC_use_adrest":"1",
            "DYNC_adrest_log":"1",
            "DYNC_add_adrest_req_res_check":"1",
            "DYNC_adrest_request_update":"1",
            "DYNC_update_newstyle_mt_filter":"1",

            # post
            "DYNC_enable_bes_base_mt_whitelist":"1",
            "DYNC_enable_bes_single_mt":"1",
            "DYNC_enable_wechat_dp_type":"1",
            "DYNC_enable_quick_app_dp_type":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        

        # set feed adrest stub
        fadata = FeedAsAdrestStubData()
        update_list = [
        {"nst_items": [
            {"json": "{\"wechatPagePath\":\"pages/index/index?bd_vid={{BD_VID}}&bd_vid_mz=__BD_VID__\", " \
            "\"wechatMiniprogramId\":\"gh_2d9a9d7713bc\", \"wechatVersionType\":0, " \
            "\"from\":\"5101\", \"ext\": {\"clickid\": \"xxx\"}}", "json_id": 12, "mt_id": 3177}
            ]
        }
            
        ]
        fadata.setAdRest(len(update_list), update_list)
        self.t.adreststub.setFBData(fadata)

        self.update = [
            {"user_id":142857, "winfo_id":142857, "idea_id":142857, "mt_id":3176, "trans_type":49,
                "bid":10000, "comp_info":[{"comp_json_id":12, "comp_mt_id":16596}]
                },
        ]
        self.update_without_wechat = [
            {"user_id":142857, "winfo_id":142857, "idea_id":142857, "mt_id":3176, "trans_type":49,
                "bid":10000, "comp_info":[{"comp_json_id":12, "comp_mt_id":16532}]
                },
        ]
        self.update_without_comp = [
            {"user_id":142857, "winfo_id":142857, "idea_id":142857, "mt_id":3176, "trans_type":49,
                "bid":10000, 
                },
        ]

    def testAndroid(self):
        """
        android has wechat
        """
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 2,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data),
            "shown_info": "",
            "req_print": "wosid:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(self.update), self.update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "media support ability:[%d]" % (self.opensdk),
            "adv comp_mt_id[16596], allow wechat miniprog to req adrest",
            "adrest adv[142857] add newstyle[16596] json_id[12] mt_json",
            "replaced wildcard, wechatPagePath[pages/index/index?bd_vid=",
            "adv[142857] newstyle[16596] add wechatid, wechatpagepath, wechatversion to mt_json",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAdrestIgnore(self):
        """
        testAdrestIgnore
        """
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 2,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data),
            "shown_info": "",
            "req_print": "wosid:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        # set feedbs stub
        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(self.update_without_comp), self.update_without_comp)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "media support ability:[%d]" % (self.opensdk),
            "media has appid[wx111], change media support ability to",
            "request adrest failed because wechat message is not included",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testWechatDpType(self):
        """
        testWechatDpType
        """
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 2,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data),
            "shown_info": "",
            "req_print": "wosid:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # set feedbs stub
        update = [
            {"user_id":142857, "winfo_id":142857, "idea_id":142857, "mt_id":3176,
                "bid":10000, "comp_info":[{"comp_json_id":12, "comp_mt_id":16532}]
                },
                ]
        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(self.update), self.update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "wechat mini app: adv[142857] dp_type[1]",
            "wechat mini app: adv[142857] newstyle[16596] add dp_type[1] to mt_json",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testQuickAppDpType(self):
        """
        testQuickAppDpType
        """
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 2,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data),
            "shown_info": "",
            "req_print": "wosid:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # set feedbs stub
        update = [
            {"user_id":142857, "winfo_id":142857, "idea_id":142857, "unit_id":142857, "mt_id":3176,
                "bid":10000, "comp_info":[{"comp_json_id":12, "comp_mt_id":16532}]
                },
                ]
        feedbsdata = FeedAsFeedProxyStubData()
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set bes_quick_app_user_dict
        bes_quick_app_user_dict = BesQuickAppUserDict()
        bes_quick_app_user_dict.append(**{ \
            "id_dim": 4, "id_value": 142857 \
        })
        self.t.feedas.setReloadFile(BesQuickAppUserDict, bes_quick_app_user_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "quick app: userid[142857] planid[1] unitid[142857] dp_type[2]",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testWechatFilter1(self):
        """
        test wechat filter
        case1 : ios without wechat
        """
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 2,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data_with_ios_uninstall_wechat),
            "shown_info": "",
            "req_print": "wosid:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "wechat_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=wechat_filter].alive", 1)

        
        # set feedbs stub
        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(self.update), self.update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "media support ability:[%d]" % (self.opensdk),
            "adv comp_mt_id[16596], allow wechat miniprog to req adrest",
            "wechat adv[142857] but not install wechat",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testWechatFilter21(self):
        """
        test wechat filter
        case2.1 : msa != 2048 but tolerant
        """
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 2,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data_with_zero_msa),
            "shown_info": "",
            "req_print": "wosid:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "wechat_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=wechat_filter].alive", 1)
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=wechat_filter].base_version", 1.0)


        confdict = {
            "DYNC_sdk_version":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        
    
        dict1 = WechatModeDict()
        dict1.append(**{"user_id":142857, "mode":0b11})
        self.t.feedas.setReloadFile(WechatModeDict, dict1)


        # set feedbs stub
        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(self.update), self.update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "media support ability:[0]",
            "before filter, media support ability",
            "wechat adv[142857] but media not support",
            "wechat adv[142857] to be filterd but userid[142857] tolerate[3], then filter[0]",
            "wechat adv[142857] pass wechat_filter",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testWechatFilter22(self):
        """
        test wechat filter
        case2.2 : without appid
        """
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 2,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data_without_appid),
            "shown_info": "",
            "req_print": "wosid:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "wechat_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=wechat_filter].alive", 1)


        confdict = {
            "DYNC_sdk_version":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        # set feedbs stub
        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(self.update), self.update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "media support ability:[%d]" % (self.opensdk),
            "wechat adv[142857] but media not support",
            "delete adv[142857] by wechat_filter"
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testWechatFilter23(self):
        """
        test wechat filter
        case2.3 : without appid but low sdk version
        """
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 2,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data_without_appid_but_low_sdk_version),
            "shown_info": "",
            "req_print": "wosid:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "wechat_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=wechat_filter].alive", 1)

        confdict = {
            "DYNC_sdk_version":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        # set feedbs stub
        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(self.update), self.update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "media support ability:[%d]" % (self.opensdk),
            "adv comp_mt_id[16596], allow wechat miniprog to req adrest",
            "wechat adv[142857] pass wechat_filter",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testWechatFilter24(self):
        """
        test wechat filter
        case2.4 : besas hasnt comp_info
        """
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 2,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data),
            "shown_info": "",
            "req_print": "wosid:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "wechat_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=wechat_filter].alive", 1)


        confdict = {
            "DYNC_sdk_version":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        

        # set feedbs stub
        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(self.update_without_comp), self.update_without_comp)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "media support ability:[%d]" % (self.opensdk),
            "wechat adv[142857] but besas not support",
            "delete adv[142857] by wechat_filter"
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testWechatFilterNew(self):
        """
        test wechat filter
        case2.4 : besas hasnt comp_info
        """
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 2,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data),
            "shown_info": "",
            "req_print": "wosid:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "wechat_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=wechat_filter].alive", 1)


        confdict = {
            "DYNC_sdk_version":"1",
            "DYNC_general_wechat_miniapp": 1,
            "DYNC_replace_wechat_path": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        

        # set feedbs stub
        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(self.update_without_comp), self.update_without_comp)
        self.t.feedproxystub.setFPData(feedproxydata)


        dict1 = WechatFieldAppend()
        dict1.append(**{"userid":142857, "ideaid":142857, "hostid": "234", 
                "pagepath": "bd_vid={{BD_VID}}", "version": 1, "name": "三国"})
        dict1.append(**{"userid":142858, "ideaid":0, "hostid": "123", 
                "pagepath": "bd_vid={{BD_VID}}", "version": 0, "name": "无双"})
        self.t.feedas.setReloadFile(WechatFieldAppend, dict1)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "media support ability:[%d]" % (self.opensdk),
            "userid[142857] ideaid[142857] add wechat field: ",
            "add wechat field new",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "with replace_out_url[bd_vid={{BD_VID}}]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

    def testWechatFilterWechatName(self):
        """
        test wechat filter
        """
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 2,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": json.dumps(self.general_trans_data),
            "shown_info": "",
            "req_print": "wosid:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)


        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "[src_id_conf[src_id=1288].stra_desc[name=filter].@plugin_desc]")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[-1].plugin_name", "wechat_filter")
        self.t.feedas.InsertConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=filter]" \
                ".plugin_desc[plugin_name=wechat_filter].alive", 1)


        confdict = {
            "DYNC_sdk_version":"1",
            "DYNC_general_wechat_miniapp": 1,
            "DYNC_replace_wechat_path": 1,
            "DYNC_add_wechat_name": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        

        # set feedbs stub
        feedproxydata = FeedAsFeedProxyStubData()
        feedproxydata.setAd(len(self.update_without_comp), self.update_without_comp)
        self.t.feedproxystub.setFPData(feedproxydata)

        dict1 = WechatFieldAppend()
        dict1.append(**{"userid":142857, "ideaid":142857, "hostid": "234", 
                "pagepath": "bd_vid={{BD_VID}}", "version": 1, "name": "三国"})
        dict1.append(**{"userid":142858, "ideaid":0, "hostid": "123", 
                "pagepath": "bd_vid={{BD_VID}}", "version": 0, "name": "无双"})
        self.t.feedas.setReloadFile(WechatFieldAppend, dict1)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_strs = [
            "media support ability:[%d]" % (self.opensdk),
            "userid[142857] ideaid[142857] add wechat field: ",
            "add wechat field new",
            "wechat add wechat_name",
        ]
        for exp_str in exp_strs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "with replace_out_url[bd_vid={{BD_VID}}]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
