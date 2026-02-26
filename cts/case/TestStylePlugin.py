#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: zhangshijing01
@copyright: Baidu Inc
@date: 2020.03.09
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
    OWNER = "zhangshijing01"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['test_bdvid_attribute']

    def setUp(self):
        """common configuration can be written here"""

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": '{"data_type":"feedas","trans_info_list":'\
                    '[{"key":"android_id","value":"test_android_id"},'\
                    '{"key":"device_id","value":"12345678901234567890123456789012"},'\
                    '{"key":"os_version","value":"7.4.1"},{"key":"mobile_model","value":"MHA-AL00"}]}',
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # switches
        confdict = {
            "DYNC_enable_uas":"1",
            "DYNC_enable_intentservice":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_intentservice", "yes")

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


    def test_process_pc_bes_get_gif_func(self):
        """test_process_pc_bes_get_gif_func"""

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

        pc_bes_gif_pic_dict = PcBesGifPicDict()
        pc_bes_gif_pic_dict.append(**{"ideaid":123456, "url":"https://www.baidu.com"})
        self.t.feedas.setReloadFile(PcBesGifPicDict, pc_bes_gif_pic_dict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 123456, "bid": 300,
                "title":"basketball", "mt_id": 16570,
                "mt_json": "{'title':'basketball','brand':'3-4',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "process_pc_bes_get_gif_func target_url[https://www.baidu.com] mt is [16570]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before replace: the image url[60.jpg]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after replace: the image url[https://www.baidu.com]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bes_userid_apk_name(self):
        """test_bes_userid_apk_name"""

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 32053449, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'width':370, 'height':245, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        confdict = {
                "src_num":1,
                "src_id_0":1251,
                "req_num_0":3,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"fenrun_1251\", \"value_list\":["
                "{\"key\": \"app_sid\", \"value\": \"ffb03d14\"}]},"
                "{\"key\":\"min_cpm\", \"value\":\"50\"}]}",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
                }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1251)

        self.t.feedas.ModifyConfByCfmod("feed_src_info",
                "feed_src_conf[src_id=1251].as_truncate_num", 7)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                "show_src_exp_conf[src_id=1251].exper[exper_id=0].truncate_num", \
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
                "src_id_conf[src_id=1251].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", \
                1)

        confdict = {"DYNC_feedproxy_switch":"1", 
                "DYNC_add_new_download_url":"1",
                "DYNC_enable_as_fill_apk_name":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "apk_name is null and as fill"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_userid_apk_name find userid"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "BesUseridApkNameDict user_id[32053449], app_sid[ffb03d14], apk_name[com.taobao.taobao]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_bdvid_attribute(self):
        """test_bdvid_attribute"""

        confdict = {
            "DYNC_enable_bdvid_append": "1",
            "DYNC_enable_clickid_rewrite":"1",
            "DYNC_enable_yacl_common_parser":"1",
            "DYNC_enable_bd_vid_v2_update":"1",
            "DYNC_fix_post_process_latency":"1",
            "DYNC_enable_deeplink_wildcard":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params",
                "adv_wildcards", "{{IDEA_ID}},{{BD_VID}},__BD_VID__")

        bdvid_append_dict = BdvidAppendDict()
        bdvid_append_dict.append(**{"user_id":"123"})
        self.t.feedas.setReloadFile(BdvidAppendDict, bdvid_append_dict)

        clickid_rewrite_dict = ClickidRewriteDict()
        clickid_rewrite_dict.append(**{"user_id":"123"})
        clickid_rewrite_dict.append(**{"user_id":"789"})
        self.t.feedas.setReloadFile(ClickidRewriteDict, clickid_rewrite_dict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
                {"user_id": 123, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":1233, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.baidu.com", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638', \
                'na_url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 456, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "idea_id":4566, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.baidu.com", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", \
                'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638&bd_vid=__BD_VID__', \
                'na_url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638&bd_vid=__BD_VID__', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 789, "plan_id": 5, "unit_id": 5, "winfo_id": 5, "idea_id":7899, \
                        "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.baidu.com", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", \
                'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "url adv[1233] before append url[https://rg.mbd.baidu.com/8dc46o4?f=cp&"\
                "u=9bb399c403c84638"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "url adv[1233] after append url[https://rg.mbd.baidu.com/8dc46o4?"\
                "f=cp&u=9bb399c403c84638&bd_vid=__BD_VID__"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "na url adv[1233] before append url[https://rg.mbd.baidu.com/8dc46o4?"\
                "f=cp&u=9bb399c403c84638"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "na url adv[1233] after append url[https://rg.mbd.baidu.com/8dc46o4?"\
                "f=cp&u=9bb399c403c84638&bd_vid=__BD_VID__"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "url adv[4566] before append url[https://rg.mbd.baidu.com/8dc46o4?"\
                "f=cp&u=9bb399c403c84638&bd_vid=__BD_VID__"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "url adv[4566] after append url[https://rg.mbd.baidu.com/8dc46o4?"\
                "f=cp&u=9bb399c403c84638&bd_vid=__BD_VID__"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "url adv[7899] before append url[https://rg.mbd.baidu.com/8dc46o4?"\
                "f=cp&u=9bb399c403c84638"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "url adv[7899] after append url[https://rg.mbd.baidu.com/8dc46o4?"\
                "f=cp&u=9bb399c403c84638"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "als clickid rewrite adv[1233] id"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_delete_wildcard_url(self):
        """test_delete_wildcard_url"""

        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                     "wnettype:2;ua:hewu_ua_11;" \
                     "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                     "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1251)

        self.t.feedas.ModifyConfByCfmod("feed_src_info",
                "feed_src_conf[src_id=1251].as_truncate_num", 7)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                "show_src_exp_conf[src_id=1251].exper[exper_id=0].truncate_num", \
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
                "src_id_conf[src_id=1251].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", \
                1)

        confdict = {
            "DYNC_enable_bdvid_append": "1",
            "DYNC_enable_clickid_rewrite":"1",
            "DYNC_enable_yacl_common_parser":"1",
            "DYNC_enable_bd_vid_v2_update":"1",
            "DYNC_fix_post_process_latency":"1",
            "DYNC_enable_deeplink_wildcard":"1",
            "DYNC_enable_delete_wildcard_url":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params",
                "adv_wildcards", "{{IDEA_ID}},{{BD_VID}},__BD_VID__")

        bdvid_append_dict = BdvidAppendDict()
        bdvid_append_dict.append(**{"user_id":"123"})
        self.t.feedas.setReloadFile(BdvidAppendDict, bdvid_append_dict)

        clickid_rewrite_dict = ClickidRewriteDict()
        clickid_rewrite_dict.append(**{"user_id":"123"})
        clickid_rewrite_dict.append(**{"user_id":"789"})
        self.t.feedas.setReloadFile(ClickidRewriteDict, clickid_rewrite_dict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
                {"user_id": 123, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":1233, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.baidu.com", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638', \
                'na_url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638__deeplinkurl={{DEEPLINK_BACKURL}}__deeplink_backtext={{DEEPLINK_BACKTEXT}}', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 456, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "idea_id":4566, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.baidu.com", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", \
                'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638&bd_vid=__BD_VID__', \
                'na_url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638&deeplink_appname={{DEEPLINK_APPNAME}}&bd_vid=__BD_VID__', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 789, "plan_id": 5, "unit_id": 5, "winfo_id": 5, "idea_id":7899, \
                        "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.baidu.com", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", \
                'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "before wildcard deleted, na_url[https://rg.mbd.baidu.com/8dc46o4?" \
                "f=cp&u=9bb399c403c84638__deeplinkurl={{DEEPLINK_BACKURL}}__deeplink_backtext={{DEEPLINK_BACKTEXT}}"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "before wildcard deleted, na_url[https://rg.mbd.baidu.com/8dc46o4?" \
                "f=cp&u=9bb399c403c84638&deeplink_appname={{DEEPLINK_APPNAME}}"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "after wildcard deleted, na_url[https://rg.mbd.baidu.com/8dc46o4?" \
                "f=cp&u=9bb399c403c84638__deeplinkurl=__deeplink_backtext="
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "after wildcard deleted, na_url[https://rg.mbd.baidu.com/8dc46o4?" \
               "f=cp&u=9bb399c403c84638&deeplink_appname="
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_delete_wildcard_ulk(self):
        """test_delete_wildcard_ulk"""

        confdict = {
            "src_num":1,
            "src_id_0":1251,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                     "wnettype:2;ua:hewu_ua_11;" \
                     "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                     "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1251)

        self.t.feedas.ModifyConfByCfmod("feed_src_info",
                "feed_src_conf[src_id=1251].as_truncate_num", 7)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                "show_src_exp_conf[src_id=1251].exper[exper_id=0].truncate_num", \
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
                "src_id_conf[src_id=1251].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", \
                1)

        confdict = {
            "DYNC_enable_bdvid_append": "1",
            "DYNC_enable_clickid_rewrite":"1",
            "DYNC_enable_yacl_common_parser":"1",
            "DYNC_enable_bd_vid_v2_update":"1",
            "DYNC_fix_post_process_latency":"1",
            "DYNC_enable_deeplink_wildcard":"1",
            "DYNC_enable_delete_wildcard_url":"1",
            "DYNC_enable_delete_wildcard_ulk":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params",
                "adv_wildcards", "{{IDEA_ID}},{{BD_VID}},__BD_VID__")

        bdvid_append_dict = BdvidAppendDict()
        bdvid_append_dict.append(**{"user_id":"123"})
        self.t.feedas.setReloadFile(BdvidAppendDict, bdvid_append_dict)

        clickid_rewrite_dict = ClickidRewriteDict()
        clickid_rewrite_dict.append(**{"user_id":"123"})
        clickid_rewrite_dict.append(**{"user_id":"789"})
        self.t.feedas.setReloadFile(ClickidRewriteDict, clickid_rewrite_dict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
                {"user_id": 123, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":1233, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.baidu.com", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638', \
                'na_url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638__deeplinkurl={{DEEPLINK_BACKURL}}__deeplink_backtext={{DEEPLINK_BACKTEXT}}', \
                'ulkUrl':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638__deeplinkurl={{DEEPLINK_BACKURL}}__deeplink_backtext={{DEEPLINK_BACKTEXT}}', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 456, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "idea_id":4566, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.baidu.com", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", \
                'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638&bd_vid=__BD_VID__', \
                'na_url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638&deeplink_appname={{DEEPLINK_APPNAME}}&bd_vid=__BD_VID__', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 789, "plan_id": 5, "unit_id": 5, "winfo_id": 5, "idea_id":7899, \
                        "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.baidu.com", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", \
                'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "before wildcard deleted, ulkUrl[https://rg.mbd.baidu.com/8dc46o4?" \
                "f=cp&u=9bb399c403c84638__deeplinkurl={{DEEPLINK_BACKURL}}__deeplink_backtext={{DEEPLINK_BACKTEXT}}"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "after wildcard deleted, ulkUrl[https://rg.mbd.baidu.com/8dc46o4?" \
                "f=cp&u=9bb399c403c84638__deeplinkurl=__deeplink_backtext="
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_ostype_wildcard_replace(self):
        """test_ostype_wildcard_replace"""
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_wildcards_add_os_type", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_deeplink_wildcard", 1)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [
                {"user_id": 123, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":1233, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://www.baidu.com", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'https://rg.mbd.baidu.com/8dc46o4?os1=__OS_TYPE__&os2={{OS_TYPE}}&osv1=__OS_VERSION__&osv2={{OS_VERSION}}', \
                'na_url':'https://rg.mbd.baidu.com/8dc46o4?os1=__OS_TYPE__&os2={{OS_TYPE}}&osv1=__OS_VERSION__&osv2={{OS_VERSION}}', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "after replacing wildcard, url[https://rg.mbd.baidu.com/8dc46o4?os1=1&os2=1&osv1=7.4.1&osv2=7.4.1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after replacing wildcard, na_url[https://rg.mbd.baidu.com/8dc46o4?os1=1&os2=1&osv1=7.4.1&osv2=7.4.1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
