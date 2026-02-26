#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: shiyuxin
@copyright: Baidu Inc
@date: 2016.12.09
"""
from lib.feedasmodule.feedas_import import *
import time
import hashlib

class TestResponseModule(FeedAsCase):
    """
     stragegy process module case
    """
    OWNER = "shiyuxin"
    RESTART = False
    quick = []
    slow = []
    daily = []
    ignorelist = ["ALL"] # TODO: need fix

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置

        t_pass = int(time.time()) - 2000
        t_accept = int(time.time()) - 20
        shown_info = '{"pv":[{"ad":[{"uid":32,"wdid":1}],"t":%s},{"ad":[{"uid":33,"wdid":133},{"uid":132,"wdid":32}],"t":%s}]}' %(t_pass,t_accept)
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"android_id\",\"value\":\"test_android_id\"},"
                "{\"key\":\"mac\",\"value\":\"00:01:6C:06:A6:29\"},"
                "{\"key\":\"cpc_anti_ck\",\"value\":\"1\"},"
                "{\"key\":\"oaid_v\",\"value\":\"467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c\"},"
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "request_time":12345678
        }

        self.t.feedas.setConfsValue("imas_tester",**confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)


    def testAdExtraInfoCommonResponse(self):
        """测试 ResponseModule"""
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"pic_csid":["1111,1111","2222,2222"], "idea_id":31, "winfo_id":31, "user_id":31, "atp_id":111, "app_category":"1|behavior1|app_category", "kw_pid":110, "kw_cid":120, "tb_category":"游戏", "bid_type":1111, "ocpc_level":1112, "trans_type":1113, "ocpc_bid":1115, "trans_form":0, "is_ocpc_cancel_1stage":True, "ad_lib_src":1, "title":"baichuan title1", "title_sign":12345678, "brand":"baichuan brand", "brand_sign":87654321, "desc":"baichuan ads desc", "target_url":"https://www.baidu.com", "show_url":"www.baidu.com", "mt_id":2,"mt_json": "{'title':'test_title','midpage_url':'http://m.midpage_url.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914','pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}],'reserved':{'andersen_status':1}, 'videoid':'12345678'}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
       
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_als_add_new_field", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_is_ocpc_cancel_1stage_from_bs", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_andersen_status_from_bs", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[pack_feedas_adv_ext_pb] ad_extra_info_pb set "
        "is_ocpc_cancel_1stage_new[1], winfoid[31]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[pack_feedas_adv_ext_pb] ad_extra_info_pb set ftype[1], winfoid[31]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[pack_feedas_adv_ext_pb] ad_extra_info_pb set "
        "ztc_cpa_info[{\"andersen_status\":1}], winfoid[31]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[pack_feedas_adv_ext_pb] ad_extra_info_pb add feed csid[4771708666967]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[pack_feedas_adv_ext_pb] ad_extra_info_pb "
        "set feed csid list[4771708666967,9543417333934]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[pack_feedas_adv_ext_pb] ad_extra_info_pb set videoid[12345678]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "ad_extra_info_pb set device_id[asdfasdfasdfasdfa123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ad_extra_info_pb set bes_level[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testCommonResponse(self):
        """测试freq control"""

        # set shown_info ==general_trans_data
        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"idea_id":31, "winfo_id":31, "user_id":31, "ad_flag":1, "atp_id":111, "app_category":"1|behavior1|app_category", "kw_pid":110, "kw_cid":120, "tb_category":"游戏", "bid_type":1111, "ocpc_level":1112, "trans_type":1113, "ocpc_bid":1115, "trans_form":0, "is_ocpc_cancel_1stage":False}, # for t = 1465251200 filter pv record
                {"idea_id":32, "winfo_id":32, "user_id":32, "ad_flag":1, "atp_id":222, "app_category":"2|behavior2|app_name", "bid_type":2221, "ocpc_level":2222, "trans_type":2223, "ocpc_bid":2225, "trans_form":1, "is_ocpc_cancel_1stage":True}, # for showninfo_winfo, winfo_id = 32 filter
                {"idea_id":33, "winfo_id":33, "user_id":33, "ad_flag":1}, # for showninfo_user, user_id = 33 filter
                {"idea_id":34, "winfo_id":34, "user_id":34, "ad_flag":1}, # for sssvr_winfo,  winfo_id = 34 filter
                {"idea_id":35, "winfo_id":35, "user_id":35, "ad_flag":1}] # for sssvr_user,  user_id = 35 filter
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":31, "ctrq":10})
        idea_ctrq_dict.append(**{"idea_id":32, "ctrq":10})
        idea_ctrq_dict.append(**{"idea_id":33, "ctrq":10})
        idea_ctrq_dict.append(**{"idea_id":34, "ctrq":10})
        idea_ctrq_dict.append(**{"idea_id":35, "ctrq":10})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)
        
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_msa_pegasus_ctrq", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_basic_bid", "1") 
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_kaiwu_location", "1") 
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_tb_category", "1") 
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_als_add_new_field", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_is_ocpc_cancel_1stage_from_bs", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_write_notice_log_move", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = " src=(1092,) "
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))
        exp_str = " proxy_res=5"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))

        ### notice log end #####################

        ### wf log start #######################
        # common
        exp_str = "failed to init ovlexp thrd specific data."
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get expid list failed!"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        # asp pb log, 只检查主要字段
        exp_str = "im_res_print:fcstat: 0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ui_template: \"baidu\""
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "browser_type_id: 800"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "decrypted_cuid: \"A377367517B4C7570DE8A5B1EB191DD2\""
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #exp_str = "ori_query_sign: 57642109521845335"
        #AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "esa_epvq: 0.40000000596046448"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "esa_wepvq: 0.40000000596046448"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_sid: 0"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #exp_str = "bc_directional_info: \"0|0|1,2||0|1|test2|test21|"
        #AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # asp_res_idl
        exp_str = "failed to parse buffer to idl"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse buffer to idl ERROR"
        AssertFalse(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '{"version":3,"res_print":"","flag":3,'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '{"src_id":1092,"src_print":"","cmatch":545,'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"ad_list":[{"control":{"ad_type":2,"row_ranks":1,'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"col_ranks":1,"need_set_filesize":0,"rank":0},"ad_show"'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ':{"title":"baichuan title","desc1":"baichuan ads desc","desc2":""'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"show_url":"www.baidu.com","sub_product_type":3,'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #exp_str = '"ex_url":"t=packagenameim=545g=ui=baidupid=1cid=2mt=3177'
        #AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"land_url":"https://www.baidu.com"},"log_print":{"ad_id":31,'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"ad_id64":31,"ad_owner":31,"ad_price":300,"userid":31,"ideaid":31,'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"match_word":"packagename","ad_print":"","ad_print2":"",'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '"im_ad_res_field_pb":null,"ad_cpm":4200}'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #exp_str = '"general_res":"<FeedasPvQuery>%CF%CA%BB%A8</FeedasPvQuery>","pid":1,"cid":2,"router_tag":""'
        #AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ',"rewrite_baiduid":"9EE5CDEAA29D10B31F940C434A447B9D"'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv user[31] ideaid[31] interest_id[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv user[31] set asplog im_ad_print interest_id[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "im_ad_print:ad_flag:1,match_type:1,word_type:1,word:packagename"
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'adv user[31] set asplog im_ad_print atp_id[111]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = 'adv user[32] set asplog im_ad_print atp_id[222]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = 'adv[31] set asplog im_ad_print kw_pid[110] kw_cid[120]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = 'adv user[31] set asplog im_ad_print tb_category[游戏]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = '[pack_ad_res_field] adv ocpc_lab_status[0] set asplog im_ad_print ocpc_lab_status[0]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = '[pack_ad_res_field] adv ocpc_plus_strategy_type[0] set asplog im_ad_print ocpc_plus_strategy_type[0]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = '[pack_ad_res_field] adv mining_type[0] set asplog im_ad_print mining_type[0]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "mixer_total time:"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv user[31] ideaid[31] get app_category[1|behavior1|app_category] from feedbs"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv user[32] ideaid[32] get app_category[2|behavior2|app_name] from feedbs"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv user[31] set app_category[1|behavior1|app_category]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv user[32] set app_category[2|behavior2|app_name]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv product_type[1] set msa_pegasus_ctrq[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[pack_feedas_adv_ext_pb] ad_extra_info_pb set ocpc_trans_from[1], winfoid[32]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[pack_feedas_adv_ext_pb] ad_extra_info_pb set is_ocpc_cancel_1stage[1], winfoid[32]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trace_latency_duration FEEDAS_END_cpu"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = ' cpu='
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))

    def testGeneralUilogResponse(self):
        """test general_uilog_add_fields """
        confdict = {
            "DYNC_enable_pa_mixer":"1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"winfo_id":31, "idea_id":31, "ad_type":188, "match_type":2, "word":"xianhua2"},
                {"winfo_id":30, "idea_id":30, "ad_type":1001, "match_type":1}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":30, "ctrq":1000})
        idea_ctrq_dict.append(**{"idea_id":31, "ctrq":2000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'filter_info: "af=val:.*&col:.*&row_ptr:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        
        exp_str = 'ad_base_info:rank:'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'idea_id:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        
        exp_str = 'winfo_id:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        
        exp_str = 'user_id:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'plan_id:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        
        exp_str = 'unit_id:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'ad_cpm:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'ad_type:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'ad_flag:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'title:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'desc1:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'desc2:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'rcv_url:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'show_url:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        exp_str = 'mt_newstyle:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
       
        # DebugString正常打印了,这里就不一一check了
        exp_str = 'ad_extra_info:'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = 'word_id:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'match_type:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'atp_id:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'fdmc_id:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'pricesort_q:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'price:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'charge_method:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        exp_str = 'feedback_url:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        #exp_str = 'tl_req=1'
        #AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))

        exp_str = 'asp_reqt:.*, feed_rewrite_query:.*'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

    def testAdExtraInfoBrandTitleSignStr(self):
        """测试 title_sign_str brand_sign_str"""
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"pic_csid":["1111,1111","2222,2222"], "idea_id":31, "winfo_id":31, "user_id":31, "atp_id":111, "app_category":"1|behavior1|app_category", "kw_pid":110, "kw_cid":120, "tb_category":"游戏", "bid_type":1111, "ocpc_level":1112, "trans_type":1113, "ocpc_bid":1115, "trans_form":0, "is_ocpc_cancel_1stage":True, "ad_lib_src":1, "title":"baichuan title1", "title_sign":18446744073709551615, "brand":"baichuan brand", "brand_sign":9223372036854775808, "desc":"baichuan ads desc", "target_url":"https://www.baidu.com", "show_url":"www.baidu.com", "mt_id":2,"mt_json": "{'title':'test_title','midpage_url':'http://m.midpage_url.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914','pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}],'reserved':{'andersen_status':1}}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_als_add_new_field", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_is_ocpc_cancel_1stage_from_bs", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_andersen_status_from_bs", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[pack_feedas_adv_ext_pb] ad_extra_info_pb "
        "set title_sign_str[18446744073709551615]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[pack_feedas_adv_ext_pb] ad_extra_info_pb "
        "set brand_sign_str[9223372036854775808]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        update = [{"pic_csid":["1111,1111","2222,2222"], "idea_id":31, "winfo_id":31, "user_id":31, "atp_id":111, "app_category":"1|behavior1|app_category", "kw_pid":110, "kw_cid":120, "tb_category":"游戏", "bid_type":1111, "ocpc_level":1112, "trans_type":1113, "ocpc_bid":1115, "trans_form":0, "is_ocpc_cancel_1stage":True, "ad_lib_src":1, "title":"baichuan title2", "brand":"baichuan brand", "brand_sign":9223372036854775808, "desc":"baichuan ads desc", "target_url":"https://www.baidu.com", "show_url":"www.baidu.com", "mt_id":2,"mt_json": "{'title':'test_title','midpage_url':'http://m.midpage_url.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914','pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}],'reserved':{'andersen_status':1}}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_als_add_new_field", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_is_ocpc_cancel_1stage_from_bs", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_andersen_status_from_bs", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[pack_feedas_adv_ext_pb] create pamixer title sign[3509070344223756704]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testRealtimeAsplogResponse(self):
        """test realtime_asplog_add_fields """
        confdict = {
            "DYNC_enable_pa_mixer":"1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"winfo_id":31, "idea_id":31, "ad_type":188, "match_type":2, "word":"xianhua2"},
                {"winfo_id":30, "idea_id":30, "ad_type":1001, "match_type":1}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        # set idea_ctrq dict stub
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":30, "ctrq":1000})
        idea_ctrq_dict.append(**{"idea_id":31, "ctrq":2000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'realtime asplog pb debug'
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

    def testAdExtraInfoHasLeague(self):
        """test response AdExtraInfoHasLeague"""
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id":18367347, "bid_type": 2, "winfo_id": 18367347, "plan_id": 18367347, "bid": 300, "idea_id": 18367347, "unit_id": 18367347, "subject": "1234567","word_id": 1,"word":"test_word","intent_package_info":{"query":"game"}, "general_trans_info":{"has_league": 1, "app_info": "test_app_info"}}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "[parse_feedproxy_response] feedproxy has_league[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[build_rcv_url_k] adv[18367347] add has_league[1] to k_field"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[pack_feedas_adv_ext_pb] ad_extra_info_pb set has_league[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "[parse_feedproxy_response] feedproxy app_info[test_app_info] sign[1243029838644677653]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[build_rcv_url_k] add app_pkg[1243029838644677653] android_id[test_android_id] device_id[asdfasdfasdfasdfa123] to k_field"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[pack_feedas_adv_ext_pb] ad_extra_info_pb set app_info[1243029838644677653] android_id[test_android_id]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAddPricingTypeField(self):
        """test response AdExtraInfoHasLeague"""
        confdict = {
                "DYNC_use_pricing_type_field": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "ad_extra_info_pb set pricing_type[0], adv[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testEeFcAdcpm(self):
        """test response AdExtraInfoHasEeFcAdcpm"""
        confdict = {
                "DYNC_enable_transtoafd_ee_fc_adcpm": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "ad_extra_info_pb set_ee_fc_adcpm[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testSjhAppid(self):
        """test response sjh_appid"""
        confdict = {
                "DYNC_change_domain_name_by_appid": 1,
                "DYNC_enable_parse_user_device_mac": 1,
                "DYNC_add_new_mac_format": 1,
                "DYNC_fix_url_fid": 1,
                "DYNC_add_ipv6_support": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        confdict = {
            "search_id":"123456789",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "target_url":"www.baidu.com#hash",
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?mac_md5={{MAC_MD5}}&mac={{MAC}}&macnocolon=__MAC__',\
                    'url':'www.baidu.com',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "get sjh_appid[1] from reserved"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "domain changed by sjh_id, sjh_appid[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set URL_WILDCARD_USER_DEVICE_MAC_MD5 with aspreq_data.mac_md5[ed949818256f0fb90e66c9d4eeee2011]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "aspreq_data.mac =[00:01:6C:06:A6:29] from general_trans_data, mac_md5 =[ed9"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "input_url has been changed to http://www.monitor.com/?mac_md5=ed949818256f0fb90e66c9d4eeee2011"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add mac_md5[ed949818256f0fb90e66c9d4eeee2011] to k-filed"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mac_nocolon_md5 =[20bfc5880e0b0fa0520ce68cd776b557] from mac_nocolon = [00016C06A629]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "&macnocolon=20bfc5880e0b0fa0520ce68cd776b557"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "&mac=20bfc5880e0b0fa0520ce68cd776b557"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add wd to rcv_url"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "success generate fid is [fid=nHc1PjRvP164g1RYPNtk&ch=3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after add fid, adv_data target_url is [www.baidu.com?fid=nHc1PjRvP164g1RYPNtk&ch=3#hash]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after add fid, json_dict_url is [www.baidu.com?fid=nHc1PjRvP164g1RYPNtk&ch=3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testUpgradeIPV6(self):
        """test response sjh_appid"""
        confdict = {
                "DYNC_change_domain_name_by_appid": 1,
                "DYNC_enable_parse_user_device_mac": 1,
                "DYNC_add_new_mac_format": 1,
                "DYNC_fix_url_fid": 1,
                "DYNC_add_ipv6_support": 0,
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_ipv6_support", 1)
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "target_url":"www.baidu.com#hash",
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?mac_md5={{MAC_MD5}}&mac={{MAC}}&macnocolon=__MAC__',\
                    'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638&bd_vid=__BD_VID__&ip={{IP}}&ipv6={{IPV6}}', \
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        # case1: ipv4 存在, ipv6 不存在
        confdict = {
            "search_id":"123456789",
            "local_ip":"111.111.111.1",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "set final_ipv6 into aspreq_url_wildcard_map:[NULL]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "Append for IPV4 with self, ip_str_with_type:[111.111.111.1&ip_type=v4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case2: ipv4 和 ipv6 都存在
        confdict = {
            "user_ip_v6":"9d442d4950d47051",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "set final_ipv6 into aspreq_url_wildcard_map:[NULL]" #因为只要 ipv4 存在, ipv6 就不会被赋值
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "Append for IPV4 with self, ip_str_with_type:[111.111.111.1&ip_type=v4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case3: ipv4 不存在, ipv6 存在
        confdict = {
            "user_ip_v6":"2001:da8:208:10::6",
            "local_ip":"",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "set final_ipv6 into aspreq_url_wildcard_map:[2001:da8:208:10::6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "Append for IPV4 with final_ipv6, ip_str_with_type:[2001:da8:208:10::6&ip_type=v6]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # case4: ipv4 和 ipv6 都不存在
        confdict = {
            "user_ip_v6":"",
            "local_ip":"",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "set final_ipv6 into aspreq_url_wildcard_map:[NULL]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "Append for IPV4 with final_ipv6, ip_str_with_type:[NULL]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testJimuyuUrlGeneralReplace(self):
        """test jimuyu_url_general_replace"""
        self.t.feedas.setGflag("bda_test")
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "target_url":"www.baidu111.com/aaa/bbb",
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?mac_md5={{MAC_MD5}}&mac={{MAC}}&macnocolon=__MAC__',\
                    'url':'www.baidu333.com/aaa/bbb?a=1&b=2',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=url_process]."\
                "style_plugin_desc[plugin_name=jimuyu_url_general_replace].alive", 1)
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        jimuyu_url_general_replace_dict = JimuyuUrlGeneralReplaceDict()
        jimuyu_url_general_replace_dict.append(**{"ori_url": "www.baidu111.com/aaa/bbb", 
            "replace_url": "www.baidu222.com/ccc/ddd",
            "start_time": 0, "end_time": 7889158861, "strategy_id": 1})
        jimuyu_url_general_replace_dict.append(**{"ori_url": "www.baidu333.com/aaa/bbb", 
            "replace_url": "www.baidu444.com/ccc/ddd?x=3",
            "start_time": 0, "end_time": 7889158861, "strategy_id": 2})
        self.t.feedas.setReloadFile(JimuyuUrlGeneralReplaceDict, jimuyu_url_general_replace_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "jimuyu_url_general_replace target_url[www.baidu111.com/aaa/bbb] "\
                "key[www.baidu111.com/aaa/bbb] time[1602502590] strategy[1,2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "jimuyu_url_general_replace target_url[www.baidu111.com/aaa/bbb] to "\
                "[www.baidu222.com/ccc/ddd]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "jimuyu_url_general_replace json_dict url[www.baidu333.com/aaa/bbb?a=1&b=2] "\
                "key[www.baidu333.com/aaa/bbb]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "jimuyu_url_general_replace json_dict_url[www.baidu333.com/aaa/bbb?a=1&b=2] to "\
                "[www.baidu444.com/ccc/ddd?x=3&a=1&b=2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testSjhAppidKfield(self):
        """test sjh_appid_kfield"""
        confdict = {
                "DYNC_url_len_monitor": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?mac_md5={{MAC_MD5}}&mac={{MAC}}&macnocolon=__MAC__',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "get sjh_appid[1] from reserved"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get kfield_keys_info success! key[sjh]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "tmp_kfield_flow_type = [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_Str = "general add k_field[sjh]=[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
 

    def testAntick(self):
        """test response sjh_appid"""
        confdict = {
                "DYNC_ck_anti_cheat": 1}
        self.t.feedas.setConfsValue("switches", **confdict)
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?mac_md5={{MAC_MD5}}',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "aspreq_data.is_add_anti_ck =[1] from general_trans_data"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add anti_ck[1] to k-filed"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def miaozhenTest_ios(self):
        """测试秒针-ios请求"""
        confdict = {
            "DYNC_miaozhen_url_wildcard": 1,
            "DYNC_enable_parse_user_device_mac": 1,
            "DYNC_compatible_wildcard": 1,
        }
        #android_id_md5 = hashlib.md5("test_android_id".encode('gbk')).hexdigest()
        self.t.feedas.setConfsValue("switches", **confdict)

        afd_confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"android_id\",\"value\":\"test_android_id\"},"
                "{\"key\":\"mac\",\"value\":\"00:01:6C:06:A6:29\"},"
                "{\"key\":\"cpc_anti_ck\",\"value\":\"1\"},"
                "{\"key\":\"device_id\",\"value\":\"idfa_test_456\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;" \
                "wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "request_time":12345678
        }
        self.t.feedas.setConfsValue("imas_tester", **afd_confdict)
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?cuid=__CUID__&os=__OS__&ip=__IP__&idfa=__IDFA__&imei=__IMEI__&android_id=__ANDROIDID1__&mac_md5=__MAC1__',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "set miaozhen url wildcard finish at req"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "input_url has been changed to http://www.monitor.com/?cuid=A377367517B4C7570DE8A5B1EB191DD2&"\
                "os=1&ip=127.0.0.1"\
            "&ip_type=v4&idfa=idfa_test_456&imei=NULL&android_id=NULL&mac_md5=ed949818256f0fb90e66c9d4eeee2011"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def miaozhenTest_and(self):
        """测试秒针-安卓"""
        confdict = {
            "DYNC_miaozhen_url_wildcard": 1,
            "DYNC_enable_parse_user_device_mac": 1,
            "DYNC_android_id_encode": 1,
        }
        android_id_md5 = hashlib.md5("test_android_id".encode('gbk')).hexdigest()
        mac_md5 = hashlib.md5("00:01:6C:06:A6:29".encode('gbk')).hexdigest()
        self.t.feedas.setConfsValue("switches", **confdict)

        afd_confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"android_id\",\"value\":\"test_android_id\"},"
                "{\"key\":\"mac\",\"value\":\"00:01:6C:06:A6:29\"},"
                "{\"key\":\"cpc_anti_ck\",\"value\":\"1\"},"
                "{\"key\":\"device_id\",\"value\":\"imei_test_123\"}"
            "]}",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:2;"\
                "wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2",
            "request_time":12345678
        }
        self.t.feedas.setConfsValue("imas_tester", **afd_confdict)
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?os=__OS__&ip=__IP__&idfa=__IDFA__&imei_md5=__IMEI__&android_id_md5=__ANDROIDID__&mac_md5=__MAC1__',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "set miaozhen url wildcard finish at req"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "input_url has been changed to http://www.monitor.com/?os=0&ip=127.0.0.1&ip_type=v4"\
            "&idfa=NULL&imei_md5=4b9919ac7b30c3c342fc3215d1e98f59"\
            "&android_id_md5=ec88124b2d9d7c8d90470666a6bc34b4&mac_md5=ed949818256f0fb90e66c9d4eeee2011"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testWildcardOAID(self):
        """test OAID wilccard"""
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"oaid_v\",\"value\":\"467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c\"},"
                "{\"key\":\"device_id\",\"value\":\"\"}"
            "]}",
            "request_time":12345678
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                "DYNC_url_wildcard_oaid": 1,
                "DYNC_cover_deviceid_by_oaid": 1,
                "DYNC_add_oc_1_for_anti": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        # 设置 bcp词表
        bcp_auth_userid= BcpAuthUserid()
        bcp_auth_userid.append(**{"user_id":"18367347"})
        self.t.feedas.setReloadFile(BcpAuthUserid, bcp_auth_userid)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?oaid={{OAID_MD5}}&oaid1=__OAID_MD5__',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "aspreq_data.oaid =[467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c] from general_trans_data, "\
            "oaid_md5 =[c4429705c7a1bea631948c6541461918]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "http://www.monitor.com/?oaid=c4429705c7a1bea631948c6541461918&oaid1=c4429705c7a1bea631948c6541461918"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "add oaid[467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c] to k-filed"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[18367347] add oc=1 for anti_bcp"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "cover device_id to [467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testDpaSupportOaid(self):
        """test dpa support oaid"""
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"oaid_v\",\"value\":\"467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c\"},"
                "{\"key\":\"device_id\",\"value\":\"467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c\"}"
            "]}",
            "request_time":12345678
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                "DYNC_url_wildcard_oaid": 1,
                "DYNC_cover_deviceid_by_oaid": 1,
                "DYNC_add_oc_1_for_anti": 1,
                "DYNC_bes_dpa_support_oaid": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        # 设置 bcp词表
        bcp_auth_userid= BcpAuthUserid()
        bcp_auth_userid.append(**{"user_id":"18367347"})
        self.t.feedas.setReloadFile(BcpAuthUserid, bcp_auth_userid)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?oaid={{OAID_MD5}}&oaid1=__OAID_MD5__',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "bes pa device only has oaid[467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testWildcardOriginalOAID(self):
        """test OAID 明文通配符"""
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"oaid_v\",\"value\":\"467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c\"},"
                "{\"key\":\"device_id\",\"value\":\"\"}"
            "]}",
            "request_time":12345678
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                "DYNC_url_willcard_original_oaid": 1,
                "DYNC_url_wildcard_oaid": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?oaid={{OAID}}&oaid1=__OAID__',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "aspreq_data.oaid =[467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c] from general_trans_data, "\
            "oaid_md5 =[c4429705c7a1bea631948c6541461918]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set URL_WILDCARD_OAID original with aspreq_data.oaid[467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set MZ_URL_WILDCARD_OAID original with aspreq_data.oaid[467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "http://www.monitor.com/?oaid=467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c&oaid1"\
                    "=467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
       
    def testAddNidTOBs(self):
        """test 透传百家号文章id给bs"""
        confdict = {
            "src_num":1,
            "src_id_0":1776,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"oaid_v\",\"value\":\"467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c\"},"
                "{\"key\":\"nid\",\"value\":\"news_123456\"},"
                "{\"key\":\"device_id\",\"value\":\"\"}"
            "]}",
            "request_time":12345678
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[2].src_id", 1776)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=1].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status].plugin_params.src_id_priority_list", "1776")
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1776].gid", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1776].stra_desc[name=filter]."\
                    "plugin_desc[plugin_name=newstyle_mt_filter].alive", "1")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1776].stra_desc[name=truncate]."\
                    "plugin_desc[plugin_name=default_show_control].alive", "1")
        self.t.feedas.ModifyConfByCfmod("feed_src_info",
            "feed_src_conf[src_id=1776].as_truncate_num", 3)
        
        confdict = {
                "DYNC_trans_article_nid_to_bs": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?oaid={{OAID}}&oaid1=__OAID__',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "set_article_nid to bs nid[news_123456]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
       
    def testRemoveOvlexpFromKfield(self):
        """test 从k域中删除ovl 但是保留白名单的实验id"""
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"oaid_v\",\"value\":\"467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c\"},"
                "{\"key\":\"device_id\",\"value\":\"\"}"
            "]}",
            "request_time":12345678
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":10228072, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?oaid={{OAID}}&oaid1=__OAID__',\
                    'app_url':'http://www.app.com/1',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('-e 123#1#conf:123@imas')
        exp_str = "ovlexp_id_list_str is [_123-1_]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "OvlIdKfieldWhiteList get one ovlid[123-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "new_ovlexp_id_list is[123-1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
 

    def testFeedproxyResponseNewField(self):
        """测试 ResponseModule new field"""
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"pic_csid": ["1111,1111", "2222,2222"], "idea_id": 31, "winfo_id": 31, \
                "user_id": 31, "atp_id": 111, "app_category": "1|behavior1|app_category", \
                "kw_pid": 110, "kw_cid": 120, "tb_category": "游戏", "bid_type": 1111, \
                "ocpc_level": 1112, "trans_type": 1113, "ocpc_bid": 1115, "trans_form": 0, \
                "is_ocpc_cancel_1stage": True, "ad_lib_src": 1, "title": "baichuan title1", \
                "title_sign": 12345678, "brand": "baichuan brand", "brand_sign": 87654321, \
                "desc": "baichuan ads desc", "target_url": "https://www.baidu.com", \
                "show_url": "www.baidu.com", "mt_id": 2, "mt_json": "{'title':'test_title'," \
                "'midpage_url':'http://m.midpage_url.com/from.do?channelId\u003d903251\u0026sub" \
                "ChannelId\u003d258914','pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic" \
                "/13b54b809ee44f7d64ffaf8e59d52860.jpg'}],'reserved':{'andersen_status':1}" \
                ", 'videoid':'12345678'}", "feed_ad_entity_tag": "拼多多", "feed_ad_entity_sign": \
                12345}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
       
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_als_add_new_field", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_is_ocpc_cancel_1stage_from_bs", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_andersen_status_from_bs", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_feed_ad_entity_tag_als", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_feed_ad_entity_tag_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_feed_ad_entity_info", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "[parse_feedproxy_response] add feed ad_entity_info, " \
                "feed_ad_entity_tag[拼多多], feed_ad_entity_sign[12345]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAdditionalLimit(self):
        """测试 附加过滤信息"""
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"pic_csid": ["1111,1111", "2222,2222"], "idea_id": 31, "winfo_id": 31, \
                "user_id": 31, "atp_id": 111, "app_category": "1|behavior1|app_category", \
                "kw_pid": 110, "kw_cid": 120, "tb_category": "游戏", "bid_type": 1111, \
                "ocpc_level": 1112, "trans_type": 1113, "ocpc_bid": 1115, "trans_form": 0, \
                "is_ocpc_cancel_1stage": True, "ad_lib_src": 1, "title": "baichuan title1", \
                "title_sign": 12345678, "brand": "baichuan brand", "brand_sign": 87654321, \
                "desc": "baichuan ads desc", "target_url": "https://www.baidu.com", \
                "show_url": "www.baidu.com", "mt_id": 2, "mt_json": "{'title':'test_title'," \
                "'midpage_url':'http://m.midpage_url.com/from.do?channelId\u003d903251\u0026sub" \
                "ChannelId\u003d258914','pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic" \
                "/13b54b809ee44f7d64ffaf8e59d52860.jpg'}],'reserved':{'andersen_status':1}" \
                ", 'videoid':'12345678'}", "feed_ad_entity_tag": "拼多多", "feed_ad_entity_sign": \
                12345, "target_type":2}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        #additional_limit = '{"additional_limit":{"ov_limit_download":"2"}}'
        additional_limit = '{"ov_limit_download":2}'
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "additional_limit":additional_limit,
            "request_time":12345678
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "tianlu additional limit:ov_limit_download: 2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = 'set proxy common_info addi_limit:ov_limit_download: 2'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = 'target_type: 2'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBscKfield(self):
        """test bsc kfield"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"6"}, ' \
                '{"key":"scene","value":"1081000810003000"},' \
                '{"key":"bes_new_scene","value":"3"}' \
                ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":3,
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
                "DYNC_enable_bes_scene": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?mac_md5={{MAC_MD5}}&mac={{MAC}}&macnocolon=__MAC__',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "bes_scene is :[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get kfield_keys_info success! key[sce]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_Str = "general add k_field[sce]=[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_Str = "set asplog bes_scene is [3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testCommonFilterTransData(self):
        """testCommonFilterTransData"""
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"pic_csid": ["1111,1111", "2222,2222"], "idea_id": 31, "winfo_id": 31, \
                "user_id": 31, "atp_id": 111, "app_category": "1|behavior1|app_category", \
                "kw_pid": 110, "kw_cid": 120, "tb_category": "游戏", "bid_type": 1111, \
                "ocpc_level": 1112, "trans_type": 1113, "ocpc_bid": 1115, "trans_form": 0, \
                "is_ocpc_cancel_1stage": True, "ad_lib_src": 1, "title": "baichuan title1", \
                "title_sign": 12345678, "brand": "baichuan brand", "brand_sign": 87654321, \
                "desc": "baichuan ads desc", "target_url": "https://www.baidu.com", \
                "show_url": "www.baidu.com", "mt_id": 2, "mt_json": "{'title':'test_title'," \
                "'midpage_url':'http://m.midpage_url.com/from.do?channelId\u003d903251\u0026sub" \
                "ChannelId\u003d258914','pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic" \
                "/13b54b809ee44f7d64ffaf8e59d52860.jpg'}],'reserved':{'andersen_status':1}" \
                ", 'videoid':'12345678'}", "feed_ad_entity_tag": "拼多多", "feed_ad_entity_sign": \
                12345, "target_type":2}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        common_filter_trans_data = '{"cmatch_flow_type":"test_cmatch_flow_type"}'
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "common_filter_trans_data": common_filter_trans_data,
            "request_time":12345678
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = 'tianlu common_filter_trans_data[cmatch_flow_type: "test_cmatch_flow_type"]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'set common_filter_trans_data[cmatch: 545 cmatch_flow_type: "test_cmatch_flow_type"]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testGpsInfoToLog(self):
        """testGpsToLog"""
        confdict = {
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"0"}, ' \
                '{"key":"scene","value":"1081000810003000"}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1250,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;\
                    wosid:1;wbwsver:IE_explorer;wosver:windows;\
                    wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2;gps:12944520_4845495_40_131_1536574019000"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str = "im_res_print set gps_info[12944520_4845495_40_131_1536574019000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testZcBjhArticleTimeliness(self):
        """test zhongcao bjh article_nid timeliness"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"7"}, ' \
                '{"key":"scene","value":"1081000810003000"}' \
                ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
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
            "DYNC_zhongcao_article_tag": 1,
            }

        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id": 18367347, "bid_type": 2, "winfo_id": 18367347, \
            "plan_id": 18367347, "bid": 300, "idea_id": 18367347, "unit_id": 1111111111, "subject": "1234567", \
            "word_id": 1, "word": "test_word", "intent_package_info": {"query": "game"}}, \
        {"ad_type": 4, "mt_id": 3186, "user_id": 18367489, "bid_type": 2, "winfo_id": 18367489, \
        "plan_id": 18367489, "bid": 200, "idea_id": 18367489, "unit_id": 2222222222, "subject": "1234678", \
        "word_id": 2, "word": "second_word", "intent_package_info": {"query": "second"}}, \
        {"ad_type": 4, "mt_id": 3196, "user_id": 18367257, "bid_type": 2, "winfo_id": 18367257, \
        "plan_id": 18367257, "bid": 200, "idea_id": 18367257, "unit_id": 3333333333, "subject": "1234489", \
        "word_id": 2, "word": "third_word", "intent_package_info": {"query": "third"}}, \
        {"ad_type": 4, "mt_id": 4096, "user_id": 18367321, "bid_type": 2, "winfo_id": 18367321, \
        "plan_id": 18367321, "bid": 200, "idea_id": 18367321, "unit_id": 4444444444, "subject": "1234563", \
        "word_id": 2, "word": "fourth_word", "intent_package_info": {"query": "fourth"}}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        #set dict
        ad_unitid_to_article_info_dict = AdUnitidToArticleInfoDict()
        ad_unitid_to_article_info_dict.append(**{"unit_id": 1111111111,
        "article_nid": "[\t9769002332756662829\t9737351344240327553\t10423798985089709070\t]",
        "article_sign": "[\t182480343 3316585216\t1650254710 4023564092\t198701622 730455850\t]"
        })

        ad_unitid_to_article_info_dict.append(**{"unit_id": 2222222222,
        "article_nid": "[\t8975267796173669623\t9541091911785386779\t9857702126286874325\t]",
        "article_sign": "[\t2930648354 3155413543\t1919143607 3010848338\t393339448 1063678190\t]"
        })

        ad_unitid_to_article_info_dict.append(**{"unit_id": 3333333333,
        "article_nid": "[\t10006094624941046482\t10031459421991879100\t10649558379083524145\t]",
        "article_sign": "[\t2646989859 605094421\t2769411563 1537833479\t2769411563 1537833479\t]"
        })

        ad_unitid_to_article_info_dict.append(**{"unit_id": 5555555555,
        "article_nid": "[\t111111111111111\t10031459421991879100\t10649558379083524145\t]",
        "article_sign": "[\t22222 222222\t2769411563 1537833479\t2769411563 1537833479\t]"
        })

        self.t.feedas.setReloadFile(AdUnitidToArticleInfoDict, ad_unitid_to_article_info_dict)

        #set zc_bjh_article_timeliness_dict
        zc_bjh_article_timeliness_dict = ZcBjhArticleTimelinessDict()
        zc_bjh_article_timeliness_dict.append(**{"article_nid": "9769002332756662829",
        "public_time": 1589880506,
        "timeliness": 604800
        })

        zc_bjh_article_timeliness_dict.append(**{"article_nid": "8975267796173669623",
        "public_time": 1589880630,
        "timeliness": 604800
        })

        zc_bjh_article_timeliness_dict.append(**{"article_nid": "10006094624941046482",
        "public_time": 1577808000,
        "timeliness": 604800
        })

        self.t.feedas.setReloadFile(ZcBjhArticleTimelinessDict, zc_bjh_article_timeliness_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
    
        exp_str = "DYNC_zhongcao_article_tag is valid!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "zhongcao valid src config and zhongcao refresh_stateis not empty!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "zhongcao valid refresh_state!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "zhongcao valid unit_id found"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "check is_nid_time_valid : 8975267796173669623"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "article_nid in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testGetZcAdvNid(self):
        """test get zhongcao adv nid"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"7"}, ' \
                '{"key":"scene","value":"1081000810003000"}' \
                ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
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
            "DYNC_enable_zc_adv_nid": 1,
            }

        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id": 18367347, "bid_type": 2, "winfo_id": 18367347, \
            "plan_id": 18367347, "bid": 300, "idea_id": 18367347, "unit_id": 1111111111, "subject": "1234567", \
            "word_id": 1, "word": "test_word", "intent_package_info": {"query": "game"}}, \
        {"ad_type": 4, "mt_id": 3186, "user_id": 18367489, "bid_type": 2, "winfo_id": 18367489, \
        "plan_id": 18367489, "bid": 200, "idea_id": 18367489, "unit_id": 2222222222, "subject": "1234678", \
        "word_id": 2, "word": "second_word", "intent_package_info": {"query": "second"}}, \
        {"ad_type": 4, "mt_id": 3196, "user_id": 18367257, "bid_type": 2, "winfo_id": 18367257, \
        "plan_id": 18367257, "bid": 200, "idea_id": 18367257, "unit_id": 3333333333, "subject": "1234489", \
        "word_id": 2, "word": "third_word", "intent_package_info": {"query": "third"}}, \
        {"ad_type": 4, "mt_id": 4096, "user_id": 18367321, "bid_type": 2, "winfo_id": 18367321, \
        "plan_id": 18367321, "bid": 200, "idea_id": 18367321, "unit_id": 4444444444, "subject": "1234563", \
        "word_id": 2, "word": "fourth_word", "intent_package_info": {"query": "fourth"}}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        #set dict
        ad_unitid_to_article_info_dict = AdUnitidToArticleInfoDict()
        ad_unitid_to_article_info_dict.append(**{"unit_id": 1111111111,
        "article_nid": "[\t9769002332756662829\t9737351344240327553\t10423798985089709070\t]",
        "article_sign": "[\t182480343 3316585216\t1650254710 4023564092\t198701622 730455850\t]"
        })

        ad_unitid_to_article_info_dict.append(**{"unit_id": 2222222222,
        "article_nid": "[\t8975267796173669623\t9541091911785386779\t9857702126286874325\t]",
        "article_sign": "[\t2930648354 3155413543\t1919143607 3010848338\t393339448 1063678190\t]"
        })

        ad_unitid_to_article_info_dict.append(**{"unit_id": 3333333333,
        "article_nid": "[\t10006094624941046482\t10031459421991879100\t10649558379083524145\t]",
        "article_sign": "[\t2646989859 605094421\t2769411563 1537833479\t2769411563 1537833479\t]"
        })

        ad_unitid_to_article_info_dict.append(**{"unit_id": 4444444444,
        "article_nid": "[\t111111111111111\t10031459421991879100\t10649558379083524145\t]",
        "article_sign": "[\t22222 222222\t2769411563 1537833479\t2769411563 1537833479\t]"
        })

        self.t.feedas.setReloadFile(AdUnitidToArticleInfoDict, ad_unitid_to_article_info_dict)

        #set zc_bjh_article_timeliness_dict
        zc_bjh_article_timeliness_dict = ZcBjhArticleTimelinessDict()
        zc_bjh_article_timeliness_dict.append(**{"article_nid": "9769002332756662829",
        "public_time": 1590556741,
        "timeliness": 604800
        })

        zc_bjh_article_timeliness_dict.append(**{"article_nid": "8975267796173669623",
        "public_time": 1590556756,
        "timeliness": 604800
        })

        zc_bjh_article_timeliness_dict.append(**{"article_nid": "10006094624941046482",
        "public_time": 1590556776,
        "timeliness": 604800
        })

        zc_bjh_article_timeliness_dict.append(**{"article_nid": "111111111111111",
        "public_time": 1590556812,
        "timeliness": 604800
        })

        self.t.feedas.setReloadFile(ZcBjhArticleTimelinessDict, zc_bjh_article_timeliness_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
    
        exp_str = "DYNC_enable_zc_adv_nid is valid"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "zc_adv_nid valid unit_id found and valid dict data!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "zc_adv_nid valid refresh_state!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = " zc_cnt=(4|"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))		


    def testGetZcAdvNidTwo(self):
        """test get zhongcao adv nid when refresh_state is not 7"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"4"}, ' \
                '{"key":"scene","value":"1081000810003000"}' \
                ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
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
            "DYNC_enable_zc_adv_nid": 1,
            }

        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id": 18367347, "bid_type": 2, "winfo_id": 18367347, \
            "plan_id": 18367347, "bid": 300, "idea_id": 18367347, "unit_id": 1111111111, "subject": "1234567", \
            "word_id": 1, "word": "test_word", "intent_package_info": {"query": "game"}}, \
        {"ad_type": 4, "mt_id": 3186, "user_id": 18367489, "bid_type": 2, "winfo_id": 18367489, \
        "plan_id": 18367489, "bid": 200, "idea_id": 18367489, "unit_id": 2222222222, "subject": "1234678", \
        "word_id": 2, "word": "second_word", "intent_package_info": {"query": "second"}}, \
        {"ad_type": 4, "mt_id": 3196, "user_id": 18367257, "bid_type": 2, "winfo_id": 18367257, \
        "plan_id": 18367257, "bid": 200, "idea_id": 18367257, "unit_id": 3333333333, "subject": "1234489", \
        "word_id": 2, "word": "third_word", "intent_package_info": {"query": "third"}}, \
        {"ad_type": 4, "mt_id": 4096, "user_id": 18367321, "bid_type": 2, "winfo_id": 18367321, \
        "plan_id": 18367321, "bid": 200, "idea_id": 18367321, "unit_id": 4444444444, "subject": "1234563", \
        "word_id": 2, "word": "fourth_word", "intent_package_info": {"query": "fourth"}}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        #set dict
        ad_unitid_to_article_info_dict = AdUnitidToArticleInfoDict()
        ad_unitid_to_article_info_dict.append(**{"unit_id": 1111111111,
        "article_nid": "[\t9769002332756662829\t9737351344240327553\t10423798985089709070\t]",
        "article_sign": "[\t182480343 3316585216\t1650254710 4023564092\t198701622 730455850\t]"
        })

        ad_unitid_to_article_info_dict.append(**{"unit_id": 2222222222,
        "article_nid": "[\t8975267796173669623\t9541091911785386779\t9857702126286874325\t]",
        "article_sign": "[\t2930648354 3155413543\t1919143607 3010848338\t393339448 1063678190\t]"
        })

        ad_unitid_to_article_info_dict.append(**{"unit_id": 3333333333,
        "article_nid": "[\t10006094624941046482\t10031459421991879100\t10649558379083524145\t]",
        "article_sign": "[\t2646989859 605094421\t2769411563 1537833479\t2769411563 1537833479\t]"
        })

        ad_unitid_to_article_info_dict.append(**{"unit_id": 4444444444,
        "article_nid": "[\t111111111111111\t10031459421991879100\t10649558379083524145\t]",
        "article_sign": "[\t22222 222222\t2769411563 1537833479\t2769411563 1537833479\t]"
        })

        self.t.feedas.setReloadFile(AdUnitidToArticleInfoDict, ad_unitid_to_article_info_dict)

        #set zc_bjh_article_timeliness_dict
        zc_bjh_article_timeliness_dict = ZcBjhArticleTimelinessDict()
        zc_bjh_article_timeliness_dict.append(**{"article_nid": "9769002332756662829",
        "public_time": 1590556741,
        "timeliness": 604800
        })

        zc_bjh_article_timeliness_dict.append(**{"article_nid": "8975267796173669623",
        "public_time": 1590556756,
        "timeliness": 604800
        })

        zc_bjh_article_timeliness_dict.append(**{"article_nid": "10006094624941046482",
        "public_time": 1590556776,
        "timeliness": 604800
        })

        zc_bjh_article_timeliness_dict.append(**{"article_nid": "111111111111111",
        "public_time": 1590556812,
        "timeliness": 604800
        })

        self.t.feedas.setReloadFile(ZcBjhArticleTimelinessDict, zc_bjh_article_timeliness_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
    
        exp_str = "DYNC_enable_zc_adv_nid is valid"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "first rank refresh_state is not valid and can not push caowen article"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "zc_adv_nid valid unit_id found and valid dict data!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "zc_adv_nid valid refresh_state!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = " zc_cnt=(3|"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))		

    def testGetZcAdvNidThree(self):
        """test get zhongcao adv nid when refresh_state is not 7 and rank 3 do not have nid"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"4"}, ' \
                '{"key":"scene","value":"1081000810003000"}' \
                ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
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
            "DYNC_enable_zc_adv_nid": 1,
            }

        self.t.feedas.setConfsValue("switches", **confdict)

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id": 18367347, "bid_type": 2, "winfo_id": 18367347, \
            "plan_id": 18367347, "bid": 300, "idea_id": 18367347, "unit_id": 1111111111, "subject": "1234567", \
            "word_id": 1, "word": "test_word", "intent_package_info": {"query": "game"}}, \
        {"ad_type": 4, "mt_id": 3186, "user_id": 18367489, "bid_type": 2, "winfo_id": 18367489, \
        "plan_id": 18367489, "bid": 200, "idea_id": 18367489, "unit_id": 2222222222, "subject": "1234678", \
        "word_id": 2, "word": "second_word", "intent_package_info": {"query": "second"}}, \
        {"ad_type": 4, "mt_id": 3196, "user_id": 18367257, "bid_type": 2, "winfo_id": 18367257, \
        "plan_id": 18367257, "bid": 200, "idea_id": 18367257, "unit_id": 3333333333, "subject": "1234489", \
        "word_id": 2, "word": "third_word", "intent_package_info": {"query": "third"}}, \
        {"ad_type": 4, "mt_id": 4096, "user_id": 18367321, "bid_type": 2, "winfo_id": 18367321, \
        "plan_id": 18367321, "bid": 200, "idea_id": 18367321, "unit_id": 4444444444, "subject": "1234563", \
        "word_id": 2, "word": "fourth_word", "intent_package_info": {"query": "fourth"}}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        #set dict
        ad_unitid_to_article_info_dict = AdUnitidToArticleInfoDict()
        ad_unitid_to_article_info_dict.append(**{"unit_id": 1111111111,
        "article_nid": "[\t9769002332756662829\t9737351344240327553\t10423798985089709070\t]",
        "article_sign": "[\t182480343 3316585216\t1650254710 4023564092\t198701622 730455850\t]"
        })

        ad_unitid_to_article_info_dict.append(**{"unit_id": 2222222222,
        "article_nid": "[\t8975267796173669623\t9541091911785386779\t9857702126286874325\t]",
        "article_sign": "[\t2930648354 3155413543\t1919143607 3010848338\t393339448 1063678190\t]"
        })

        ad_unitid_to_article_info_dict.append(**{"unit_id": 3333333333,
        "article_nid": "[\t10006094624941046482\t10031459421991879100\t10649558379083524145\t]",
        "article_sign": "[\t2646989859 605094421\t2769411563 1537833479\t2769411563 1537833479\t]"
        })

        ad_unitid_to_article_info_dict.append(**{"unit_id": 4444444444,
        "article_nid": "[\t111111111111111\t10031459421991879100\t10649558379083524145\t]",
        "article_sign": "[\t22222 222222\t2769411563 1537833479\t2769411563 1537833479\t]"
        })

        self.t.feedas.setReloadFile(AdUnitidToArticleInfoDict, ad_unitid_to_article_info_dict)

        #set zc_bjh_article_timeliness_dict
        zc_bjh_article_timeliness_dict = ZcBjhArticleTimelinessDict()
        zc_bjh_article_timeliness_dict.append(**{"article_nid": "9769002332756662829",
        "public_time": 1590556741,
        "timeliness": 604800
        })

        zc_bjh_article_timeliness_dict.append(**{"article_nid": "8975267796173669623",
        "public_time": 1590556756,
        "timeliness": 604800
        })

        zc_bjh_article_timeliness_dict.append(**{"article_nid": "10006094624941046482",
        "public_time": 1590556776,
        "timeliness": 604800
        })

        self.t.feedas.setReloadFile(ZcBjhArticleTimelinessDict, zc_bjh_article_timeliness_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
    
        exp_str = "DYNC_enable_zc_adv_nid is valid"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set article_nid and article_sign NULL"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "zc_adv_nid valid unit_id found and valid dict data!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "zc_adv_nid valid refresh_state!"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = " zc_cnt=(3|"
        AssertTrue(self.t.checker.checkNoticeLogfromStr(exp_str))		

    def testScreenSizeWildcard(self):
        """test screen size wildcard"""
        confdict = {
                "DYNC_enable_parse_user_device_mac": 1,
                "DYNC_add_new_mac_format": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        confdict = {
            "search_id":"123456789",
            "req_print":"screenheight:900;screenwidth:1600",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"android_id\",\"value\":\"test_android_id\"},"
                "{\"key\":\"mac\",\"value\":\"\"},"
                "{\"key\":\"cpc_anti_ck\",\"value\":\"1\"},"
                "{\"key\":\"oaid_v\",\"value\":\"467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c\"},"
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"}"
            "]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "target_url":"www.baidu.com",
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?mac_md5={{MAC_MD5}}&mac={{MAC}}&macnocolon=__MAC__&s=__SIZE__&i={{SIZE}}',\
                    'url':'www.baidu.com',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "aspreq_data.mac =[] from general_trans_data, mac_md5 =[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse screen height : [900]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "parse screen width : [1600]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mac_md5=NULL&mac=NULL"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "s=1600_900&i=1600_900"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testCaidWildcard1(self):
        """test caid wildcard"""
        confdict = {
                "DYNC_configurable_wildcard_from_afd":1,
                "DYNC_wildcard_url_encode":1,
                "DYNC_add_aaid":1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        caid = '[{\\"vendor\\":\\"0\\",\\"generateTime\\":\\"1605515747\\",\\"caid\\":[{\\"version\\":\\"01\\",\\"caid\\":\\"BFB405DC6C3B16E8B1BA40BCD3A7C7C4\\"},{\\"version\\":\\"00\\",\\"caid\\":\\"00_DBE004E8793AB1A7D42E19DF646A364E_D6D5C80AB05EDCFFB98301C15711057A\\"}]},{\\"vendor\\":\\"2\\",\\"generateTime\\":\\"1605515747\\",\\"caid\\":[{\\"version\\":\\"20200901\\",\\"caid\\":\\"f949f306494646edfee0f939698e1fb8\\"},{\\"version\\":\\"20200101\\",\\"caid\\":\\"f949f306494646edfee0f939698e1fb8\\"}]}]'
        #caid = '[{"vendor":"0","generateTime":"1605515747","caid":[{"version":"01","caid":"BFB405DC6C3B16E8B1BA40B CD3A7C7C4"},{"version":"00","caid":" 00_DBE004E8793AB1A7D42E19DF646A364E_D6D5C80AB05EDCFFB98301C15711057A"}]},{"vendor":"1", "generateTime":"1605515747","caid":[{"version":"20200901","caid":"f949f306494646edfee0f939698e1fb8" },{"version":"20200101","caid":"f949f306494646edfee0f939698e1fb8"}]}]'
        confdict = {
            "search_id":"123456789",
            "req_print":"screenheight:900;screenwidth:1600",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"android_id\",\"value\":\"test_android_id\"},"
                "{\"key\":\"mac\",\"value\":\"\"},"
                "{\"key\":\"cpc_anti_ck\",\"value\":\"1\"},"
                "{\"key\":\"caid\",\"value\":\"" + caid + "\"}," +
                "{\"key\":\"device_info\",\"value\":\"32123\"},"
                "{\"key\":\"oaid_v\",\"value\":\"467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c\"},"
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"}"
            "]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "target_url":"www.baidu.com",
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?c1=__CAID__&c2={{CAID}}&d1=__DEVICE_INFO__&d2={{DEVICE_INFO}}',\
                    'url':'www.baidu.com',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = 'aspreq_data.caid_json =[[{"caid":[{"caid":"BFB4'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'aaid_json =[[{"caid":[{"caid":"f949f30649'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'aaid_json wildcard is'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testCaidWildcard(self):
        """test caid wildcard"""
        confdict = {
                "DYNC_configurable_wildcard_from_afd":1,
                "DYNC_wildcard_url_encode":1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        caid = '[{\\"vendor\\":\\"0\\",\\"generateTime\\":\\"1605515747\\",\\"caid\\":[{\\"version\\":\\"01\\",\\"caid\\":\\"BFB405DC6C3B16E8B1BA40BCD3A7C7C4\\"},{\\"version\\":\\"00\\",\\"caid\\":\\"00_DBE004E8793AB1A7D42E19DF646A364E_D6D5C80AB05EDCFFB98301C15711057A\\"}]},{\\"vendor\\":\\"1\\",\\"generateTime\\":\\"1605515747\\",\\"caid\\":[{\\"version\\":\\"20200901\\",\\"caid\\":\\"f949f306494646edfee0f939698e1fb8\\"},{\\"version\\":\\"20200101\\",\\"caid\\":\\"f949f306494646edfee0f939698e1fb8\\"}]}]'
        #caid = '[{"vendor":"0","generateTime":"1605515747","caid":[{"version":"01","caid":"BFB405DC6C3B16E8B1BA40B CD3A7C7C4"},{"version":"00","caid":" 00_DBE004E8793AB1A7D42E19DF646A364E_D6D5C80AB05EDCFFB98301C15711057A"}]},{"vendor":"1", "generateTime":"1605515747","caid":[{"version":"20200901","caid":"f949f306494646edfee0f939698e1fb8" },{"version":"20200101","caid":"f949f306494646edfee0f939698e1fb8"}]}]'
        confdict = {
            "search_id":"123456789",
            "req_print":"screenheight:900;screenwidth:1600",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"android_id\",\"value\":\"test_android_id\"},"
                "{\"key\":\"mac\",\"value\":\"\"},"
                "{\"key\":\"cpc_anti_ck\",\"value\":\"1\"},"
                "{\"key\":\"caid\",\"value\":\"" + caid + "\"}," +
                "{\"key\":\"device_info\",\"value\":\"32123\"},"
                "{\"key\":\"oaid_v\",\"value\":\"467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c\"},"
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"}"
            "]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "target_url":"www.baidu.com",
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?c1=__CAID__&c2={{CAID}}&d1=__DEVICE_INFO__&d2={{DEVICE_INFO}}',\
                    'url':'www.baidu.com',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "configurable_wildcard wildcard[{{DEVICE_INFO}}] map_key[device_info] value[32123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "configurable_wildcard wildcard[__DEVICE_INFO__] map_key[device_info] value[32123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = '[parse_caid] aspreq_data.caid_json =[[{"vendor":"0",'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[debug_print] caid_company_group_t vendor[0], generateTime[1605515747] "\
        "caid_version_group_vec size[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "[debug_print] caid_version_group_t version[01], caid[BFB405DC6C3B16E8B1BA40BCD3A7C7C4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "caid_json wildcard is[%5B%7B%22vendor%22%3A%220%22%2C%22generateTime"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testSendRtaInfoToProxy(self):
        """testSendRtaInfoToProxy"""
        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"oaid_v\",\"value\":\"467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c\"},"
                "{\"key\":\"device_id\",\"value\":\"\"}"
            "]}",
            "request_time":12345678
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {
                "DYNC_url_wildcard_oaid": 1,
                "DYNC_rta_to_feedproxy": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "is_rta": True,
                    "rta_user_score": 66,
                    "word":"test_word", 
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?oaid={{OAID_MD5}}&oaid1=__OAID_MD5__',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "set_is_already_request_rta[false]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set_user_ipv4_str[127.0.0.1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "set oaid[467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c] to feedproxy"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get is_rta[1] rta_user_score[66] from proxy"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testAutoBidPersonalized(self):
        """ test testAutoBidPersonalized """
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"pic_csid": ["1111,1111", "2222,2222"], "idea_id": 31, "winfo_id": 31, \
                "user_id": 31, "atp_id": 111, "app_category": "1|behavior1|app_category", \
                "kw_pid": 110, "kw_cid": 120, "tb_category": "游戏", "bid_type": 1111, \
                "ocpc_level": 1112, "trans_type": 1113, "ocpc_bid": 1115, "trans_form": 0, \
                "is_ocpc_cancel_1stage": True, "ad_lib_src": 1, "title": "baichuan title1", \
                "title_sign": 12345678, "brand": "baichuan brand", "brand_sign": 87654321, \
                "desc": "baichuan ads desc", "target_url": "https://www.baidu.com", \
                "show_url": "www.baidu.com", "mt_id": 2, "mt_json": "{'title':'test_title'," \
                "'midpage_url':'http://m.midpage_url.com/from.do?channelId\u003d903251\u0026sub" \
                "ChannelId\u003d258914','pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic" \
                "/13b54b809ee44f7d64ffaf8e59d52860.jpg'}],'reserved':{'andersen_status':1}" \
                ", 'videoid':'12345678'}", "feed_ad_entity_tag": "拼多多", "feed_ad_entity_sign": \
                12345, "auto_bid_lower_bound": 200}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
       
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_als_add_new_field", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_is_ocpc_cancel_1stage_from_bs", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_andersen_status_from_bs", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_feed_ad_entity_tag_als", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_feed_ad_entity_tag_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_add_feed_ad_entity_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_autobid_info_shitu", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_autobid_strategy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_deep_autobid_field", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_as_use_autobid_field", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_autobid_personalized", "1")
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "autobid_per info into shitu 0|0|200|0|0|0|200|0|0|0|0|0|0|0|1.000000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def testWildcardMobileModelNull(self):
        """testWildcardMobileModelNull"""
        confdict = {
            "DYNC_configurable_wildcard_from_afd": 1,
            "DYNC_wildcard_url_encode": 1,
            "DYNC_add_wildcard_mobile_model": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        confdict = {
            "search_id": "123456789",
            "general_trans_data": "{\"data_type\":\"tieba\",\"trans_info_list\":["
            "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
            "{\"key\":\"forum_name\",\"value\":\"test1\"},"
            "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
            "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
            "{\"key\":\"page_name\", \"value\":\"FRS\"},"
            "{\"key\":\"thread_title\",\"value\":\"test4\"},"
            "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
            "{\"key\":\"android_id\",\"value\":\"test_android_id\"},"
            "{\"key\":\"mac\",\"value\":\"\"},"
            "{\"key\":\"cpc_anti_ck\",\"value\":\"1\"},"
            "{\"key\":\"device_info\",\"value\":\"32123\"},"
            "{\"key\":\"oaid_v\",\"value\":\"467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c\"},"
            "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"}"
            "]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                   "mt_id": 3176,
                   "user_id": 18367347,
                   "bid_type": 2,
                   "winfo_id": 18367347,
                   "plan_id": 18367347,
                   "bid": 300,
                   "idea_id": 18367347,
                   "unit_id": 18367347,
                   "subject": "1234567",
                   "word_id": 1,
                   "word": "test_word",
                   "target_url": "www.baidu.com",
                   "intent_package_info": {"query": "game"},
                   "general_trans_info": {"has_league": 1, "app_info": "test_app_info"},
                   "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?d1=__MODEL__&d2={{MODEL}}',\
                    'url':'www.baidu.com',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "mobile_model wildcard is []"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get string[{{MODEL}}] in asp_url_wildcard_map, url has been changed to "\
                    "[http://www.monitor.com/?d1=__MODEL__&d2=NULL]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get string[__MODEL__] in asp_url_wildcard_map, url has been changed to "\
                    "[http://www.monitor.com/?d1=NULL&d2=NULL]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testWildcardMobileModel(self):
        """testWildcardMobileModel"""
        confdict = {
            "DYNC_configurable_wildcard_from_afd": 1,
            "DYNC_wildcard_url_encode": 1,
            "DYNC_add_wildcard_mobile_model": 1,
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        confdict = {
            "search_id": "123456789",
            "general_trans_data": "{\"data_type\":\"tieba\",\"trans_info_list\":["
            "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
            "{\"key\":\"forum_name\",\"value\":\"test1\"},"
            "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
            "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
            "{\"key\":\"page_name\", \"value\":\"FRS\"},"
            "{\"key\":\"thread_title\",\"value\":\"test4\"},"
            "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
            "{\"key\":\"android_id\",\"value\":\"test_android_id\"},"
            "{\"key\":\"mac\",\"value\":\"\"},"
            "{\"key\":\"cpc_anti_ck\",\"value\":\"1\"},"
            "{\"key\":\"device_info\",\"value\":\"32123\"},"
            "{\"key\":\"oaid_v\",\"value\":\"467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c\"},"
            "{\"key\":\"mobile_model\",\"value\":\"iPhone13 Pro Max\"},"
            "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"}"
            "]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                   "mt_id": 3176,
                   "user_id": 18367347,
                   "bid_type": 2,
                   "winfo_id": 18367347,
                   "plan_id": 18367347,
                   "bid": 300,
                   "idea_id": 18367347,
                   "unit_id": 18367347,
                   "subject": "1234567",
                   "word_id": 1,
                   "word": "test_word",
                   "target_url": "www.baidu.com",
                   "intent_package_info": {"query": "game"},
                   "general_trans_info": {"has_league": 1, "app_info": "test_app_info"},
                   "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?d1=__MODEL__&d2={{MODEL}}',\
                    'url':'www.baidu.com',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "mobile_model wildcard is [iPhone13+Pro+Max]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get string[{{MODEL}}] in asp_url_wildcard_map, url has been changed to "\
                    "[http://www.monitor.com/?d1=__MODEL__&d2=iPhone13+Pro+Max]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get string[__MODEL__] in asp_url_wildcard_map, url has been changed to "\
                    "[http://www.monitor.com/?d1=iPhone13+Pro+Max&d2=iPhone13+Pro+Max]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testUtBtWildcard(self):
        """test caid wildcard"""
        confdict = {
                "DYNC_configurable_wildcard_from_afd":1,
                "DYNC_wildcard_url_encode":1,
                "DYNC_wildcard_ut_bt_restrict_user":1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        confdict = {
            "search_id":"123456789",
            "req_print":"screenheight:900;screenwidth:1600",
            "general_trans_data":"{\"data_type\":\"tieba\",\"trans_info_list\":["
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"android_id\",\"value\":\"test_android_id\"},"
                "{\"key\":\"mac\",\"value\":\"\"},"
                "{\"key\":\"boot_sec_time\",\"value\":\"123\"},"
                "{\"key\":\"cpc_anti_ck\",\"value\":\"1\"},"
                "{\"key\":\"device_info\",\"value\":\"32123\"},"
                "{\"key\":\"oaid_v\",\"value\":\"467b7fef-ebfe-4f77-fdc6-ddefcbdfef5c\"},"
                "{\"key\":\"device_id\",\"value\":\"asdfasdfasdfasdfa123\"}"
            "]}",
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)
        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4,
                    "mt_id": 3176,
                    "user_id":18367347, 
                    "bid_type": 2, 
                    "winfo_id": 18367347, 
                    "plan_id": 18367347, 
                    "bid": 300, 
                    "idea_id": 18367347, 
                    "unit_id": 18367347, 
                    "subject": "1234567",
                    "word_id": 1, 
                    "word":"test_word", 
                    "target_url":"www.baidu.com",
                    "intent_package_info":{"query":"game"}, 
                    "general_trans_info":{"has_league": 1, "app_info": "test_app_info"},
                    "mt_json": "{'title':'网易和风匠心巨制[阴阳师]好玩的不要不要的手游,下载有礼相送哦~',\
                    'pictures':[{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/137bb6c9d4b227a45d07a51ebac36401.png'},\
                    {'image':'http://img3.178.com/shouyou/2016/07/15/1/4f5e6f626175776cf6461b83401e37eb.png'}],\
                    'brand':'网易游戏',\
                    'monitor_url':'http://www.monitor.com/?d1=__BT__',\
                    'url':'www.baidu.com',\
                    'app_url':'http://www.app.com/1',\
                    'url_type':2,\
                    'app_version':6.6,\
                    'doc_id':'123456',\
                    'apk_name':'阴阳师1.0.apk',\
                    'app_name':'阴阳师',\
                    'reserved':{'siteid':666888, 'sjhAppid':1}}"
                   }]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "configurable_wildcard wildcard[__BT__] map_key[boot_sec_time] value[123]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "skip replace ut bt for userid[18367347] is not in dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesFeedcsid(self):
        """testBesFeedcsid"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"scene","value":"1081000810003000"}' \
                ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_feed_csid", "1")

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id": 18367347, "bid_type": 2, "winfo_id": 18367347, 
            "plan_id": 18367347, "bid": 300, "idea_id": 18367347, "unit_id": 18367347, "subject": "1234567", 
            "word_id": 1, "word": "test_word", "intent_package_info": {"query": "mp3"}, "match_type": 1,
            "pic_csid": ["1111,1111", "2222,2222"]}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "im_ad_print bes feed_csid"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv user[18367347] add feed csid[4771708666967]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv user[18367347] add feed csid[9543417333934]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def testOneClickLift(self):
        """testOneClickLift"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"scene","value":"1081000810003000"}' \
                ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_fix_one_click_lift_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_feed_csid", "1")

        # set feedproxy stub
        feedproxydata = FeedAsFeedProxyStubData()
        update = [{"ad_type": 4, "mt_id": 3176, "user_id": 18367347, "bid_type": 2, "winfo_id": 18367347, 
            "plan_id": 18367347, "bid": 300, "idea_id": 18367347, "unit_id": 18367347, "subject": "1234567", 
            "word_id": 1, "word": "test_word", "intent_package_info": {"query": "mp3"}, "match_type": 1,
            "pic_csid": ["1111,1111", "2222,2222"]}]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "asp_log adv[18367347] set lift_budget[0_0_0_0.0000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testReplacedMediaID(self):
        """testReplacedMediaID"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"scene","value":"1081000810003000"}' \
                ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_media_id_mapping_by_userid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_media_id_update_in_kfield", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_monitor_url_add_media_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adv_wildcard_url_replace", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_replace_media_id_in_monitor_url", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_tu_to_media_id_update", "1")


        # set feedproxy stub
#        feedproxydata = FeedAsFeedProxyStubData()
#        update = [{"ad_type": 4, "mt_id": 3176, "user_id": 18367347, "bid_type": 2, "winfo_id": 18367347, 
#            "plan_id": 18367347, "bid": 300, "idea_id": 18367347, "unit_id": 18367347, "subject": "1234567", 
#            "word_id": 1, "word": "test_word", "intent_package_info": {"query": "mp3"}, "match_type": 1,
#            "pic_csid": ["1111,1111", "2222,2222"]}]
#        feedproxydata.setAd(len(update), update)
#        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.ModifyConfByCfmod("global_params", "aspreq_wildcards", 
                "{{OS}},{{IP}},{{IDFA}},{{ANDROID_ID}},{{MEDIA_ID}}")
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":1, "ad_lib_src":0,
                "title":"test_name",
                "desc":"aaa", 
                "target_url":"", 
                "show_url":"",
                "mt_id": 16511, 
                "mt_json": "{'title':'test_name','pictures':\
                [{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'}],\
                'brand':'game',\
                'monitor_url':'http://www.monitor.com/?idfa={{IDFA}}&android_id={{ANDROID_ID}}&media_id={{MEDIA_ID}}',\
                'app_url':'http://www.app.com/1','url_type':2}"},
                {"user_id":2, "ad_lib_src":4,
                "title":"test_name",
                "desc":"aaa", 
                "target_url":"", 
                "show_url":"",
                "mt_id": 16511, 
                "mt_json": "{'title':'test_name','pictures':\
                [{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'}],\
                'brand':'game',\
                'monitor_url':'http://www.monitor.com/?idfa={{IDFA}}&os={{OS}}&media_id={{MEDIA_ID}}',\
                'app_url':'http://www.app.com/1','url_type':2}"}
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        tu_to_media_id_dict = TuMappingMediaIdUpdate()
        tu_to_media_id_dict.append(**{"src_id": 1092, "tu": "test_tu", "media_id": "[\t10002\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1092, "tu": "*", "media_id": "[\t0\t]"})
        self.t.feedas.setReloadFile(TuMappingMediaIdUpdate, tu_to_media_id_dict)

        media_id_mapping_dict = MediaIdMappingDict()
        media_id_mapping_dict.append(**{"wosid":0, "userid": 18367347, "cur_media_id": 1288, \
                                    "tu": "*", "media_id_list": "1000,1001,1002,1003,1004,1005", \
                                                        "probability": "0.0,0.0,0.0,0.0,0.0,1.0"})
        media_id_mapping_dict.append(**{"wosid":0, "userid": 18367347, "cur_media_id": 0, \
                                    "tu": "*", "media_id_list": "1000,1001,1002,1003,1004,1005", \
                                                        "probability": "0.0,0.0,0.0,0.0,0.0,1.0"})
        media_id_mapping_dict.append(**{"wosid":0, "userid": 2, "cur_media_id": 1288, \
                                    "tu": "*", "media_id_list": "1000,1001,1002,1003,1004,1005", \
                                                        "probability": "0.0,0.0,0.0,0.0,0.0,1.0"})
        media_id_mapping_dict.append(**{"wosid":0, "userid": 2, "cur_media_id": 0, \
                                    "tu": "*", "media_id_list": "1000,1001,1002,1003,1004,1005", \
                                                        "probability": "0.0,0.0,0.0,0.0,0.0,1.0"})
        self.t.feedas.setReloadFile(MediaIdMappingDict, media_id_mapping_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "add media_id_by_user[1005] into k_field"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "replace_media_id, get string[{{MEDIA_ID}}] in asp_url_wildcard_map, " \
                    "url has been changed to [http://www.monitor.com/?idfa=NULL&os=1&media_id=1005] " \
                    "for userid [2] ftype [4]"

        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testBesUseridUpdateUa(self):
        """testBesUseridUpdateUa"""

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "entity_id": 11, "bid": 300, "title":"aaa", "desc":"love 2 ads desc", \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'width':370, 'height':245, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'monitor_url':'http://www.monitor.com/?d1={{MODEL}}&ua={{UA}}', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "entity_id": 22, "bid": 300, "title":"zhen", "desc":"bbbb", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'monitor_url':'http://www.monitor.com/?d1={{MODEL}}&ua={{UA}}', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "entity_id": 33, "bid": 300, "title":"lian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'monitor_url':'http://www.monitor.com/?d1={{MODEL}}&ua={{UA}}', \
                'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "idea_id":4, "pic_transform_flag": 1, \
                "entity_id": 44, "bid": 300, "title":"lian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'monitor_url':'http://www.monitor.com/?d1={{MODEL}}&ua={{UA}}', \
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
                "{\"key\": \"android_id\", \"value\": \"test_android_id\"},"
                "{\"key\": \"device_id\", \"value\": \"12345678901234567890123456789012\"},"
                "{\"key\": \"os_version\", \"value\": \"7.4.1\"},"
                "{\"key\": \"android_version\", \"value\": \"10.0.1\"},"
                "{\"key\": \"encoded_ua_new\", \"value\": \"oppo111 os12345 test\"},"
                "{\"key\": \"mobile_model\", \"value\": \"huawei mate 60\"},"
                "{\"key\":\"fenrun_1251\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1251_tu\"},"
                "{\"key\": \"app_sid\", \"value\": \"1251_appsid\"}]},"
                "{\"key\":\"min_cpm\", \"value\":\"50\"}]}",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:7.4.1;wbwsid:800;wpt:2;\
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

        confdict = {
                "DYNC_enable_uas":"1",
                "DYNC_enable_intentservice":"1",
                "DYNC_feedproxy_switch":"1", 
                "DYNC_add_new_download_url":"1",
                "DYNC_enable_as_fill_apk_name":"1",
                "DYNC_add_wildcard_mobile_model":"1",
                "DYNC_bes_entityid_replace_ua":"1",
                "DYNC_wildcard_url_encode":"1",
                "DYNC_exposure_url_enable":"1",
                "DYNC_wildcards_add_os_type":"1",
                "DYNC_os_version_into_k":"1",
                "DYNC_get_enetity_id_from_proxy":"1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        bes_entityid_replace_ua_dict = BesEntityidUpdateUaDict()
        bes_entityid_replace_ua_dict.append(**{"entity_id":"11", "app_sid":"1251_appsid", 
                "tu":"*", "mobile_model":"huawei mate 60", 
                "os_version":"7.4.1", "ua":"11_huawei mate 60_7.4.1_ua"})
        bes_entityid_replace_ua_dict.append(**{"entity_id":"22", "app_sid":"1251_appsid", 
                "tu":"1251_tu", "mobile_model":"huawei mate 50", 
                "os_version":"7.4.1", "ua":"22_huawei mate 50_7.4.1_ua"})
        self.t.feedas.setReloadFile(BesEntityidUpdateUaDict, bes_entityid_replace_ua_dict)
        

        self.t.feedas.restart()
        self.t.tester.sendReq()

        #req_process 阶段appsid、tu、解析机型、系统版本、ua字段
        exp_str = "src_id[1251] app_sid[1251_appsid]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "set tu[1251_tu]to goldengate"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mobile_model wildcard is [huawei+mate+60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "os_version is [7.4.1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get encoded_ua_new[oppo111 os12345 test]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ##测试功能
        exp_str = "replace url with [{{UA}}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        ##adv1 app_sid * 命中词表，替换UA
        exp_str = "adv[1], entity_id[11], app_sid[1251_appsid], tu[1251_tu], mobile_model[huawei mate 60], "\
                "android_version[7.4.1], os_version[7.4.1] seek bes_entityid_replace_ua_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "replace_ua get string[{{UA}}] in asp_url_wildcard_map, url has been changed to "\
                "[http://www.monitor.com/?d1={{MODEL}}&ua=11_huawei mate 60_7.4.1_ua] for userid [1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ##adv2 未命中词表 不替换ua
        exp_str = "adv[2], entity_id[22], app_sid[1251_appsid], tu[1251_tu], mobile_model[huawei mate 60], "\
                "android_version[7.4.1], os_version[7.4.1] seek bes_entityid_replace_ua_dict"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "get string[{{UA}}] in asp_url_wildcard_map, url has been changed to "\
                "[http://www.monitor.com/?d1={{MODEL}}&ua=oppo111 os12345 test]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ##最终monitor_url
        exp_str = "monitor_url[http://www.monitor.com/?d1=huawei+mate+60&ua=11_huawei mate 60_7.4.1_ua]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "monitor_url[http://www.monitor.com/?d1=huawei+mate+60&ua=oppo111 os12345 test]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def testBesUseridRegenerateUaAllIos(self):
        """testBesUseridRegenerateUa"""

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "entity_id": 11, "bid": 300, "title":"aaa", "desc":"love 2 ads desc", \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'width':370, 'height':245, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'monitor_url':'http://www.monitor.com/?d1={{MODEL}}&ua={{UA}}', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "entity_id": 22, "bid": 300, "title":"zhen", "desc":"bbbb", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'monitor_url':'http://www.monitor.com/?d1={{MODEL}}&ua={{UA}}', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "entity_id": 33, "bid": 300, "title":"lian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'monitor_url':'http://www.monitor.com/?d1={{MODEL}}&ua={{UA}}', \
                'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "idea_id":4, "pic_transform_flag": 1, \
                "entity_id": 44, "bid": 300, "title":"lian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'monitor_url':'http://www.monitor.com/?d1={{MODEL}}&ua={{UA}}', \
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
                "{\"key\": \"android_id\", \"value\": \"test_android_id\"},"
                "{\"key\": \"device_id\", \"value\": \"12345678901234567890123456789012\"},"
                "{\"key\": \"os_version\", \"value\": \"7.4.1\"},"
                "{\"key\": \"android_version\", \"value\": \"10.0.1\"},"
                "{\"key\": \"encoded_ua_new\", \"value\": \"oppo111 os12345 test\"},"
                "{\"key\": \"mobile_model\", \"value\": \"huawei mate 60\"},"
                "{\"key\":\"fenrun_1251\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1251_tu\"},"
                "{\"key\": \"app_sid\", \"value\": \"1251_appsid\"}]},"
                "{\"key\":\"min_cpm\", \"value\":\"50\"}]}",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:7.4.1;wbwsid:800;wpt:2;\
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

        confdict = {
                "DYNC_enable_uas":"1",
                "DYNC_enable_intentservice":"1",
                "DYNC_feedproxy_switch":"1", 
                "DYNC_add_new_download_url":"1",
                "DYNC_enable_as_fill_apk_name":"1",
                "DYNC_add_wildcard_mobile_model":"1",
                "DYNC_bes_entityid_replace_ua":"1",
                "DYNC_wildcard_url_encode":"1",
                "DYNC_exposure_url_enable":"1",
                "DYNC_wildcards_add_os_type":"1",
                "DYNC_os_version_into_k":"1",
                "DYNC_get_enetity_id_from_proxy":"1",
                "DYNC_enable_bes_userid_regenerate_ua":"1",
                "DYNC_enable_ios_all_take_effect_new_ua":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        bes_entityid_replace_ua_dict = EntityidTuRegenerateUaDict()
     #   bes_entityid_replace_ua_dict.append(**{"entity_id":"11", "user_id":"1", "app_sid":"1251_appsid", 
     #           "tu":"*", "ua":"11_huawei mate 60_7.4.1_ua"})

        bes_entityid_replace_ua_dict.append(**{"entity_id":"11", "user_id":"1", "app_sid":"1251_appsid", 
                "tu":"*", "ua":"default"})
        self.t.feedas.setReloadFile(EntityidTuRegenerateUaDict, bes_entityid_replace_ua_dict)
        

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str_list = [
            "ios_ua_regenerate gen url_encode res:[Mozilla%2F5%2E0+%28iPhone%3B+CPU+iPhone+OS+7%5F4%5F1+like+" \
                "Mac+OS+X%29+AppleWebKit%2F605%2E1%2E15+%28KHTML%2C+like+Gecko%29+Mobile%2F15E148]",
            "ios_ua_regenerate userid[1], entity_id[11], app_sid[1251_appsid], tu[1251_tu], os_version[7.4.1] " \
                "seek bes_userid_regenerate_ua",
            "ios_ua_regenerate gen url_encode res:[Mozilla%2F5%2E0+%28iPhone%3B+CPU+iPhone+OS+7%5F4%5F1+like+Mac+" \
                "OS+X%29+AppleWebKit%2F605%2E1%2E15+%28KHTML%2C+like+Gecko%29+Mobile%2F15E148]",
            "ios_ua_regenerate replace_ua get string[{{UA}}] in asp_url_wildcard_map, url has been changed to " \
                "[http://www.monitor.com/?d1={{MODEL}}&ua=Mozilla%2F5%2E0+%28iPhone%3B+CPU+iPhone+OS+7%5F4%5F1+" \
                "like+Mac+OS+X%29+AppleWebKit%2F605%2E1%2E15+%28KHTML%2C+like+Gecko%29+Mobile%2F15E148] for userid [1]"
        ]
        for exp in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp))


    def testBesUseridRegenerateUaAllIos2(self):
        """testBesUseridRegenerateUa"""

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1, \
                "entity_id": 11, "bid": 300, "title":"aaa", "desc":"love 2 ads desc", \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'width':370, 'height':245, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'monitor_url':'http://www.monitor.com/?d1={{MODEL}}&ua={{UA}}', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image4.jpg'},\
                {'image':'http://image5.jpg'},\
                {'image':'http://image6.jpg'}]}"},
                {"user_id": 2, "plan_id": 2, "unit_id": 2, "winfo_id": 2, "idea_id":2, "pic_transform_flag": 1, \
                "entity_id": 22, "bid": 300, "title":"zhen", "desc":"bbbb", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'monitor_url':'http://www.monitor.com/?d1={{MODEL}}&ua={{UA}}', \
                'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 3, "plan_id": 3, "unit_id": 3, "winfo_id": 3, "idea_id":3, "pic_transform_flag": 1, \
                "entity_id": 33, "bid": 300, "title":"lian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'monitor_url':'http://www.monitor.com/?d1={{MODEL}}&ua={{UA}}', \
                'url':'https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638', \
                'pictures':[{'image':'http://image6.jpg'}]}"},
                {"user_id": 4, "plan_id": 4, "unit_id": 4, "winfo_id": 4, "idea_id":4, "pic_transform_flag": 1, \
                "entity_id": 44, "bid": 300, "title":"lian", "desc":"love 2 ads desc", 'ori_mt_id':16515, \
                "target_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", \
                "show_url":"https://rg.mbd.baidu.com/8dc46o4?f=cp&u=9bb399c403c84638", 'width':1140, 'height':640, \
                "mt_id": 16515, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                'desc':'xiangqinxiangaiyijiaren', \
                'monitor_url':'http://www.monitor.com/?d1={{MODEL}}&ua={{UA}}', \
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
                "{\"key\": \"android_id\", \"value\": \"test_android_id\"},"
                "{\"key\": \"device_id\", \"value\": \"12345678901234567890123456789012\"},"
                "{\"key\": \"os_version\", \"value\": \"7.4.1\"},"
                "{\"key\": \"android_version\", \"value\": \"10.0.1\"},"
                "{\"key\": \"encoded_ua_new\", \"value\": \"oppo111 os12345 test\"},"
                "{\"key\": \"mobile_model\", \"value\": \"huawei mate 60\"},"
                "{\"key\":\"fenrun_1251\", \"value_list\":["
                "{\"key\": \"tu\", \"value\": \"1251_tu\"},"
                "{\"key\": \"os_id\", \"value\": \"1\"},"
                "{\"key\": \"app_sid\", \"value\": \"1251_appsid\"}]},"
                "{\"key\":\"min_cpm\", \"value\":\"50\"}]}",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:7.4.1;wbwsid:800;wpt:2;\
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

        confdict = {
                "DYNC_enable_uas":"1",
                "DYNC_enable_intentservice":"1",
                "DYNC_feedproxy_switch":"1", 
                "DYNC_add_new_download_url":"1",
                "DYNC_enable_as_fill_apk_name":"1",
                "DYNC_add_wildcard_mobile_model":"1",
                "DYNC_bes_entityid_replace_ua":"1",
                "DYNC_wildcard_url_encode":"1",
                "DYNC_exposure_url_enable":"1",
                "DYNC_wildcards_add_os_type":"1",
                "DYNC_os_version_into_k":"1",
                "DYNC_get_enetity_id_from_proxy":"1",
                "DYNC_enable_bes_userid_regenerate_ua":"1",
                "DYNC_enable_ios_all_take_effect_new_ua":"1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)

        bes_entityid_replace_ua_dict = EntityidTuRegenerateUaDict()
     #   bes_entityid_replace_ua_dict.append(**{"entity_id":"11", "user_id":"1", "app_sid":"1251_appsid", 
     #           "tu":"*", "ua":"11_huawei mate 60_7.4.1_ua"})

#        bes_entityid_replace_ua_dict.append(**{"entity_id":"11", "user_id":"1", "app_sid":"1251_appsid", 
#                "tu":"*", "ua":"default"})
        self.t.feedas.setReloadFile(EntityidTuRegenerateUaDict, bes_entityid_replace_ua_dict)
        

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str_list = [
            "ios_ua_regenerate ios_all_take_effect_new_ua[Mozilla%2F5%2E0+%28iPhone%3B+CPU+iPhone+OS+7%"\
            "5F4%5F1+like+Mac+OS+X%29+AppleWebKit%2F605%2E1%2E15+%28KHTML%2C+like+Gecko%29+Mobile%2F15E148]"
        ]
        for exp in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp))


    def testMonitorUrlBlackList(self):
        """testMonitorUrlBlackList"""
        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"scene","value":"1081000810003000"},' \
                '{"key":"device_id","value":"idfa_test_456"}'\
                ']}'

        confdict = {
            "src_num":1,
            "src_id_0":1092,
            "req_num_0":3,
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
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_media_id_mapping_by_userid", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_media_id_update_in_kfield", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_monitor_url_add_media_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_adv_wildcard_url_replace", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_replace_media_id_in_monitor_url", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_tu_to_media_id_update", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_monitor_url_blacklist", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_exposure_url_enable", "1")

        self.t.feedas.ModifyConfByCfmod("global_params", "aspreq_wildcards", 
                "{{OS}},{{IP}},{{IDFA}},{{ANDROID_ID}},{{MEDIA_ID}}")
        self.t.feedas.ModifyConfByCfmod("style_plugin",
                "style_stage_desc[stage_name=adv_mt_json_process].style_strategy_desc[strategy_name=url_process]."\
                "style_plugin_desc[plugin_name=handle_monitor_url_field_blacklist].alive", 1)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"user_id":123, "ad_lib_src":0,
                "title":"test_name",
                "desc":"aaa", 
                "target_url":"", 
                "show_url":"",
                "mt_id": 16511, 
                'trans_type': 4,
                "mt_json": "{'title':'test_name','pictures':\
                [{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'}],\
                'brand':'game',\
                'monitor_url':'http://www.monitor.com/?idfa={{IDFA}}&android_id={{ANDROID_ID}}&media_id={{MEDIA_ID}}',\
                'exposure_url':'http://www.exposure_url.com/?idfa={{IDFA}}&android_id={{ANDROID_ID}}&media_id={{MEDIA_ID}}',\
                'app_url':'http://www.app.com/1','url_type':2}"},
                {"user_id":1234, "ad_lib_src":4,
                "title":"test_name",
                "desc":"aaa", 
                "target_url":"", 
                "show_url":"",
                "mt_id": 16511, 
                'trans_type': 5,
                "mt_json": "{'title':'test_name','pictures':\
                [{'image':'http://img3.178.com/shouyou/2016/07/15/1/ae879dcfabf2192037b0b6abfc35d899.jpg'}],\
                'brand':'game',\
                'monitor_url':'http://www.monitor.com/?idfa={{IDFA}}&os={{OS}}&media_id={{MEDIA_ID}}',\
                'exposure_url':'http://www.exposure_url.com/?idfa={{IDFA}}&android_id={{ANDROID_ID}}&media_id={{MEDIA_ID}}',\
                'app_url':'http://www.app.com/1','url_type':2}"}
                ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        tu_to_media_id_dict = TuMappingMediaIdUpdate()
        tu_to_media_id_dict.append(**{"src_id": 1092, "tu": "test_tu", "media_id": "[\t10002\t]"})
        tu_to_media_id_dict.append(**{"src_id": 1092, "tu": "*", "media_id": "[\t0\t]"})
        self.t.feedas.setReloadFile(TuMappingMediaIdUpdate, tu_to_media_id_dict)
        
        field_dict = MonitorUrlBlackList()
        field_dict.append(**{"type": 0, "value": 123, "addition":"IDFA"})
        field_dict.append(**{"type": 0, "value": 1234, "addition":"IDFA"})
        field_dict.append(**{"type": 3, "value": 5, "addition":"IDFA"})
        field_dict.append(**{"type": 4, "value": 0, "addition":"IDFA"})
        self.t.feedas.setReloadFile(MonitorUrlBlackList, field_dict)

        media_id_mapping_dict = MediaIdMappingDict()
        media_id_mapping_dict.append(**{"wosid":0, "userid": 18367347, "cur_media_id": 1288, \
                                    "tu": "*", "media_id_list": "1000,1001,1002,1003,1004,1005", \
                                                        "probability": "0.0,0.0,0.0,0.0,0.0,1.0"})
        media_id_mapping_dict.append(**{"wosid":0, "userid": 18367347, "cur_media_id": 0, \
                                    "tu": "*", "media_id_list": "1000,1001,1002,1003,1004,1005", \
                                                        "probability": "0.0,0.0,0.0,0.0,0.0,1.0"})
        media_id_mapping_dict.append(**{"wosid":0, "userid": 2, "cur_media_id": 1288, \
                                    "tu": "*", "media_id_list": "1000,1001,1002,1003,1004,1005", \
                                                        "probability": "0.0,0.0,0.0,0.0,0.0,1.0"})
        media_id_mapping_dict.append(**{"wosid":0, "userid": 2, "cur_media_id": 0, \
                                    "tu": "*", "media_id_list": "1000,1001,1002,1003,1004,1005", \
                                                        "probability": "0.0,0.0,0.0,0.0,0.0,1.0"})
        self.t.feedas.setReloadFile(MediaIdMappingDict, media_id_mapping_dict)
        self.t.feedas.restart()
        self.t.tester.sendReq('')
        
        exp_str = 'MonitorUrlBlackList adv[1] filter true user_id[1] entity_id[0]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'MonitorUrlBlackList adv[2] filter true user_id[1] entity_id[0]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'MonitorUrlBlackList adv[2] filter false tran_from[0] trans_type[1]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'get string[{{IDFA}}] in asp_url_wildcard_map, '+\
        'url has been changed to [http://www.monitor.com/?idfa=idfa_test_456&os=1&media_id={{MEDIA_ID}}]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "get string[{{IDFA}}] in asp_url_wildcard_map, url has been changed to " \
        "[http://www.monitor.com/?idfa=NULL&android_id={{ANDROID_ID}}&media_id={{MEDIA_ID}}]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = 'get string[{{IDFA}}] in asp_url_wildcard_map, url has been changed to '\
        '[http://www.exposure_url.com/?idfa=NULL&android_id={{ANDROID_ID}}&media_id={{MEDIA_ID}}]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
