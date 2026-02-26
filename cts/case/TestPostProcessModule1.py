#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wangxiaoying
@copyright: Baidu Inc
@date: 2016.12.06
"""
from lib.feedasmodule.feedas_import import *
import time
import datetime

class TestPostProcessModuleCase(FeedAsCase):
    """
     post process case
    """
    OWNER = "wangxiaoying"
    RESTART = False
    quick = []
    slow = []
    daily = []
    ignorelist = ["ALL"] # TODO: need fix

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"",
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester",**confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)


    def testKfieldOcTransFrom(self):
        """测试 KfieldOcUseridDict"""

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"",
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:"
                "IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()

        update = [{"user_id": 630152, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, "bid": 300, "trans_form":7,
            "title":"#{手机系统}珍爱网#{学生阶段}婚恋婚介#{星期}交友征婚服务", "desc":"baichuan ads desc", 
                "target_url":"https://www.baidu.com", 
                "show_url":"www.baidu.com",
                "mt_id": 2, "mt_json": "{'title':'#{手机系统}珍爱网#{学生阶段}婚恋#{星期}婚介交友征婚服务','brand':'珍爱网','desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!','url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914','pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[1] add oc=1 for ocpc_xs_api[7]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testFinalMtBlacklist(self):
        """test黑名单兜底过滤"""

        confdict = {
            "DYNC_component_mt": "1",
            "DYNC_feedproxy_switch": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_feedproxy")

        general_trans_data = '{"data_type":"feedas","trans_info_list":['
        general_trans_data += '{"key":"fc_mt_filter_new","value_list":['
        general_trans_data += '{"key":"mt_id_1", "value":"3177"},'
        general_trans_data += '{"key":"mt_id_2", "value":"16511,16530"}'
        general_trans_data += ']}]}'

        req_print = "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
        req_print += "wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;"
        req_print += "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "req_print":req_print,
            "general_trans_data":general_trans_data
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 630152, "plan_id": 1, "unit_id": 1,
            "winfo_id": 1, "idea_id": 1, "bid": 300, "trans_form": 7,
            "title": "#{手机系统}珍爱网#{学生阶段}婚恋婚介#{星期}交友征婚服务",
            "desc": "baichuan ads desc", 
            "target_url":"https://www.baidu.com", 
            "show_url":"www.baidu.com",
            "mt_id": 2, "mt_json": ("{'title':'#{手机系统}珍爱网#{学生阶段}婚恋"
                "#{星期}婚介交友征婚服务','brand':'珍爱网','desc':"
                "'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,"
                "9000万优质会员等你来珍爱网同城相亲!',"
                "'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId"
                "\u003d258914','pictures':[{'image':"
                "'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}")},
        {"user_id": 222, "plan_id": 222, "unit_id": 222,
            "winfo_id": 222, "idea_id": 222, "bid": 300, "trans_form": 7,
            "title": "#{手机系统}珍爱网#{学生阶段}婚恋婚介#{星期}交友征婚服务",
            "desc": "baichuan ads desc", 
            "target_url":"https://www.baidu.com", 
            "show_url":"www.baidu.com",
            "mt_id": 3, "mt_json": ("{'title':'#{手机系统}珍爱网#{学生阶段}婚恋"
                "#{星期}婚介交友征婚服务','brand':'珍爱网','desc':"
                "'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,"
                "9000万优质会员等你来珍爱网同城相亲!',"
                "'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId"
                "\u003d258914','pictures':[{'image':"
                "'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}")}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "aspreq get real component mt filter id:[3177]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq get real component mt filter id:[16511,16530]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[hit_blacklist_mt] adv_mts[3177] hit blacklist_mt[3177]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[final_mt_filter] adv[1] is filtered, hit mt blacklis"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[final_mt_filter] cmatch[545] filter adv[1], mts[3177] ad_type[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[delete_adv] delete adv[1], reason[145]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[hit_blacklist_mt] adv_mts[3176] not hit blacklist_mt[16511,16530]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[hit_blacklist_mt] adv_mts[3176] not hit blacklist_mt"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testFinalMtWhitelist(self):
        """test白名单兜底过滤"""

        confdict = {
            "DYNC_component_mt": "1",
            "DYNC_feedproxy_switch": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_feedproxy")

        general_trans_data = '{"data_type":"feedas","trans_info_list":['
        general_trans_data += '{"key":"fc_mt_whitelist_new","value_list":['
        general_trans_data += '{"key":"mt_id_1", "value":"3177"},'
        general_trans_data += '{"key":"mt_id_2", "value":"16510,16524"}]}]}'

        req_print = "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
        req_print += "wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;"
        req_print += "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "req_print":req_print,
            "general_trans_data":general_trans_data
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1288].product_type", "5")

        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id": 2, \
                "bid": 300, "title":"珍爱网恋", "desc":"love 2 ads desc", 
                "target_url":"https://www.loving.com", "show_url":"www.loving.com",
                "mt_id": 3, "ori_mt_id": 3176,
                "mt_json": "{'title':'珍爱婚恋婚介','brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息!', \
                    'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                    'pictures':[{'image':'http://image4.jpg'},\
                    {'image':'http://image5.jpg'},\
                    {'image':'http://image6.jpg'}]}"},
            {"user_id": 444, "plan_id": 444, "unit_id": 444, "winfo_id": 444, "idea_id": 444, \
                "bid": 300, "title":"珍爱网恋", "desc":"love 2 ads desc", 
                "target_url":"https://www.loving.com", "show_url":"www.loving.com",
                "mt_id": 2, "ori_mt_id": 3177,
                "mt_json": "{'title':'珍爱婚恋婚介','brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息!', \
                    'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                    'pictures':[{'image':'http://image4.jpg'},\
                    {'image':'http://image5.jpg'},\
                    {'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "aspreq get real component mt whitelist id:[3177]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq get real component mt whitelist id:[16510,16524]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[hit_whitelist_mt] adv_mts[3176] not hit whitelist_mt"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[final_mt_filter] adv[2] is filtered, not hit bes white list"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[final_mt_filter] cmatch[700] filter adv[2], mts[3176] ad_type[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[delete_adv] delete adv[2], reason[145]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[hit_whitelist_mt] adv_mts[3177] hit whitelist_mt[3177]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[pack_newstyle_json] adv[444] mt_id[3177]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testFinalJsonFilter(self):
        """test json合法性过滤"""

        confdict = {
            "DYNC_component_mt": "1",
            "DYNC_feedproxy_switch": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_feedproxy")

        req_print = "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
        req_print += "wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;"
        req_print += "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "req_print":req_print,
            "general_trans_data":""
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id": 2, \
                "bid": 300, "title":"珍爱网恋", "desc":"love 2 ads desc", 
                "target_url":"https://www.loving.com", "show_url":"www.loving.com",
                "mt_id": 3, "ori_mt_id": 3176,
                "mt_json": "{'title':'珍爱婚恋婚介','brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息!', \
                    'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914'}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[build_sb_wap_json] invalid json, adv[2] mt_id[3176] ad_type[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[final_mt_filter] cmatch[545] filter adv[2] ad_type[4], invalid json"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[delete_adv] delete adv[2], reason[146]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testFinalMtBlacklistComp(self):
        """test黑名单兜底过滤,带组件样式"""

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1092].stra_desc[name=filter]."
                "plugin_desc[plugin_name=newstyle_mt_filter].alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1092].stra_desc[name=truncate]."
                "plugin_desc[plugin_name=default_show_control].alive", "1")
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
            "show_src_exp_conf[src_id=1092].exper[exper_id=0].newstyle_show_mt_list",
            "16524,16525")
        self.t.feedas.ModifyConfByCfmod("newstyle_show_control",
                "mt_desc[mt_id=3177].newstyle_prioriy", "16524,16525")

        confdict = {
            "DYNC_component_mt": "1",
            "DYNC_feedproxy_switch": "1",
            "DYNC_use_adrest":"1",
            "DYNC_feedproxy_switch":"1",
            "DYNC_cpm_adv_filed_from_bs":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_feedproxy")

        general_trans_data = '{"data_type":"feedas","trans_info_list":['
        general_trans_data += '{"key":"fc_mt_filter_new","value_list":['
        general_trans_data += '{"key":"mt_id_1", "value":"3177,16524,16525"},'
        general_trans_data += '{"key":"mt_id_2", "value":"16511,16530"}'
        general_trans_data += ']}]}'

        req_print = "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
        req_print += "wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;"
        req_print += "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "req_print":req_print,
            "general_trans_data":general_trans_data
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feed adrest stub
        fadata = FeedAsAdrestStubData()
        update_item = [{"nst_items":[
            {"mt_id":16525, "json_id":1, "json":
                "{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}"},
            {"mt_id":16524, "json_id":4, "json":
                "{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}"}]}]
        fadata.setAdRest(len(update_item), update_item)
        self.t.adreststub.setFBData(fadata)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 2, "user_id":18367347, "bid_type": 3, "rank": 4,
            "winfo_id": 18367347, "plan_id": 18367347, "bid": 300,
            "comp_info":[{"comp_json_id":1, "comp_mt_id":16525}, {"comp_json_id":4, "comp_mt_id":16524}],
            "idea_id": 18367347, "unit_id": 18367347, "word_id": 1}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "aspreq get real component mt filter id:[3177,16524,16525]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq get real component mt filter id:[16511,16530]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[hit_blacklist_mt] adv_mts[3177,16524,16525] hit blacklist_mt[3177,16524,16525]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[final_mt_filter] adv[18367347] is filtered, hit mt blacklis"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ("[final_mt_filter] cmatch[545] filter adv[18367347], "
                "mts[3177,16524,16525] ad_type[4]")
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[delete_adv] delete adv[18367347], reason[145]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testKfieldScene(self):
        """测试 KfieldScene"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"scene","value":"1081000810003000"}' \
                ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:"
                "IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()

        update = [{"user_id": 630152, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, "bid": 300, "trans_form":7,
            "title":"#{手机系统}珍爱网#{学生阶段}婚恋婚介#{星期}交友征婚服务", "desc":"baichuan ads desc", 
                "target_url":"https://www.baidu.com", 
                "show_url":"www.baidu.com",
                "mt_id": 2, "mt_json": "{'title':'#{手机系统}珍爱网#{学生阶段}婚恋#{星期}婚介交友征婚服务','brand':'珍爱网','desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!','url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914','pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[1] add scene[1081000810003000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesZhitouUrl(self):
        """测试 BesZhitouUrl"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"fc_mt_whitelist_new","value_list":[{"key":"mt_id_1", "value":"16511"}]},' \
                '{"key":"dev_tp","value":"xiaomi-mi6"}' \
                ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:"
                "IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_bes_related_field", "1")
	self.t.feedas.ModifyConfByCfmod("switches", "DYNC_component_mt", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_zhitou_url", "1")
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")

        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()

        update = [{"user_id": 630152, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, 
            "bid": 300, "trans_form":7,
            "title":"#{手机系统}珍爱网#{学生阶段}婚恋婚介#{星期}交友征婚服务", "desc":"baichuan ads desc", 
                "target_url":"https://www.baidu.com", 
                "show_url":"www.baidu.com",
                "mt_id": 2, 
                "mt_json": "{'title':'#{手机系统}珍爱网#{学生阶段}婚恋#{星期}婚介交友征婚服务',"
                    "'brand':'珍爱网','desc':'珍爱网!','url':'http://m.zhenai.com/',"
                    "'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}],"
                    "'zhitou_url':'market://details?id=com.baidu'}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        zhitou_device_url_dict = ZhitouDeviceUrlDict()
        zhitou_device_url_dict.append(**{"device_brand": "xiaomi", "url_prefix": "mimarket://details?id="})
        self.t.feedas.setReloadFile(ZhitouDeviceUrlDict, zhitou_device_url_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "set zhitou url wildcard [market://details?id=] with [mimarket://details?id=]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "the adv[1], replace zhitou_url[mimarket://details?id=com.baidu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesNoZhitouUrl(self):
        """测试 BesNoZhitouUrl"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"fc_mt_whitelist_new","value_list":[{"key":"mt_id_1", "value":"16511"}]},' \
                '{"key":"dev_tp","value":"meizu-mi6"}' \
                ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":2,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:"
                "IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_bes_related_field", "1")
	self.t.feedas.ModifyConfByCfmod("switches", "DYNC_component_mt", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_zhitou_url", "1")
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")

        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()

        update = [{"user_id": 630152, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, 
            "bid": 300, "trans_form":7,
            "title":"#{手机系统}珍爱网#{学生阶段}婚恋婚介#{星期}交友征婚服务", "desc":"baichuan ads desc", 
                "target_url":"https://www.baidu.com", 
                "show_url":"www.baidu.com",
                "mt_id": 2, 
                "mt_json": "{'title':'#{手机系统}珍爱网#{学生阶段}婚恋#{星期}婚介交友征婚服务',"
                    "'brand':'珍爱网','desc':'珍爱网!','url':'http://m.zhenai.com/',"
                    "'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}],"
                    "'zhitou_url':'market://details?id=com.baidu'}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        zhitou_device_url_dict = ZhitouDeviceUrlDict()
        zhitou_device_url_dict.append(**{"device_brand": "xiaomi", "url_prefix": "mimarket://details?id="})
        self.t.feedas.setReloadFile(ZhitouDeviceUrlDict, zhitou_device_url_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "the adv[1], dev meizu-mi6 delete zhitou_url"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testRemoveProgMtBlacklist(self):
        """test黑名单兜底过滤去除程序化创意"""

        confdict = {
            "DYNC_component_mt": "1",
            "DYNC_feedproxy_switch": "1",
            "DYNC_remove_prog_mt_black_list": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("enable_feedproxy")

        general_trans_data = '{"data_type":"feedas","trans_info_list":['
        general_trans_data += '{"key":"fc_mt_filter_new","value_list":['
        general_trans_data += '{"key":"mt_id_1", "value":"3176"},'
        general_trans_data += '{"key":"mt_id_2", "value":"19888,16530"}'
        general_trans_data += ']}]}'

        req_print = "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
        req_print += "wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;"
        req_print += "cuid:A377367517B4C7570DE8A5B1EB191DD2"
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "req_print":req_print,
            "general_trans_data":general_trans_data
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 630152, "plan_id": 1, "unit_id": 1,
            "winfo_id": 1, "idea_id": 1, "bid": 300, "trans_form": 7,
            "title": "#{手机系统}珍爱网#{学生阶段}婚恋婚介#{星期}交友征婚服务",
            "desc": "baichuan ads desc", 
            "target_url":"https://www.baidu.com", 
            "show_url":"www.baidu.com",
            "mt_id": 2, "mt_json": ("{'title':'#{手机系统}珍爱网#{学生阶段}婚恋"
                "#{星期}婚介交友征婚服务','brand':'珍爱网','desc':"
                "'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,"
                "9000万优质会员等你来珍爱网同城相亲!',"
                "'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId"
                "\u003d258914','pictures':[{'image':"
                "'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}")},
        {"user_id": 222, "plan_id": 222, "unit_id": 222,
            "winfo_id": 222, "idea_id": 222, "bid": 300, "trans_form": 7,
            "title": "#{手机系统}珍爱网#{学生阶段}婚恋婚介#{星期}交友征婚服务",
            "desc": "baichuan ads desc", 
            "target_url":"https://www.baidu.com", 
            "show_url":"www.baidu.com",
            "mt_id": 3, "mt_json": ("{'title':'#{手机系统}珍爱网#{学生阶段}婚恋"
                "#{星期}婚介交友征婚服务','brand':'珍爱网','desc':"
                "'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,"
                "9000万优质会员等你来珍爱网同城相亲!',"
                "'url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId"
                "\u003d258914','pictures':[{'image':"
                "'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}")}]

        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[is_contain_prog_mt] mt_id[3176] not contain prog mt"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[parse_mt_filter] aspreq get real component mt filter id:[3176]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[is_contain_prog_mt] mt_id[19888,16530] contain prog mt"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
