#! /usr/bin/env python:
# -*- coding: gbk -*-

"""
@author: liuqi19
@copyright: Baidu Inc
@date: 2019.4.11
"""
from lib.feedasmodule.feedas_import import *
import time

class TestFlowLevelFrame(FeedAsCase):
    """ test flow_level_frame"""

    OWNER = "liuqi19"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['test_huichuan_level']

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        
        confdict = {
                    "DYNC_flow_level_frame_v1": "1",
                    "DYNC_deliver_flow_level_to_feedbs": "1"
                    }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=truncate].plugin_desc[plugin_name=show_control].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status].alive", 1)

        #set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 630152, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, "bid": 300, "cmatch":671,
            "title":"#{手机系统}珍爱网#{学生阶段}婚恋婚介#{星期}交友征婚服务", "desc":"baichuan ads desc", 
                "target_url":"https://www.baidu.com", 
                "show_url":"www.baidu.com",
                "mt_id": 2, "mt_json": "{'title':'#{手机系统}珍爱网#{学生阶段}婚恋#{星期}婚介交友征婚服务','brand':'珍爱网','desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!','url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914','pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

    def test_not_flow_level_srcids(self):
        """
        test srcid not in flow_level_srcids
        """ 
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1250","value_list":[' \
                                                     '{"key":"wi","value":"1250_wi"},' \
                                                     '{"key":"fn","value":"1250_fn"},' \
                                                     '{"key":"ctk","value":"1250_ctk"},' \
                                                     '{"key":"not_tu","value":"2222222"},' \
                                                     '{"key":"tm","value":"1250_tm"},' \
                                                     '{"key":"acid","value":"1250_acid"},' \
                                                     '{"key":"sdk_v","value":"1250_sdkv"},' \
                                                     '{"key":"ssp","value":"1250_ssp"},' \
                                                     '{"key":"td","value":"1250_td"},' \
                                                     '{"key":"ch","value":"1250_ch"},' \
                                                     '{"key":"nttp","value":"1250_nttp"},' \
                                                     '{"key":"app_sid","value":"1250_appsid"}]}'\
                                                 ']}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "not in flow_level_frame_srcids, no flow level"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_encourage_level_inside(self):
        """
        test encourage video level inside:
        """ 
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"tu", "value":"14811481"}' \
                                                 ']}'
        confdict = {
            "src_num":1,
            "src_id_0":1481,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                    "DYNC_tu_ignore_feedas_module": "1",
                    "DYNC_enable_uas": "1",
                    "DYNC_use_adrest": "1",
                    "DYNC_enable_redis": "1"}
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.InsertConfByCfmod("global_params", "encourage_video_inside_srcids", 1481)

        encourage_level_dict = EncourageLevelDict()
        encourage_level_dict.append(**{"tu":"14811481", "flow_level":"2"})
        self.t.feedas.setReloadFile(EncourageLevelDict, encourage_level_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "tu[14811481] from aspreq_data.tu"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu[14811481] found in dict, flow_level[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set ignore_feedas_module[131071]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "ignore_feedas_module is [131071], ignore userembedding module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ignore_feedas_module is [131071], ignore redis module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ignore_feedas_module is [131071], ignore feedproxy module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ignore_feedas_module is [131071], ignore adrest module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ignore_feedas_module is [131071], ignore strategy module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ignore_feedas_module is [131071], ignore post module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_encourage_level_bes(self):
        """
        test encourage video level bes:
        """ 
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1408","value_list":[' \
                                                     '{"key":"wi","value":"1408_wi"},' \
                                                     '{"key":"fn","value":"1408_fn"},' \
                                                     '{"key":"ctk","value":"1408_ctk"},' \
                                                     '{"key":"tu","value":"14081408"},' \
                                                     '{"key":"tm","value":"1408_tm"},' \
                                                     '{"key":"acid","value":"1408_acid"},' \
                                                     '{"key":"sdk_v","value":"1408_sdkv"},' \
                                                     '{"key":"ssp","value":"1408_ssp"},' \
                                                     '{"key":"td","value":"1408_td"},' \
                                                     '{"key":"ch","value":"1408_ch"},' \
                                                     '{"key":"nttp","value":"1408_nttp"},' \
                                                     '{"key":"app_sid","value":"1408_appsid"}]}'\
                                                 ']}'
        confdict = {
            "src_num":1,
            "src_id_0":1408,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                    "DYNC_tu_ignore_feedas_module": "1",
                    "DYNC_enable_uas": "1",
                    "DYNC_use_adrest": "1",
                    "DYNC_enable_redis": "1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict)


        encourage_level_dict = EncourageLevelDict()
        encourage_level_dict.append(**{"tu":"14081408", "flow_level":"2"})
        self.t.feedas.setReloadFile(EncourageLevelDict, encourage_level_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "tu[14081408] from aspreq_data.chargelog[0].tu"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tu[14081408] found in dict, flow_level[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set ignore_feedas_module[131071]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "ignore_feedas_module is [131071], ignore userembedding module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ignore_feedas_module is [131071], ignore redis module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ignore_feedas_module is [131071], ignore feedproxy module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ignore_feedas_module is [131071], ignore adrest module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ignore_feedas_module is [131071], ignore strategy module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ignore_feedas_module is [131071], ignore post module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_huichuan_level(self):
        """
        test huichuan level
        """ 
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                                                 '{"key":"refresh_count","value":"5"},' \
                                                 '{"key":"min_cpm", "value":"5100"},' \
                                                 '{"key":"fenrun_1416","value_list":[' \
                                                     '{"key":"wi","value":"1416_wi"},' \
                                                     '{"key":"fn","value":"1416_fn"},' \
                                                     '{"key":"ctk","value":"1416_ctk"},' \
                                                     '{"key":"tu","value":"14161416"},' \
                                                     '{"key":"tm","value":"1416_tm"},' \
                                                     '{"key":"acid","value":"1416_acid"},' \
                                                     '{"key":"sdk_v","value":"1416_sdkv"},' \
                                                     '{"key":"ssp","value":"1416_ssp"},' \
                                                     '{"key":"td","value":"1416_td"},' \
                                                     '{"key":"ch","value":"1416_ch"},' \
                                                     '{"key":"nttp","value":"1416_nttp"},' \
                                                     '{"key":"app_sid","value":"1416_appsid"}]}'\
                                                 ']}'
        confdict = {
            "src_num":1,
            "src_id_0":1416,
            "req_num_0":1,
            "passport":987654321,
            "refer":"https://xianzhao.refer",
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:liuxianzhao_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                    "DYNC_tu_ignore_feedas_module": "1",
                    "DYNC_enable_uas": "1",
                    "DYNC_use_adrest": "1",
                    "DYNC_enable_redis": "1",
                    }
        self.t.feedas.setConfsValue("switches", **confdict)


        huichuan_level_dict = HuichuanLevelDict()
        huichuan_level_dict.append(**{"tu":"14161416", "flow_level":"2"})
        self.t.feedas.setReloadFile(HuichuanLevelDict, huichuan_level_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "tu[14161416] found in dict, flow_level[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "set ignore_feedas_module[131071]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "ignore_feedas_module is [131071], ignore userembedding module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ignore_feedas_module is [131071], ignore redis module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ignore_feedas_module is [131071], ignore feedproxy module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ignore_feedas_module is [131071], ignore adrest module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ignore_feedas_module is [131071], ignore strategy module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ignore_feedas_module is [131071], ignore post module"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

