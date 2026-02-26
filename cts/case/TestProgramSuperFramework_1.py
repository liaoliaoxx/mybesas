#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhangshijing01
@copyright: Baidu Inc
@date: 2020.05.15
"""

from lib.feedasmodule.feedas_import import *
import time

class TestFeedAdrestCase(FeedAsCase):
    """
    feed program idea case
    """
    OWNER = "zhangshijing01"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # set ocpc_api_dict stub
        ocpc_trans_data = OcpcTransTypeDict()
        ocpc_trans_data.append(**{"unit_id":2001, "trans_type":1, "ocpc_bid":1200, "obid_ratio":0.9, "max_roiq":800000})
        ocpc_trans_data.append(**{"unit_id":2002, "trans_type":2, "ocpc_bid":1300, "obid_ratio":0.8, "max_roiq":900000})
        ocpc_trans_data.append(**{"unit_id":51, "trans_type":3, "ocpc_bid":1300, "obid_ratio":0.8, "max_roiq":900000})
        ocpc_trans_data.append(**{"unit_id":52, "trans_type":4, "ocpc_bid":1300, "obid_ratio":0.8, "max_roiq":900000})
        ocpc_trans_data.append(**{"unit_id":53, "trans_type":4, "ocpc_bid":1300, "obid_ratio":0.8, "max_roiq":900000})
        self.t.feedas.setReloadFile(OcpcTransTypeDict, ocpc_trans_data)

        ocpc_feedback_small_dict = OcpcFeedbackSmallFlowDict()
        ocpc_feedback_small_dict.append(**{"unit_id": 2001, "trans_type":4, "ocpc_bid":10000,
                "reach_adjust_coe": 0.9, "price_adjust_coe": 1.15})
        ocpc_feedback_small_dict.append(**{"unit_id": 51, "trans_type":4, "ocpc_bid":10000,
                "reach_adjust_coe": 0.9, "price_adjust_coe": 1.15})
        self.t.feedas.setReloadFile(OcpcFeedbackSmallFlowDict, ocpc_feedback_small_dict)

        ocpc_feedback_full_dict = OcpcFeedbackFullFlowDict()
        ocpc_feedback_full_dict.append(**{"unit_id": 2002, "trans_type":4, "ocpc_bid":10000,
                "reach_adjust_coe": 0.8, "price_adjust_coe": 1.1})
        self.t.feedas.setReloadFile(OcpcFeedbackFullFlowDict, ocpc_feedback_full_dict)

        confdict = {
                    "DYNC_use_adrest":"1",
                    "DYNC_adrest_log":"1",
                    "DYNC_set_bda_nodiff_dtime":"1",
                    "DYNC_program_idea":"1",
                    "DYNC_program_idea_timer":"1",
                    "DYNC_prog_super_framework":1,
                    "DYNC_prog_avoid_req_adrest":1,
                    "DYNC_en_prog_ad_ocpc_bid_ratio_oncondition":"1",
                    "DYNC_en_prog_ad_ocpc_bid_ratio":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("program_idea")
        self.t.feedas.setGflag("bda_test")
        self.t.feedas.ModifyConfByCfmod("program", "program_params.is_prog_super_framework", 1)
        self.t.feedas.ModifyConfByCfmod("program", "program_params.prog_src_info[src_id=1092]"\
                ".is_prog_super_framework", 1)
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
               "{\"key\":\"forum_idfa\",\"value\":\"test5\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"
                        "wbwsver:IE_explorer;wosver:windows;wbwsid:800;"
                        "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        #open current production switches
        confdict = {
                    "DYNC_program_idea_video":"1",
                    "DYNC_fix_va_end":"1",
                    "DYNC_adrest_xbox":"1",
                    "DYNC_multi_frame_for_program":"1",
                    "DYNC_save_pic_csid_key":"1",
                    "DYNC_program_idea_add_field":"1",
                    "DYNC_add_prog_mt_id_to_map":"1",
                    "DYNC_program_idea_ele_print_control":"1",
                    "DYNC_ocpc_feedback": "1",
                    "DYNC_src_params_ocpc_bid_ratio": "1",
                    "DYNC_fix_src_params_ocpc": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("program", "program_params.program_xbox_name", "PcEeMtNew")
        self.t.feedas.ModifyConfByCfmod("program", "program_params.prog_src_info[src_id=1092]" \
                ".is_program_req_new_xbox", "1")
        self.t.feedas.ModifyConfByCfmod("program", "program_params.prog_src_info[src_id=1092]." \
                "program_xbox_name", "PcEeMtNew")
        self.t.feedas.ModifyConfByCfmod("program", "program_params.prog_src_info[src_id=1092]." \
                "req_xbox_quota_limit", "10")
        # set strategy_plugin.conf
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare]."
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=data_prepare].plugin_desc[plugin_name=set_status]"
                ".plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1092].exper[exper_id=0].truncate_num", 7)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
               "src_id_conf[src_id=1092].stra_desc[name=truncate].plugin_desc[plugin_name=default_show_control].alive",
               "1")
        self.t.feedas.ModifyConfByCfmod("show_control_exp",
                "show_src_exp_conf[src_id=1092].select_exper", 2)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=smart_bid]."
                "plugin_desc[plugin_name=ocpc_bid].alive", 1)

    def testProgramSuperFramework(self):
        """test adrest program idea"""

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 51, "idea_id": 51, "com_idea_id": 22, "plan_id": 51, "unit_id": 51, \
                "bid": 200, "title":"DFT", "desc":"love 2 ads desc", \
                "trans_type": 3, "ad_lib_src": 4, \
                "bid_type":3, "ocpc_level":2, "match_type": 20, "ad_type": 188,\
                "general_trans_info":{"compose_id":123, "title_element_id":456, "media_element_id":789,
                    "program_strategy":111, "is_prog_adv":True},
                "target_url":"https://www.loving.com", "show_url":"www.loving.com",
                "mt_id": 16515, "mt_json": "{'title':'DFT','brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息!', \
                    'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"},

                {"user_id": 52, "idea_id": 52, "com_idea_id": 22, "plan_id": 52, "unit_id": 52, \
                "bid": 200, "title":"DFT", "desc":"love 2 ads desc", \
                "trans_type": 4, "ad_lib_src": 0, \
                "bid_type":3, "ocpc_level":2, "match_type": 20, "ad_type": 188,\
                "general_trans_info":{"compose_id":123, "title_element_id":456, "media_element_id":789,
                    "program_strategy":111, "is_prog_adv":True},
                "target_url":"https://www.loving.com", "show_url":"www.loving.com",
                "mt_id": 16515, "mt_json": "{'title':'DFT','brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息!', \
                    'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"},

                {"user_id": 53, "idea_id": 53, "com_idea_id": 22, "plan_id": 53, "unit_id": 53, \
                "bid": 200, "title":"DFT", "desc":"love 2 ads desc", \
                "trans_type": 4, "ad_lib_src": 1, \
                "bid_type":3, "ocpc_level":2, "match_type": 20, "ad_type": 188,\
                "general_trans_info":{"compose_id":123, "title_element_id":456, "media_element_id":789,
                    "program_strategy":111, "is_prog_adv":True},
                "target_url":"https://www.loving.com", "show_url":"www.loving.com",
                "mt_id": 16515, "mt_json": "{'title':'DFT','brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息!', \
                    'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feed adrest stub

        self.t.feedas.restart()
        self.t.tester.sendReq()

        
        exp_str = "adv transtype[3], prog_ad_ocpc_bid_ratio_transtype[1.50], prog_ad_ocpc_bid_ratio[1.95]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv ftype[4], prog_ad_ocpc_bid_ratio_ftype[2.00], prog_ad_ocpc_bid_ratio[3.90]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv ftype[0], prog_ad_ocpc_bid_ratio_ftype[2.00], prog_ad_ocpc_bid_ratio[2.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv transtype[4], prog_ad_ocpc_bid_ratio_transtype[1.50], prog_ad_ocpc_bid_ratio[1.95]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv ideaid[53] update ocpc_bid_ratio[1.69] by mul prog_ad_ocpc_bid_ratio[1.30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testProgramSuperFramework_1(self):
        """test adrest program idea"""

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=smart_bid]."
                "plugin_desc[plugin_name=bes_ocpc_bid_ratio_support].alive", 1)
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 51, "idea_id": 51, "com_idea_id": 22, "plan_id": 51, "unit_id": 51, \
                "bid": 200, "title":"DFT", "desc":"love 2 ads desc", \
                "trans_type": 3, "ad_lib_src": 4, \
                "bid_type":3, "ocpc_level":2, "match_type": 20, "ad_type": 188,\
                "general_trans_info":{"compose_id":123, "title_element_id":456, "media_element_id":789,
                    "program_strategy":111, "is_prog_adv":True},
                "target_url":"https://www.loving.com", "show_url":"www.loving.com",
                "mt_id": 16515, "mt_json": "{'title':'DFT','brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息!', \
                    'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"},

                {"user_id": 52, "idea_id": 52, "com_idea_id": 22, "plan_id": 52, "unit_id": 52, \
                "bid": 200, "title":"DFT", "desc":"love 2 ads desc", \
                "trans_type": 4, "ad_lib_src": 0, \
                "bid_type":3, "ocpc_level":2, "match_type": 20, "ad_type": 188,\
                "general_trans_info":{"compose_id":123, "title_element_id":456, "media_element_id":789,
                    "program_strategy":111, "is_prog_adv":True},
                "target_url":"https://www.loving.com", "show_url":"www.loving.com",
                "mt_id": 16515, "mt_json": "{'title':'DFT','brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息!', \
                    'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"},

                {"user_id": 53, "idea_id": 53, "com_idea_id": 22, "plan_id": 53, "unit_id": 53, \
                "bid": 200, "title":"DFT", "desc":"love 2 ads desc", \
                "trans_type": 4, "ad_lib_src": 1, \
                "bid_type":3, "ocpc_level":2, "match_type": 20, "ad_type": 188,\
                "general_trans_info":{"compose_id":123, "title_element_id":456, "media_element_id":789,
                    "program_strategy":111, "is_prog_adv":True},
                "target_url":"https://www.loving.com", "show_url":"www.loving.com",
                "mt_id": 16515, "mt_json": "{'title':'DFT','brand':'珍爱网', \
                    'desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息!', \
                    'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                    'pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set feed adrest stub

        self.t.feedas.restart()
        self.t.tester.sendReq()

        
        exp_str = "[bes_ocpc_bid_ratio_support] adv transtype[3], "\
                "prog_ad_ocpc_bid_ratio_transtype[1.50], prog_ad_ocpc_bid_ratio[1.95]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_bid_ratio_support] adv ftype[4], "\
                "prog_ad_ocpc_bid_ratio_ftype[2.00], prog_ad_ocpc_bid_ratio[3.90]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_bid_ratio_support] adv ftype[0], "\
                "prog_ad_ocpc_bid_ratio_ftype[2.00], prog_ad_ocpc_bid_ratio[2.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_bid_ratio_support] adv transtype[4], "\
                "prog_ad_ocpc_bid_ratio_transtype[1.50], prog_ad_ocpc_bid_ratio[1.95]"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[bes_ocpc_bid_ratio_support] adv ideaid[53] "\
                "update ocpc_bid_ratio[1.69] by mul prog_ad_ocpc_bid_ratio[1.30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
