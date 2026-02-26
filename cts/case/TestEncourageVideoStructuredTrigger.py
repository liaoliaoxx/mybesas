# -*- coding: gbk -*-
"""
@author: hubinfeng
@copyright: Baidu Inc
@date: 2018.09.19
"""
from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue
import time

class TestEncourageVideoStructuredTrigger(FeedAsCase):
    """
     test EncourageVideoStructuredTrigger
    """
    OWNER = "hubinfeng"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},'\
                '{"key":"app_sid", "value":"123abc"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1301", "value_list":[' \
                    '{"key":"wi","value":"1301_wi"},' \
                    '{"key":"fn","value":"1301_fn"},' \
                    '{"key":"ctk","value":"1301_ctk"},' \
                    '{"key":"tu","value":"1301_tu"},' \
                    '{"key":"adclass", "value":"1301_adclass"},' \
                    '{"key":"tm","value":"1301_tm"},' \
                    '{"key":"acid","value":"1301_acid"},' \
                    '{"key":"sdk_v","value":"1301_sdkv"},' \
                    '{"key":"ssp","value":"1301_ssp"},' \
                    '{"key":"ch","value":"1301_ch"},' \
                    '{"key":"nttp","value":"1301_nttp"},' \
                    '{"key":"app_sid","value":"123abc"},'\
                    '{"key":"td","value":"1301_td"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        confdict = {
            "DYNC_notice_add_tu_appsid_fix": "1",
        }
        self.t.feedas.InsertConfByCfmod("global_params", "encourage_video_structured_srcids", 1301)
        self.t.feedas.setConfsValue("switches", **confdict)

    def testEncourageVideoStructuredTrigger(self):
        """测试 TestEncourageVideoStructuredTrigger"""

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 300,
                "title":"篮球", "mt_id": 3, 
                "mt_json": "{'title':'篮球','brand':'弘成学历机构-哈里魔法科学-3-3-4',"
                "'url':'http://m.zh','pictures':[{'image':'60.jpg'}]}"},
                ]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata) 

        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        # 请求解析 
        exp_str = "encourage_video_structured appsid[123abc]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "app_sid[123abc] is found in encourage_video_structured_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
