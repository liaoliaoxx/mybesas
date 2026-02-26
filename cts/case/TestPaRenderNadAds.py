#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: mengwenlin
@copyright: Baidu Inc
@date: 2022.11.06
"""
from lib.feedasmodule.feedas_import import *
import time
import datetime

class TestPaRenderNadAds(FeedAsCase):
    """
     TestPaRenderNadAds
    """
    OWNER = "mengwenlin"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """set up"""
        confdict = {
            "search_id": 1234567,
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"",
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;\
            wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.setGflag("enable_pa_pre_process", "yes")
        self.t.feedas.setGflag("enable_pastore_refactor", "yes")
        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=url_process]."\
                "style_plugin_desc[plugin_name=nad_render_pa_wildcard].alive", 1)
        confdict = {
            "DYNC_pa_in_asp_response":"1",
            "DYNC_enable_pa_pre_process":"1",
            "DYNC_enable_pastore_refactor":"1",
            "DYNC_bes_pack_src_adv_add_adv_cmatch_exp":"1", # temp fix
            "DYNC_pa_product_material_xbox_update": "1",
            "DYNC_nad_render_pa_wildcard": "1",
            "DYNC_configurable_wildcard_from_afd": "1",
            "DYNC_wildcard_url_encode": "1",
            "DYNC_enable_yacl_common_parser": "1",
            "DYNC_enable_deeplink_wildcard": "1",
            "DYNC_move_pa_bdrp_to_upin_phase": "1",
            "DYNC_jd_url_clickid_replace": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("move_pa_bdrp_to_upin_phase", "yes")

    def testPaRenderNadAds(self):
        """testPaRenderNadAds"""

        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"os_id","value":"2"}, ' \
                                                 '{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1288","value_list":[' \
                                                '{"key":"tu","value":"5555555"},' \
                                                '{"key":"app_sid","value":"c1a9b633"}]},'\
                                                '{"key":"device_id","value":"123"},'\
                                                 '{"key":"fc_mt_whitelist_new","value_list":[' \
                                                 '{"key":"mt_id_1", "value":"3177"},' \
                                                 '{"key":"mt_id_2", "value":"3177,16524"}]}]}'
        self.feedas_dict = {
            "src_num": 1,
            "src_id_0": 1092,
            "req_num_0": 3,
            "passport": 987654321,
            "mob_cuid": "9EE5CDEAA29D10B31F940C434A447B9D",
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9C",
            "general_trans_data":general_trans_data,
            "req_print": "wadptid:1;wuid:wiaui_1309841333_7833;wosid:1;\
             wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:9EE5CDEAA29D10B31F940C434A447B9D"
        }
        self.t.feedas.setConfsValue("imas_tester", **self.feedas_dict)

        feedbsdata = FeedAsFeedProxyStubData()

        update = [{"user_id": 55555, "idea_id": 55555, "plan_id": 55555, "unit_id": 55555,  \
                "bid": 200, "ad_type": 187, "general_trans_info":{"idea_open_flag":1, "is_prog_adv":True},
                "title":"DFT", "desc":"love 2 ads desc", "pa_mt_id": 0,
                "target_url":"https://www.loving.com?ccccc={{CLICK_ID}}", "show_url":"www.loving.com",
                "mt_id": 16515, "mt_json": "{'title':'珍爱网恋','brand':'珍爱网',\
                    'ulkUrl': 'a={{CLICK_ID}}', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息!', \
                    'url':'https://www.loving.com?ccccc={{CLICK_ID}}', \
                    'video_target_rcv_url': 'https://www.loving.com?ccccc={{CLICK_ID}}', \
                    'pictures':[{'image':'https://feed-image.baidu.com/0/pic/732fb6ef5cd121c19819afae21dbc77a.jpg'}], \
                    'na_url':'tbopen://m.taobao.com/index.html?&a={{CLICK_ID}}&b={{DEVICE_ID_TYPE}}&c={{DEVICE_ID}}', \
                     'apk_name':'com.taobao.taobao', \
                     'user_name':'燕之屋官方旗舰店'}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "nad_render_pa_wildcard: base64_device_id[ICy5YqxZB1uWSwcVLSNLcA] device_id_type[128]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # TODO: need fix
        # exp_str = "after replacing wildcard, na_url[tbopen://m.taobao.com/index.html?&" \
        #                                   "a={{CLICK_ID}}&b=128&c=ICy5YqxZB1uWSwcVLSNLcA]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "nad userid[55555] need pa render."
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))    

        # exp_str = "index.html?&a=000000000012d687447_55555"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "after replacing wildcard, ulkUrl[a=000000000012d687447_55555]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "https://www.loving.com?ccccc=000000000012d687447_55555"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
       
        # exp_str = "pa_bdrp_process_module:get base64_device_id[ICy5YqxZB1uWSwcVLSNLcA]" \
        #           " md5_device_id[202CB962AC59075B964B07152D234B70] from td"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "after replacing wildcard, ori_landing_url[https://www.loving.com?ccccc=000000000012d687447_55555]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "after replacing wildcard, url[https://www.loving.com?ccccc=000000000012d687447_55555]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # exp_str = "after replacing wildcard, video_target_rcv_url"\
        #     "[https://www.loving.com?ccccc=000000000012d687447_55555]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
