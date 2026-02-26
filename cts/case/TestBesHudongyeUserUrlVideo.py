#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: liyan73
@copyright: Baidu Inc
@date: 2023.05.31
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesHudongyeUserUrl(FeedAsCase):
    """
    test bes hudongye user url
    """

    OWNER = "liyan73"
    RESTART = False
    quick = []
    slow = []
    daily = []
    ignorelist = ["ALL"] # TODO: need fix

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        confdict = {
                    "DYNC_use_adrest":"1",
                    "DYNC_adrest_log":"1",
                    "DYNC_bes_hudongye_v1":"1",
                    "DYNC_bes_hudongye_video_v2":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:"\
                "IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "request_time":12345678
        }

        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=adv_mt_json_process]"
                ".style_strategy_desc[strategy_name=general_mt_process].style_plugin_desc[plugin_name=set_c2s_status]"
                ".alive", "1")
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=adv_mt_json_process]"
                ".style_strategy_desc[strategy_name=general_mt_process]"
                ".style_plugin_desc[plugin_name=hudongye_url_process]"
                ".alive", "1")

    def test_bes_hudongye_user_url_dict_video(self):
        """test_bes_hudongye_user_url_dict_video"""

        confdict = {
                "DYNC_enable_dmp_raw_data_list_parse": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "pc_bes_dmp_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
        "style_strategy_desc[strategy_name=truncate]."
        "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        # here
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu_2"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_app_sid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":4,
            "passport":987654421,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C444A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"user_id": 12306, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300, "ad_type": 5001,
                "title":"basketball", "mt_id": 3,
                "target_url":"https://www.baidu.com?fid=11",
                "mt_json": "{'title':'basketball','brand':'弘成学历机构',"
                "'video_target_rcv_url':'',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}],'reserved':{'siteid':666888, 'isC2s':1}}"},
                {"user_id": 12306, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300, "ad_type": 5001,
                "title":"basketball", "mt_id": 16515,
                "target_url":"https://www.baidu.com?fid=11",
                "mt_json": "{'title':'basketball','user_name':'燕之屋官方旗舰店','brand':'弘成学历机构',"
                "'video_target_rcv_url':'',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}],'reserved':{'siteid':666888, 'isC2s':1}}"},
                {"user_id": 12306, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300, "ad_type": 5001,
                "title":"basketball", "mt_id": 16515,
                "target_url":"https://www.baidu.com?fid=11",
                "mt_json": "{'title':'basketball','user_name':'燕之屋官方旗舰店','brand':'弘成学历机构',"
                "'video_target_rcv_url':'',"
                "'url':'http://m.zh?appKey=bf1089b00&appEntrance=20&useid=47605154&aid=604286010397&bd_vid=Pj63n1Wb',"
                "'pictures':[{'image':'60.jpg'}],'reserved':{'siteid':666888, 'isC2s':1}}"},
                {"user_id": 2222, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 5, "bid": 300, "ad_type": 5001,
                "title":"basketball", "mt_id": 16518,
                "target_url":"https://www.baidu.com?fid=11",
                "mt_json": "{'title':'basketball','user_name':'燕之屋官方旗舰店','brand':'弘成学历机构',"
                "'video_target_rcv_url':'https://aisite.com?fid=1256',"
                "'url':'http://m.zh?appKey=bf1089b00&appEntrance=20&useid=47605154&aid=604286010397&bd_vid=Pj63n1Wb',"
                "'pictures':[{'image':'60.jpg'}],'reserved':{'siteid':666888, 'isC2s':1}}"},
                {"user_id": 3333, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 6, "bid": 300, "ad_type": 5001,
                "title":"basketball", "mt_id": 16532,
                "target_url":"https://www.baidu.com?fid=11",
                "mt_json": "{'title':'basketball','user_name':'燕之屋官方旗舰店','brand':'弘成学历机构',"
                "'video_target_rcv_url':'https://aisite.com?fid=1256',"
                "'url':'http://m.zh?appKey=bf1089b00&appEntrance=20&useid=47605154&aid=604286010397&bd_vid=Pj63n1Wb',"
                "'pictures':[{'image':'60.jpg'}],'reserved':{'siteid':666888, 'isC2s':1}}"},
                {"user_id": 1111, "plan_id": 2222, "unit_id": 3333, "winfo_id": 4444,
                "idea_id": 5555, "bid": 500, "ad_type": 5001,
                "title":"basketball", "mt_id": 16513,
                "target_url":"https://www.baidu.com?fid=11",
                "mt_json": "{'title':'basketball','user_name':'燕之屋官方旗舰店','brand':'弘成学历机构',"
                "'video_target_rcv_url':'',"
                "'url':'http://m.zh?appKey=bf1089b00&appEntrance=20','pictures':[{'image':'60.jpg'}],"
                "'reserved':{'siteid':666888, 'isC2s':1}}"}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        bes_hudongye_dict = BesHudongyeDict()
        bes_hudongye_dict.append(**{"cmatch":713, "app_sid":"713_app_sid", "tu":"713_tu"})
        bes_hudongye_dict.append(**{"cmatch":908, "app_sid":"908_app_sid", "tu":"908_tu"})
        bes_hudongye_dict.append(**{"cmatch":713, "app_sid":"713_app_sid", "tu":"*"})
        bes_hudongye_dict.append(**{"cmatch":700, "app_sid":"*", "tu":"*"})
        self.t.feedas.setReloadFile(BesHudongyeDict, bes_hudongye_dict)
        # here
        bes_hudongye_user_url_dict = BesHudongyeUserUrlDict()
        bes_hudongye_user_url_dict.append(**{"user_id":12306, "mt_id":16515,
                "hudongye_url":"https://cpu.baidu.com/activity/mid", "picture_url":"https://5a15551.png",
                "title":"test_title_1", "brand":"test_brand_1", 
                "video_url":"http://123.com", "hudongye_trade":"2020"})
        bes_hudongye_user_url_dict.append(**{"user_id":1111, "mt_id":16513, 
                "hudongye_url":"https://cpu.baidu.com/activity/mid", "picture_url":"https://2222.png", 
                "title":"test_title_2", "brand":"test_brand_2", 
                "video_url":"http://123.com", "hudongye_trade":"2020"})
        bes_hudongye_user_url_dict.append(**{"user_id":11, "mt_id":16513, 
                "hudongye_url":"https://cpu.baidu.com/activity/mid", "picture_url":"https://3333.png", 
                "title":"test_title_3", "brand":"test_brand_3", 
                "video_url":"http://123.com", "hudongye_trade":"2020"})
        bes_hudongye_user_url_dict.append(**{"user_id":3333, "mt_id":16532, 
                "hudongye_url":"https://cpu.baidu.com/activity/mid", "picture_url":"https://4444.png", 
                "title":"test_title_4", "brand":"test_brand_4", 
                "video_url":"http://456.com", "hudongye_trade":"0"})
        bes_hudongye_user_url_dict.append(**{"user_id":2222, "mt_id":16518, 
                "hudongye_url":"https://cpu.baidu.com/activity/mid", "picture_url":"https://5555.png", 
                "title":"test_title_5", "brand":"test_brand_5", 
                "video_url":"http://789.com", "hudongye_trade":"2"})
        self.t.feedas.setReloadFile(BesHudongyeUserUrlDict, bes_hudongye_user_url_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "userid[3333], mt_id[16532], before "
        "replace video_target_rcv_url [https://www.baidu.com?fid=11]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "userid[3333], mt_id[16532], after replace ori_video_target_rcv_url "
        "[https://cpu.baidu.com/activity/mid?fid=11&trade=0&realOrigin=https%3A%2F%2Fwww.baidu.com]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
