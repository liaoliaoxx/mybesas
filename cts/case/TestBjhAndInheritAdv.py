#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: liuxupeng02
@copyright: Baidu Inc
@date: 2023.01.16
"""
import time
from lib.feedasmodule.feedas_import import FeedAsCase
from lib.feedasmodule.feedas_import import idea_ctrq
from lib.feedasmodule.feedas_import import FeedAsAdrestStubData
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
from lib.feedasmodule.feedas_import import FeedAsFeedProxyStubData
from lib.feedasmodule.feedas_import import AssertTrue

class TestBjhAndInheritAdv(FeedAsCase):
    """
    TestBjhAdv
    """
    OWNER = "liuxupeng02"
    RESTART = False
    quick = []
    slow = []
    daily = []
    ignorelist = ["ALL"] # TODO: need fix

    def setUp(self):
        """公用配置等可在这里写"""

        # set switches
        confdict = {
            "DYNC_enable_inherit_info": "1",
            "DYNC_enable_inherit_info_to_afd": "1",
            "DYNC_enable_inherit_info_to_kfield": "1",
            "DYNC_eshop_tongtou_log_print": "1",
            }
        self.t.feedas.setConfsValue("switches", **confdict)

        confdict = {
            "src_num": 1,
            "src_id_0": 1092,
            "req_num_0": 3,
            "passport": 987654321,
            "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data": "{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                '{"key":"refresh_state","value":"3"},'
                '{"key":"refresh_count","value":"5"}'
            "]}",
            "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;" + \
                    "wnettype:4;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;" + \
                    "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

    def test_bjh_and_inherit_adv_log(self):
        """test_bjh_and_inherit_adv_log"""
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id": 11111, "unit_id": 12344, "plan_id": 44, "user_id": 4111, "bid": 4000, \
                "com_idea_id": 11111, "ad_type": 4, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 100, \
                "mt_id": 16518, "target_url": "https://www.loving-2.com", "trans_type": 3, \
                "pay_type": 1, "general_trans_info":{"bjh_nid": 11111, "etrade": 4, "thread_id": 1111, \
                "inherit_status": 1}},
                    {"idea_id": 22222, "unit_id": 123442, "plan_id": 442, "user_id": 41112, "bid": 4000, \
                "com_idea_id": 22222, "ad_type": 4, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 100, \
                "mt_id": 16518, "target_url": "https://www.loving-2.com?roomid=123&456", "trans_type": 4, \
                "pay_type": 2, "general_trans_info":{"bjh_nid": 22222, "etrade": 4, "thread_id": 2222, \
                "inherit_status": 2}},
                    {"idea_id": 33333, "unit_id": 123449, "plan_id": 449, "user_id": 41119, "bid": 4000, \
                "com_idea_id": 33333, "ad_type": 4, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 100, \
                "mt_id": 16532, "target_url": "https://www.loving-2.com?abc=123&456", "trans_type": 89, \
                "pay_type": 1, "general_trans_info":{"bjh_nid": 33333, "etrade": 4, "thread_id": 3333, \
                "inherit_status": 3}},
                    {"idea_id": 44444, "unit_id": 1234429, "plan_id": 4429, "user_id": 41119, "bid": 4000, \
                "com_idea_id": 44444, "ad_type": 4, "bid_type": 3, "ocpc_level": 2, "ocpc_bid": 100, \
                "mt_id": 16532, "target_url": "https://www.loving-2.com?roomid=456", "trans_type": 89, \
                "pay_type": 1}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_logs = [
                "adv ideaid:11111 get inherit_status:1.",
                "adv:33333 kfield add inherit_status:3.",
                "adv:33333 kfield add inheritor_state:0.",
                ]
        for exp_log in exp_logs:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_log))
            
