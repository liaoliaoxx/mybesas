#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author:liuao04
@copyright: Baidu Inc
@date: 2021.08.10
"""
from lib.feedasmodule.feedas_import import *
import time
class TestOcpxEplay(FeedAsCase):
    """
    bes trade tu strategy case
    """
    OWNER = "liuao04"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    def setUp(self):
        """set up"""

        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                             '{"key": "fenrun_1092", "value_list":[' \
                             '{"key":"tu","value":"1092_tu"},' \
                             '{"key":"app_sid","value":"1092_appsid"}]}]}'

        confdict = {
            "src_num":1,
            "src_id_0":1092,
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

        # set feedbs
        feedbsdata = FeedAsFeedProxyStubData()
        update = [
                {"idea_id":111999, "unit_id":111888, "plan_id":11, "user_id":111777, "winfo_id":1231, "bid":100,
                   "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":10000, "trans_type":4, "trans_form":1,
                   "pay_type":1, "mt_json":"{'title':'zhenaihunajie','brand':'zhenai', 'duration':15, 'desc':'desc',"
                   "'reserved':{'naUrlGenerationType':1,'usePublic':1,'videoid':951788},'monitor_url':'',"
                   "'video_target_rcv_url':'','poster':'google.com','exposure_url':null,"
                   "'url':'http://m.zhenai.com/from.do','user_portrait':'www2.jpg',"
                   "'video_url':'http://fcvbjbcebos.baidu.com/41b612dac6e71375e5c97e301dcca941.mp4',"
                   "'isSmartUrl':false,'videoid':951788,"
                   "'pictures':[{'image':'http://bj.bcebos.com/fc-feed/0/pic/27a675409859dfcb59f4e48959cbd6b7.jpg'}]}"},
                {"idea_id":222999, "unit_id":222888, "plan_id":22, "user_id":222777, "winfo_id":1232, "bid":200,
                   "ad_type":4, "bid_type":3, "ocpc_level":2, "ocpc_bid":10000, "trans_type":4, "trans_form":4,
                   "pay_type":2, "mt_json":"{'title':'zhenaihunajie','brand':'zhenai', 'duration':15, 'desc':'desc',"
                   "'reserved':{'naUrlGenerationType':1,'usePublic':1,'videoid':951788},'monitor_url':'',"
                   "'video_target_rcv_url':'','poster':'google.com','exposure_url':null,"
                   "'url':'http://m.zhenai.com/from.do','user_portrait':'www2.jpg',"
                   "'video_url':'http://fcvbjbcebos.baidu.com/41b612dac6e71375e5c97e301dcca941.mp4',"
                   "'isSmartUrl':false,'videoid':951788,"
                   "'pictures':[{'image':'http://bj.bcebos.com/fc-feed/0/pic/27a675409859dfcb59f4e48959cbd6b7.jpg'}]}"},
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1092].gid", 1)
        self.t.feedas.ModifyConfByCfmod("feed_src_info",
                                        "feed_src_conf[src_id=1092].as_truncate_num", 1000)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1092].product_type", "5")

        # conf/strategy_plugin.conf中观察策略插件的参数
        # 插件用于设置 multi_truncate_num 使后期PostModule的multiadvlist_pv_truncate截断判断通过
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                                        "src_id_conf[src_id=1092]."
                                        "stra_desc[name=truncate]."
                                        "plugin_desc[plugin_name=default_show_control]"
                                        ".alive", 1)

        confdict = {
        }
        self.t.feedas.setConfsValue("switches", **confdict)

    def testBesTradeTuBidRatio(self):
        """testBesTradeTuBidRatio"""

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=smart_bid]"
                                                           ".plugin_desc[plugin_name=bes_trade_tu_bid_ratio].alive", 1)

        bes_app_tu_white_list = BesTradeTuBidRatio()
        bes_app_tu_white_list.append(**{
            "cmatch": "545", 
            "app_sid": "1092_appsid", 
            "tu": "1092_tu", 
            "unitid": "111888", 
            "bid_adjust_coe": "2"
        })
        self.t.feedas.setReloadFile(BesTradeTuBidRatio, bes_app_tu_white_list)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "bes_trade_tu_bid_ratio, cmatch[545] app_sid[1092_appsid] tu[1092_tu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[111999], unit[111888], bid_adjust_coe[2.00], ori_bid[100], bid[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testBesAppTuFilter(self):
        """ test bes_app_tu_filter """
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=filter]"
                                                           ".plugin_desc[plugin_name=bes_app_tu_filter].alive", 1)


        bes_trade_user_white_list = BesTradeUserWhiteList()
        bes_trade_user_white_list.append(**{
            "unitid": "111888",
        })
        bes_trade_user_white_list.append(**{
            "unitid": "222888",
        })
        self.t.feedas.setReloadFile(BesTradeUserWhiteList, bes_trade_user_white_list)

        bes_app_tu_white_list = BesAppTuWhiteList()
        bes_app_tu_white_list.append(**{
            "cmatch": "545", 
            "app_sid": "1092_appsid", 
            "tu": "1092_tu", 
            "unitid": "111889",
        })
        bes_app_tu_white_list.append(**{
            "cmatch": "545", 
            "app_sid": "1092_appsid", 
            "tu": "1092_tu", 
            "unitid": "222889",
        })
        self.t.feedas.setReloadFile(BesAppTuWhiteList, bes_app_tu_white_list)

        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "bes_app_tu_filter, cmatch[545] app_sid[1092_appsid] tu[1092_tu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_app_tu_filter adv[111999] unitid[111888] cmatch[545] app_sid[1092_appsid] "
        "tu[1092_tu] not hit the bes_app_tu_white_list"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_app_tu_filter adv[222999] unitid[222888] cmatch[545] app_sid[1092_appsid] "
        "tu[1092_tu] not hit the bes_app_tu_white_list"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
