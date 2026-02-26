#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: weizichao
@copyright: Baidu Inc
@date: 2020.11.16
"""
from lib.feedasmodule.feedas_import import *
#from lib.feedasmodule.feedas_import import FeedAsCase
#from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
#from lib.feedasmodule.feedas_import import AssertTrue, AssertFalse
#from lib.feedasmodule.feedas_import import FeedAsXboxStubData

class TestStylePlugin(FeedAsCase):
    """
    test style plugin
    """
    OWNER = "weizichao"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """common configuration can be written here"""

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # switches
        confdict = {
            "DYNC_enable_uas":"1",
            "DYNC_get_pic_size_from_feedbs_res":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("feed_src_info",
                "feed_src_conf[src_id=1092].as_truncate_num", 7)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                "show_src_exp_conf[src_id=1092].exper[exper_id=0].truncate_num", \
                7)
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
                '1092')
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1092].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", \
                1)

    def test_process_pc_window_trans_func(self):
        """test_process_pc_window_trans_func"""

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                            "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                            "{\"key\":\"fenrun_1288\", \"value_list\":["
                            "{\"key\": \"tu\", \"value\": \"u1234\"}]},"
			    "{\"key\":\"fc_mt_whitelist\", \"value_list\":["
			    "{\"key\":\"mt_whitelist_id_1\", \"value\":\"3177\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_3\", \"value\":\"3176\"}]},"
                            "{\"key\":\"pic_width\",\"value\":\"800\"},"
                            "{\"key\":\"pic_height\", \"value\":\"120\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }


        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                 "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                 ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                ".plugin_desc[plugin_name=set_status].plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "gid_conf[gid=1].stra_desc[name=data_prepare]" \
                ".plugin_desc[plugin_name=set_status].plugin_params.src_id_priority_list", '1288')
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
        "gid_conf[gid=1].stra_desc[name=data_prepare]."+ \
        "plugin_desc[plugin_name=set_adcpm_for_adx_by_rl].alive", 1)

        self.t.feedas.ModifyConfByCfmod("style_plugin", \
                "style_stage_desc[stage_name=pv_prepare]" \
                ".style_strategy_desc[strategy_name=init_data]" \
                ".style_plugin_desc[plugin_name=req_pc_window_xbox].alive", 1)

        self.t.feedas.ModifyConfByCfmod("style_plugin", \
                "style_stage_desc[stage_name=adv_mt_json_process]" \
                ".style_strategy_desc[strategy_name=picture_strategy]" \
                ".style_plugin_desc[plugin_name=process_pc_window_trans_func].alive", 1)


        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id": 2, \
                "bid": 300, "title":"珍爱网恋", "desc":"love 2 ads desc",
                "target_url":"https://www.loving.com", "show_url":"www.loving.com",
                "mt_id": 16573, "mt_json": "{'title':'珍爱婚恋婚介','brand':'珍爱网', \
                        'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息!', \
                        'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                        'pictures':[{'image':'http://image4.jpg'}]}",\
                        "width": 600, "height": 400}]
                #{"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id": 3, \
                #"bid": 300, "title":"网恋", "desc":"love 3 ads desc",
                #"target_url":"https://www.loving-2.com", "show_url":"www.loving-2.com",
                #"mt_id": 16570, "mt_json": "{'title':'珍爱婚恋婚介','brand':'珍爱网', \
                #        'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息!', \
                #        'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914',\
                #        'pictures':[{'image':'http://image4.jpg'}]}", \
                #        "width": 600, "height": 400}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "do req_pc_window_xbox in style process"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pc_window_trans table_name:pc-window-trans"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pc window key is : 2_600_400"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[2] url is [www.baidu.com]; mtid is [16571]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pc window trans before replace: the image url[http://image4.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pc window after replace: the image url[www.baidu.com]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "process_pc_window_trans_func image_url[www.baidu.com] mt is [16571]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
