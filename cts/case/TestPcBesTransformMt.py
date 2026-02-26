#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: weizichao
@copyright: Baidu Inc
@date: 2020.06.16
"""

from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue, AssertFalse
from lib.feedasmodule.feedas_import import BesPicImageTypeDict
from lib.feedasmodule.feedas_import import BesTuImageTypeDict
from lib.feedasmodule.feedas_import import PcBesTransformMtWH
from lib.feedasmodule.feedas_import import BesMtTransformTuBlackDict
from lib.feedasmodule.feedas_import import FeedAsXboxStubData

class TestPcBesTransformMt(FeedAsCase):
    """
    bes pc mt transform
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
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
			"general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
			    "{\"key\":\"fc_mt_whitelist_new\", \"value_list\":["
                "{\"key\":\"mt_whitelist_id_2\", \"value\":\"16515\"},"
			    "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3177\"},"
                            "{\"key\":\"mt_whitelist_id_2\", \"value\":\"3176\"}]},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"240\"},"
                "{\"key\":\"pic_height\", \"value\":\"180\"}]}",
			"shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # switches
        confdict = {
            "DYNC_component_mt":"1",
            "DYNC_bes_mt_transform_xbox":"1",
            "DYNC_magic_is_open":"1",
            "DYNC_pic3_transform_part_flow":"1",
            "DYNC_bes_mt_transform_type_flag":"1",
            "DYNC_bes_mt_transform_xbox_fix":"1",
            "DYNC_bes_vivo_mt_support":"1",
            "DYNC_bes_mt_trans_update":"1",
            "DYNC_bes_pic_size_fix":"1",
            "DYNC_get_pic_size_from_feedbs_res":"1",
            "DYNC_enable_bes_pc_trans":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "bes_mt_transform_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", 5)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=truncate]."
                "plugin_desc[plugin_name=default_show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=bes_mt_transform_prepare].alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=filter]."
                        "plugin_desc[plugin_name=bes_mt_transform_filter].alive", "1")
        pc_bes_transform_mt_w_h = PcBesTransformMtWH()
        pc_bes_transform_mt_w_h.append(**{"src_id":1288, "mt_id":16570, "ratio":100, "image_type":201})
        pc_bes_transform_mt_w_h.append(**{"src_id":1288, "mt_id":16571, "ratio":400, "image_type":202})
        pc_bes_transform_mt_w_h.append(**{"src_id":1288, "mt_id":16571, "ratio":390, "image_type":202})
        self.t.feedas.setReloadFile(PcBesTransformMtWH, pc_bes_transform_mt_w_h)


    def test_bes_mt_trans_for_pc_sig(self):
        """Test mt 16570 for pc"""

        mt_group = "[{'mt':'16570','size_group':[{'width':'90','height':'90'}]}, \
                {'mt':'16571','size_group':[{'width':'1012','height':'253'}]}, \
                {'mt':'16571','size_group':[{'width':'585','height':'146'}]} ]"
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
                "{\"key\":\"pic_width\",\"value\":\"320\"},"
                "{\"key\":\"pic_height\", \"value\":\"210\"}]}" % (mt_group),
	    "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_oppo_mt_support", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_pc_trans", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_mt_mulit_size_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_mt_whitelist_new", "1")

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':16570, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16570, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16570, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16570, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16570, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16570, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        xboxData1 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://pic3-1.jpg", "http://pic3-2.jpg", "http://pic3-3.jpg"],
                "csid":["123"], "image_type":8,
                "mt_id":16570, "posterior_info":"90,90", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://small.jpg"], "csid":["123"], "image_type":8,
                "mt_id":16570, "posterior_info":"90,90", "ext_info":"0"}
        }
        xboxData3 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://big.jpg"], "csid":["123"], "image_type":8,
                "mt_id":16570, "posterior_info":"90,90", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2, xboxData3]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "set bes_pc_transform mt[16570] ratio[100] image_type[201]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "req for pc_bes_mt_wh_transform_type[1024]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [16570] to [16570] and type[22]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pic_width[90], pic_height[90]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_bes_mt_trans_for_pc_big(self):
        """Test mt 16571 for pc"""

        mt_group = "[{'mt':'16571','size_group':[{'width':'1012','height':'253'}]}, \
                {'mt':'16571','size_group':[{'width':'1012','height':'253'}]}, \
                {'mt':'16571','size_group':[{'width':'585','height':'146'}]} ]"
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
                "{\"key\":\"pic_width\",\"value\":\"320\"},"
                "{\"key\":\"pic_height\", \"value\":\"210\"}]}" % (mt_group),
	    "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                    wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                    cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_oppo_mt_support", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_pc_trans", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_mt_mulit_size_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_mt_whitelist_new", "1")

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "pic_transform_flag": 1, 'ori_mt_id':16571, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16571, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16571, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16571, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':16571, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 16571, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        xboxData1 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://pic3-1.jpg", "http://pic3-2.jpg", "http://pic3-3.jpg"],
                "csid":["123"], "image_type":202,
                "mt_id":16571, "posterior_info":"1012,253", "ext_info":"0"}
        }
        xboxData2 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://small.jpg"], "csid":["123"], "image_type":202,
                "mt_id":16570, "posterior_info":"1012,253", "ext_info":"0"}
        }
        xboxData3 = {
            "status":"0",
            "result_status":"0",
            "result":{"url":["http://big.jpg"], "csid":["123"], "image_type":202,
                "mt_id":16570, "posterior_info":"1012,253", "ext_info":"0"}
        }
        mapperdata = FeedAsXboxStubData()
        xboxInfo = [xboxData1, xboxData2, xboxData3]
        mapperdata.setBesMtTransformMaterial_MapperData(len(xboxInfo), xboxInfo)
        self.t.xboxstub.setMapper(mapperdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "set bes_pc_transform mt[16571] ratio[400] image_type[202]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "req for pc_bes_mt_wh_transform_type[1024]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success do_bes_mt_transform from [16571] to [16571] and type[22]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "pic_width[1012], pic_height[253]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
