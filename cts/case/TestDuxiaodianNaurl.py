#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: xiaenyong
@copyright: Baidu Inc
@date: 2022.09.26
"""

from lib.feedasmodule.feedas_import import *

class TestDuxiaodianNaurl(FeedAsCase):
    """
     feedas process case
    """
    OWNER = "xiaenyong"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """test duxiaodian na_url"""

        confdict = {
            "DYNC_mt_mulit_size_info":"1",
            "DYNC_add_mt_whitelist_new":"1",
            "DYNC_component_mt":"1",
            "DYNC_get_pic_size_from_feedbs_res":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_mt_transform_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", 5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=truncate]."
                "plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=truncate]."
                "plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1288].stra_desc[name=filter]."
                "plugin_desc[plugin_name=mt_filter].alive", 1)
        self.t.feedas.InsertConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].@show_mt:16588")
        self.t.feedas.InsertConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].@show_mt:16532")
        self.t.feedas.InsertConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].@show_mt:16538")

        mt_group = "[{'mt':'16588','size_group':[{'width':'0','height':'0'}]}]"
        
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
            "{\"key\":\"mt_group\", \"value\":\"%s\"},"
            "{\"key\":\"fenrun_1288\", \"value_list\":["
            "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
            "{\"key\":\"pic_width\",\"value\":\"720\"},"
            "{\"key\":\"pic_height\", \"value\":\"1280\"}]}" % (mt_group),
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_duxiaodian_diaoqi_url", 
                "baiduboxapp://v1/easybrowse/open?newbrowser=0&url={{duxiaodian_target_url}}&showtitlebar=0&"\
                "toolbaricons=%7B%22toolids%22%3A%20%5B%228%22%2C%2211%22%2C%223%22%5D%7D&showtoolbar=1&lp_org_type=ad")
        self.t.feedas.ModifyConfByCfmod("global_params", 
                "bes_duxiaodian_wildcard_target_url", "{{duxiaodian_target_url}}")


        self.t.feedas.ModifyConfByCfmod("show_control_exp",
            "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 7)

        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=url_process]."\
                "style_plugin_desc[plugin_name=change_bes_duxiaodian_naurl].alive", 1)

        
        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=url_process]."\
                "style_plugin_desc[plugin_name=add_bdvid_process].alive", 1)

        bes_duxiaodian_dp_replace_user_dict = BesDuxiaodianDpReplaceUserDict() 
        bes_duxiaodian_dp_replace_user_dict.append(**{"user_id":111111})
        bes_duxiaodian_dp_replace_user_dict.append(**{"user_id":222222})
        bes_duxiaodian_dp_replace_user_dict.append(**{"user_id":333333})
        
        self.t.feedas.setReloadFile(BesDuxiaodianDpReplaceUserDict, bes_duxiaodian_dp_replace_user_dict)

    def testDuxiaodianNaurl(self):
        """testDuxiaodianNaurl"""

        confdict = {
            "DYNC_enable_reward_browse_mt":"1",
            "DYNC_bes_duxiaodian_dp_change":"1",
            "DYNC_add_bfid_and_bd_bxst_to_url":"1",
            "DYNC_enable_bd_vid_v2_update":"1",
            "DYNC_enable_bd_bxst_v2_update":"1",
            }
                
        self.t.feedas.setConfsValue("switches", **confdict) 

        # set proxy stub
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 111111, "idea_id": 111111, "plan_id": 111111, \
            "unit_id": 111111, "winfo_id": 111111, "bid": 200, \
            "mt_id": 16588, "mt_json": "{'brand':'zhenai', \
            'monitor_url':'', \
            'exposure_url':'', \
            'url': 'https://www.baidu.com/site/wjzu3t8/e95cb?fid=nWnknWDs&bd_vid=nWnknWD', \
            'na_url': 'https://www.baidu.com', \
            'powerUrl':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg'}"}]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "res=(1,)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))

        exp_str = "json_dict url[https://www.baidu.com/site/wjzu3t8/e95cb?fid=nWnknWDs&bd_vid=nWnknWD] is "\
                "encode to [https%3A%2F%2Fwww.baidu.com%2Fsite%2Fwjzu3t8%2Fe95cb%3Ffid%3DnWnknWDs%26bd_vid%3DnWnknWD]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "json_dict na_url is [baiduboxapp://v1/easybrowse/open?newbrowser=0&"\
                "url=https%3A%2F%2Fwww.baidu.com%2Fsite%2Fwjzu3t8%2Fe95cb%3Ffid%3DnWnknWDs%26bd_vid%3DnWn"\
                "knWD&showtitlebar=0&toolbaricons=%7B%22toolids%22%3A%20%5B%228%22%2C%2211%22%2C%223%22%5D"\
                "%7D&showtoolbar=1&lp_org_type=ad]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testDuxiaodianNaurl2(self):
        """not in dict"""

        confdict = {
            "DYNC_enable_reward_browse_mt":"1",
            "DYNC_bes_duxiaodian_dp_change":"1",
            "DYNC_add_bfid_and_bd_bxst_to_url":"1",
            "DYNC_enable_bd_vid_v2_update":"1",
            "DYNC_enable_bd_bxst_v2_update":"1",
            }
                
        self.t.feedas.setConfsValue("switches", **confdict) 

        # set proxy stub
        feedbsdata = FeedAsFeedProxyStubData() 
        update = [{"user_id": 555555, "idea_id": 555555, "plan_id": 555555, \
            "unit_id": 555555, "winfo_id": 555555, "bid": 200, \
            "mt_id": 16588, "mt_json": "{'brand':'zhenai', \
            'monitor_url':'', \
            'exposure_url':'', \
            'url': 'https://www.baidu.com/site/wjzu3t8/e95cb?fid=nWnknWDs&bd_vid=nWnknWD', \
            'na_url': 'https://www.baidu.com', \
            'powerUrl':'http://www.baidu.com?url', \
            'user_portrait':'https://feed-image.baidu.com/0/pic/6f5abfb995d1007389e535e6d5d6f5f6.jpg'}"}]
        
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "res=(1,)"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = "the user_id[555555] is not int duxiaodian white Dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
