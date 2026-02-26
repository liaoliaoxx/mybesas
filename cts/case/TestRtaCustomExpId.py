#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: keshuai
@copyright: Baidu Inc
@date: 2023.11.16
"""
from lib.feedasmodule.feedas_import import *
import time

class TestCustomExpId(FeedAsCase):
    """
    test custom exp id
    """
    OWNER = "keshuai"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ["testCustomExpId"] # TODO: need fix

    def setUp(self):
        """common config"""
        pass

    def testCustomExpId(self):
        """test rta custom expid"""

        confdict = {
                "DYNC_wildcard_url_encode": 1,
                "DYNC_enable_custom_exp_id": 1, 
                "DYNC_replace_prodcut_id_in_monitor_url": 1,
                "DYNC_enable_duxiaodian_order_optimize": 1, 
                "DYNC_enable_repalce_monitor_url_bookid": 1, 
                "DYNC_enable_repalce_monitor_url_pt": 1, 
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        # set proxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{ "unit_id": 111, "user_id":111, "winfo_id": 111, "plan_id": 111,
            "bid": 300, "idea_id": 111, "bid_type": 3, "rta_custom_exp_id": 1,
            "general_trans_info":{"cold_hot_adv_sortq": 12.34, 
                                "project_id":123,
            "product_ids":"18273891,8271398723,2837198237,7319273981"},
            "mt_json": "{'title':'test_title', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'apk_name':'ss.baidu.com', \
                        'monitor_url':'https://wcp.taobao.com/adstrack/track.json?channel=2200803434111&taskId=32768&app=1&action=2&idfa={{IDFA}}&imeiMd5={{IMEI_MD5}}&ip={{IP}}&ua={{UA}}&userid={{USER_ID}}&adid={{PLAN_ID}}&cid={{IDEA_ID}}&outerid={{PRODUCT_ID}}&outerid_mz=__PRODUCT_ID__&clickId={{CLICK_ID}}&callbackUrl={{CALLBACK_URL}}&advertiserId={{USER_ID}}&requestId={{CLICK_ID}}&oaid={{OAID}}&androidIdMd5={{ANDROID_ID_MD5}}&macMd5=__MAC__&mac1Md5={{MAC_MD5}}&timestamp={{TS}}&adAgent=tb_xinpuhulian&pass_through=1-2-0-0-0-7111948647381601280&rtaId=__SID__&bookid=123456&sign={{SIGN}}&groupId={{UNIT_ID}}&akey=NDEyNzMwNzY=', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}",
            }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "proxy adv[111] get rta_custom_exp_id[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "fill url map rta_custom_exp_id[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv user[111] set asplog rta_custom_exp_id[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "fill url map product_id[18273891]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "repalce bookid get url:.*bookid=000000&"
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        
        exp_str = "repalce pass_through get url:.*pass_through=0-0-0-0-0-0000000000000000000&"
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

    def testProductOuterId(self):
        """testProductOuterId"""

        confdict = {
                "DYNC_wildcard_url_encode": 1,
                "DYNC_enable_custom_exp_id": 1, 
                "DYNC_replace_prodcut_id_in_monitor_url": 1,
                "DYNC_enable_duxiaodian_order_optimize": 1, 
                "DYNC_enable_repalce_monitor_url_bookid": 1, 
                "DYNC_enable_replace_url_outerid": 1, 
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        # set proxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{ "unit_id": 111, "user_id":111, "winfo_id": 111, "plan_id": 111,
            "bid": 300, "idea_id": 111, "bid_type": 3, "rta_custom_exp_id": 1,
            "general_trans_info":{"cold_hot_adv_sortq": 12.34, 
                                "project_id":123,
                                 "product_outerid": "taobaobaobao",
            "product_ids":"18273891,8271398723,2837198237,7319273981"},
            "mt_json": "{'title':'test_title', \
                        'brand':'jindong','desc':'test_desc', \
                        'videoid':'66666',\
                        'apk_name':'ss.baidu.com', \
                        'monitor_url':'https://wcp.taobao.com/adstrack/track.json?channel=2200803434111&taskId=32768&app=1&action=2&idfa={{IDFA}}&imeiMd5={{IMEI_MD5}}&ip={{IP}}&ua={{UA}}&userid={{USER_ID}}&adid={{PLAN_ID}}&cid={{IDEA_ID}}&outerid={{OUTER_ID}}&outerid_mz=__OUTER_ID__&clickId={{CLICK_ID}}&callbackUrl={{CALLBACK_URL}}&advertiserId={{USER_ID}}&requestId={{CLICK_ID}}&oaid={{OAID}}&androidIdMd5={{ANDROID_ID_MD5}}&macMd5=__MAC__&mac1Md5={{MAC_MD5}}&timestamp={{TS}}&adAgent=tb_xinpuhulian&pass_through=1-2-0-0-0-7111948647381601280&rtaId=__SID__&bookid=123456&sign={{SIGN}}&groupId={{UNIT_ID}}&akey=NDEyNzMwNzY=', \
                        'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914', \
                        'pictures':[{'image':'http://bj.example.com/fc-feed/1/pic/13b54b809ee44f7d64ffaf8e59d52861.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}, \
                        {'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}",
            }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "feedproxy get product_outerid[taobaobaobao]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "fill url map outerid[taobaobaobao]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
