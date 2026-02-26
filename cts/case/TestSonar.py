#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: mutianjie
@copyright: Baidu Inc
@date: 2023.06.20
"""
from lib.feedasmodule.feedas_import import *
import time

class TestSonar(FeedAsCase):
    """
    test_sonar
    """
    OWNER = "mutianjie"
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

        # dict
        bes_newstyle_mt_whitelist_dict = BesNewstyleMtWhitelistDict()
        bes_newstyle_mt_whitelist_dict.append(**{ \
            "src_id": 1288, "tu": "*", "mt_id": 16515, "truncate_num": 1, "newstyle_mt_list": "[\t16578\t]" \
        })
        bes_newstyle_mt_whitelist_dict.append(**{ \
            "src_id": 1288, "tu": "*", "mt_id": 16513, "truncate_num": 1, "newstyle_mt_list": "[\t16578\t]" \
        })
        self.t.feedas.setReloadFile(BesNewstyleMtWhitelistDict, bes_newstyle_mt_whitelist_dict)

    def testSonarUpLoad(self):
        """
        testSonarUpload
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
            "DYNC_enable_sonar_trace":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_sonar_trace")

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
        exp_str = "Start to parse sonar trace context"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
