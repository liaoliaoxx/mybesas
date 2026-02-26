#!/usr/bin/env python
# -*- coding:gbk -*-
import os
import sys
import time
import json
import copy
from lib.feedasmodule.feedas_common import *
from lib.commonlib.ServerComponent import *
from lib.commonlib.filelistutil import revertlist

class FeedAsFeedProxyStubData(object):
    ad_name_list = []
    ad_dict_list = []
    ad_row_count = []
    cur_ad_id = 1

    def __init__(self):
        self.ad_name_list = ["user_id", "plan_id", "unit_id", "winfo_id", "idea_id", "word_id", "ad_flag",
            "bid_type", "bid", "ad_type", "target_url", "show_url", "title", "general_trans_info", "subject",
            "title_sign", "brand", "brand_sign", "desc", "mt_id", "ori_mt_id", "mt_json", "mc_id", "pay_type",
            "match_type", "matchtype_priority", "word", "word_type", "q_value", "q_authentic", "video_sign",
            "predict_q_value", "intent_package_info", "intent_keywords_info", "intent_info", "cyc_time", "interest_id", "source",
            "weight", "fourth_class_interest_id", "budget_control_type", "risk_show_rate", "risk_score", "atp_id", "ocpc_bid",
            "ocpc_level", "trans_type", "trans_form", "is_ocpc_cancel_1stage", "ocpc_lab_strategy", "roi_q_value", "coec_trans_sum",
            "coec_click_sum", "ocpc_exp_tag", "ocpc_explore_mode", "app_category", "mining_type", "kw_pid", "kw_cid",
            "product_type", "crowds_source", "andersen_status", "tb_category", "cpm_transfer", "anti_attribute", "is_cheat",
            "cheat_reason", "pics_sign", "ad_lib_src", "intent_intension", "width", "height", "pic_transform_flag",
            "pa_match_type", "pa_ad_type", "budget_pool", "product_list", "product_set_id", "bid_word_type", "extend_word_type",
            "product_trigger_type", "app_filter_method", "app_tag", "app_timestamp", "replace_picture_num", "is_water_mark", "is_floating_layer",
            "pa_mt_id", "unit_info", "app_time", "rt_recommend_type", "huitu_id", "pdsq_list", "attached_styles", "ctcvrq_value",
            "is_ocpc_cpm_by_ctcvrq_value", "ctcvrq_ocpc_bid_ratio", "media_category", "media_name", "pic_csid", "life_stage", "anti_reason_bid", "anti_mod_time",
            "andersen_title_status", "smart_title_status", "smart_title_id", "ideaid_title", "normalized_title", "open_flag", "business_tag", "andersen_selfimg_select_status", "candidate_smart_title_info",
            "gd_src_id", "gd_tpl_id", "gd_ext_info", "gd_expend", "is_reward_video_mingtou",
            "cmatch", "rank", "ori_mt_id", "ocpc_common_tag", "comp_info", "tianyi_id", "user_feed_budget",
            "plan_feed_budget", "user_total_consume", "plan_total_consume", "history_consume", "history_t",
            "const_prob_relax_coef", "pass_consume_ratio", "all_day_consume_ratio", "coefficient_a", "mtq_comb_res",
            "adv_consume_t_list", "gd_speed", "state_type", "floor_limit", "is_bes_cold_boot", "is_rta", "rta_user_score",
            "feed_ad_entity_sign", "feed_ad_entity_tag", "entity_id", "target_type",
            "query_title_sim", "page_relation_sim", "com_idea_id", "entity_tag", "entity_sign", "score", "entity_list",
            "interest_tag", "interest_list", "boost_info", "is_pa_refactor", "is_store_refactor", "pa_store_info", "rta_status", "rta_bid_rise", "boost_exit_status",
            "trade1_meg", "trade1_meg_name", "budget_exp_framework_info", "rta_expid", "ecom_ads_price_bid_ratio",
            "auto_bid_upper_bound", "auto_bid_lower_bound", "auto_bid_max_charge", "is_auto_bid", "deep_ocpc_bid",
            "auto_bid_deep_upper_bound", "auto_bid_deep_lower_bound", "mining_type_trigger_list", "is_auto_bid_manual",
            "rta_bid_type", "ori_ocpc_bid", "plan_budget", "user_budget", "orig_auto_bid_lower_bound", "orig_auto_bid_deep_lower_bound", "ori_bid", "apk_name", "boost_info_bundle",
            "rta_cache_qid", "unitid_created_time", "is_auto_bid_explore", "pa_is_from_adv", "collaborate_recall_repeat_type", "global_bid_adjustment", "orig_ctrq", "ctrq",
            "videourl_from_bs", "assistq_info", "is_being_inherited", "unit_ids_inherited_from", "inheritor_state", "lift_budget_id", "lift_budget",
            "lift_start_time", "index_assistq_info", "inherit_status", "rta_custom_exp_id", "dxd_ori_product_id", "bstype", ""]
        self.ad_dict_list = []
        self.ad_json = '{"reserved":0, "advs":[], "share":{"user_profile_index":0, "term_list":[], "interest_ids": "1001,1002,1003", \
                "rec_product_list": [{"cust_id": 0, "outerids": [0, 1, 2]}, {"cust_id": 1, "outerids": [0, 1]}]}}'
        self.ad_dict = json.loads(self.ad_json)
        self.ad_dict_base = {"user_id": 1, "plan_id": 1, "unit_id": 1, "winfo_id": 1, "idea_id": 1,\
                "word_id": 1, "atp_id": 1, "bid_type": 1, "bid": 300, "pic_transform_flag": 1,\
                "ad_type": 4, "interest_id": 1, "risk_score": "111", "risk_show_rate": "222", "bid_type":1,\
                "ocpc_bid":100, "ocpc_level":1, "trans_type":1, "trans_form":0, "kw_pid":1,\
                "kw_cid":1, "tb_category": 1,  "andersen_status":0, "title":"baichuan title",\
                "desc":"baichuan ads desc", "brand":"珍爱网",\
                "target_url":"https://www.baidu.com",\
                "show_url":"www.baidu.com", "mc_id":"1", "predict_q_value":1100,\
                "mt_id": 2, "mt_json": "{'title':'珍爱网#{年龄}婚恋婚介#{地域}交友征#{时间}婚服务','brand':'珍爱网','desc':'珍爱网专为单身男女提供相亲服务,实时发布高质量的同城相亲信息,9000万优质会员等你来珍爱网同城相亲!','url':'http://m.zhenai.com/from.do?channelId\u003d903251\u0026subChannelId\u003d258914','pictures':[{'image':'http://bj.bcebos.com/fc-feed/2/pic/13b54b809ee44f7d64ffaf8e59d52860.jpg'}]}",\
                "match_type": 1, "word": "packagename", "word_type": 1, "q_value": 20000, "q_authentic":1,\
                "cyc_time":[0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF],\
                "budget_control_type":1, "matchtype_priority":1, "intent_keywords_info": {"query":"game", "intent_level":30},\
                "intent_package_info": {"query":"game"}, "IntentInfo":{"query":"game"},\
                "app_category": "app category", "mining_type":0, "product_type":1,\
                "crowds_source":100001, "anti_attribute":"0:0|2:201", "ori_bid": 1,\
                "ad_lib_src": 1, "ocpc_exp_tag": 0, "ocpc_explore_mode": 0,\
                "ocpc_lab_strategy": 0, "is_ocpc_cancel_1stage": False,\
                "is_cheat": False, "cheat_reason": 0, "source": 0, "weight": 0,\
                "fourth_class_interest_id": 0, "roi_q_value": 0,\
                "coec_trans_sum": 1, "coec_click_sum": 10, "cpm_transfer": 1,\
                "pics_sign": "", "intent_intension": 10, "width": 375, "height": 240,\
                "pa_match_type": 1, "pa_ad_type": 1000, "budget_pool" : 188, "product_list": [],\
                "product_set_id": 0, "bid_word_type": 0, "extend_word_type": 0, "product_trigger_type": [0, 0, 0],\
                "app_filter_method":0, "app_tag":0, "app_timestamp":0, "replace_picture_num":1,\
                "is_water_mark":False, "is_floating_layer":False, "pa_mt_id":503, "unit_info": 0,\
                "app_time":1500000000, "rt_recommend_type":1, "huitu_id":1, "pdsq_list" :[1000,1001],\
                "attached_styles":[], "ctcvrq_value":0, "is_ocpc_cpm_by_ctcvrq_value": False, "ctcvrq_ocpc_bid_ratio":1.0,\
                "media_category": 0, "media_name":"",\
                "gd_src_id":1092,"gd_tpl_id":"","gd_ext_info":"","gd_expend":"",\
                "is_reward_video_mingtou": False, "cmatch": 0, "rank": 0, "ocpc_common_tag": 0, "comp_info":[],
                "tianyi_id":"", "user_feed_budget":0, "plan_feed_budget":0, "user_total_consume":0,
                "plan_total_consume":0, "history_consume":0, "history_t":0, "const_prob_relax_coef":0.0,
                "pass_consume_ratio":0.0, "all_day_consume_ratio":0.0, "coefficient_a":0.0,"gd_speed":12345,
                "adv_consume_t_list":[], "state_type":0, "floor_limit":-1, "is_bes_cold_boot":False, "entity_id":0,
                "mtq_comb_res":[], "query_title_sim": -2.0, "page_relation_sim":0.0, "com_idea_id":1, "entity_list":[], \
                "entity_tag": "entity_tag", "entity_sign": 111, "score": 0.0,\
                "interest_list": [], "interest_tag": "510203", "boost_info":{"boost_id": 0, "boost_type": 0, \
                "boost_target_budget": 0, "boost_budget_cost": 0, "is_boost_budget": False, "is_boost_adv": False}, "rta_status": 0, "rta_bid_rise": 1.0, "boost_exit_status": 0, \
                "trade1_meg":200106, "trade1_meg_name":"内科", "feed_ad_entity_tag":"内科门诊", "budget_exp_framework_info":[],
                "auto_bid_upper_bound":0, "auto_bid_lower_bound":0, "auto_bid_max_charge":0, "is_auto_bid":False,
                "auto_bid_deep_upper_bound":0, "auto_bid_deep_lower_bound":0, "mining_type_trigger_list":[], "is_auto_bid_manual": True,
                "rta_bid_type":0, "ori_ocpc_bid":0, "apk_name":[], "rta_cache_qid":0, "lift_budget_id":123, "lift_budget":1000,
                "lift_start_time":1682753879, "unit_ids_inherited_from":[], "inheritor_state":0, "is_being_inherited":False, "inherit_status":2,
                "pa_is_from_adv":False, "collaborate_recall_repeat_type":0,"dxd_ori_product_id":"", "bstype":1}
        self.ad_dict['advs'].append(self.ad_dict_base)
        self.ad_row_count = len(self.ad_dict['advs'])
        self.cur_ad_id = 1
        self.interest_id_list = ["interest_ids"]
        self.interest_dict_base = {"interest_ids": "1001,1002,1003"},
        #self.ad_dict['share'] = self.interest_dict_base

    def loadFromObj(self, obj):
        self.ad_name_list = obj.ad_name_list
        self.ad_dict_list = obj.ad_dict_list
        self.ad_json = obj.ad_json
        self.ad_dict = obj.ad_dict
        self.ad_dict_base = obj.ad_dict_base
        self.ad_row_count = obj.ad_row_count
        self.cur_ad_id = obj.cur_ad_id
        self.interest_id_list = obj.interest_id_list
        self.interest_dict_base = obj.interest_dict_base

    def deleteAllAd(self):
        #清除ad列表
        self.ad_json = '{"reserved":0, "advs":[], "share":{"user_profile_index":0, "term_list":[]}}'
        self.ad_dict = json.loads(self.ad_json)
        self.ad_dict_list = []
        self.cur_ad_id = 1
        self.ad_row_count = 0

    def setInterestIds(self, dictlist={}):
        """
        user_list set
        """
        self.ad_json = '{"reserved":0, "advs":[], "share":{"user_profile_index":0, "term_list":[]}}'
        self.ad_dict['share']['interest_ids'] = dictlist

        return True


    def setAd(self, num, dictlist=[]):
        """
        @param num : 需要设置的广告条数
        @dictlist：列表中存放dict元素，dict中存放相对base需要修改的字段，列表个数或为0，或为num，否则抛出异常
        @return：此次添加是否成功
        @note：setAd会先清空所有ad，然后再新
        """
        #num参数合法性检查
        if (num <= 0) or (len(dictlist) != 0 and len(dictlist) != num) :
            raise FeedasModuleError, "num 参数不正确"

        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.ad_name_list:
                    print key + "不在字典中"
                    raise FeedasModuleError, key + "不在字典中"

        #清除ad列表
        self.ad_json = '{"reserved":0, "advs":[], "share":{"user_profile_index":0, "term_list":[], "interest_ids": "",'\
                       '"rec_product_list": [{"cust_id": 0, "outerids": [0, 1, 2]}, {"cust_id": 1, "outerids": [0, 1]}]},'\
                       '"shitu_info":{"richq_shitu_info":{"union_set_ave_cpm":[1,2,3], "union_set_cpm_var":[5,6,7],'\
                       '"union_set_trade1":[11,12,13], "union_set_size":[3,3,3], "random_action_idx":[1,1,1],'\
                       '"advlist_ave_cpm":100, "advlist_cpm_var":100, "advlist_size":100}}}'

        self.ad_dict = json.loads(self.ad_json)
        self.ad_dict_list = []
        self.cur_ad_id = 1
        self.ad_row_count = 0

        for idx in range(num):
            tmpdict = {}
            self.ad_dict['advs'].append({})
            self.ad_dict['advs'][self.ad_row_count].update(copy.deepcopy(self.ad_dict_base))
            tmpdict = {"winfo_id" : self.cur_ad_id, "user_id":self.cur_ad_id,
                "idea_id":self.cur_ad_id, "unit_id":self.cur_ad_id,
                "plan_id":self.cur_ad_id, "word_id":self.cur_ad_id,
                "atp_id":self.cur_ad_id, "interest_id":self.cur_ad_id,
                "kw_pid":self.cur_ad_id, "kw_cid":self.cur_ad_id, "tb_category":self.cur_ad_id}
            self.ad_dict['advs'][self.ad_row_count].update(**tmpdict)
            if len(dictlist) != 0:
                self.ad_dict['advs'][self.ad_row_count].update(**dictlist[idx])
            self.cur_ad_id += 1
            self.ad_row_count += 1

        return True

    def setUeFiltInfo(self, ue_json):
        """
        add UeFiltInfo in ShituInfo
        
        ue_json should be json like {"ue_entity_filt_list":[1,2,3], "ue_trade_filt_list":[11,22,33]}
        so that shitu_info like:
         "shitu_info":{"ue_filt_info":{"ue_entity_filt_list":[1,2,3], "ue_trade_filt_list":[11,22,33]}}
        """
        if 'shitu_info' not in self.ad_dict:
            self.ad_dict['shitu_info'] = {}
        self.ad_dict['shitu_info']["ue_filt_info"] = ue_json
        return True

    def updateAdDiInfoMcid(self, index, mcid):
        """
        修改单条广告的mcid
        """
        if not isinstance(index, int):
            raise FeedasModuleError, key + "index不是int类型"
        if not isinstance(mcid, str):
            raise FeedasModuleError, key + "mcid不是字符串类型"
        self.ad_dict['advs'][index]['mcid'] = mcid

    def updateAdDiInfoTitle(self, index, title):
        """
        修改单条广告的title
        """
        if not isinstance(index, int):
            raise FeedasModuleError, key + "index不是int类型"
        if not isinstance(title, str):
            raise FeedasModuleError, key + "mcid不是字符串类型"
        self.ad_dict['advs'][index]['title'] = title

    def updateAdDiInfoTargetUrl(self, index, target_url):
        """
        修改单条广告的url
        """
        if not isinstance(index, int):
            raise FeedasModuleError, key + "index不是int类型"
        if not isinstance(target_url, str):
            raise FeedasModuleError, key + "url不是str类型"
        self.ad_dict['advs'][index]['target_url'] = target_url


    def updateAd(self, index, bid):
        """
        修改单条广告的bid
        """
        if not isinstance(index, int):
            raise FeedasModuleError, key + "index不是int类型"
        if not isinstance(bid, int):
            raise FeedasModuleError, key + "bid不是int类型"
        self.ad_dict['advs'][index]['bid'] = bid

    def toString(self):
        """
        将文件内容转换为字符串输出，返回文件内容字符串
        """
        str_content = ""
        str_content += json.dumps(self.ad_dict, ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        return str_content

    def saveToFile(self, path):
        """
        将improxy桩数据保存至文件
        """

        self.path = path
        lastTime  = os.path.getmtime(self.path)
        try:
            savefile = file(path + '.bak', "w")
        except:
            raise FeedasModuleError, path + "保存路径不存在"

        savefile.write(self.toString())
        savefile.flush()
        savefile.close()
        os.utime(self.path+".bak", (lastTime + 1, lastTime + 1))
        os.system("mv " + path + ".bak " + path)
        return True

    def touch(self):
        ft = os.path.getmtime(self.path) + 1
        t_str = time.strftime('%Y%m%d%H%M.%S', time.localtime(ft))
        cmd_str = "touch -t " + t_str + " " + self.path
        os.system(cmd_str)

class FeedProxyStub(ServerComponent):
   # def __init__(self, env_path, name, path="", env_num=0):
    def __init__(self, thread_no, env_path, name, env_num=0, conf_path="", path=""):
        ServerComponent.__init__(self)
        self.name = name
        self.env_path = env_path
        self.env_num = env_num
        self.path = path
        if self.path == "":
            self.path = self.env_path + "/feedas/feed_proxy_stub"
        self.conf_feed_proxystub = FeedAsConf(self,'feed_proxy_stub.conf', path=self.path + "/conf/feed_proxy_stub.conf", env_num=self.env_num)
        self.fproxytubdata_base = FeedAsFeedProxyStubData()
        self.fproxytubdata = FeedAsFeedProxyStubData()
        self.fproxytubdata_path = self.path + "/conf/response.dat"
        self.fproxytubdata.saveToFile(self.fproxytubdata_path)

    def setFPData(self, fproxytubdata):
        self.fproxytubdata.loadFromObj(fproxytubdata)
        self.fproxytubdata.saveToFile(self.fproxytubdata_path)

    def setConfValue(self, key, value):
        if not self.setconf:
            self.conf_feed_proxystub.backup()
            self.setconf = True
            revertlist.add_file(self.path + "/conf/feed_proxy_stub.conf")
        self.conf_feed_proxystub.setValue(key, value)

    def setListenPort(self, port):
        self.ListenPort = port
        self.conf_feed_proxystub.setValue("server_port", str(self.ListenPort))

    def getListenPort(self):
        if self.ListenPort == 0:
            self.ListenPort = int(self.conf_feed_proxystub.getValue("server_port"))
        return self.ListenPort

    def getPort(self):
        return self.port

    #框架在每个case执行前负责调用各个stub的recover方法
    def recover(self):
        self.fproxytubdata.loadFromObj(self.fproxytubdata_base)
        self.fproxytubdata.saveToFile(self.fproxytubdata_path)

if __name__ == "__main__":
    fbdata = FeedAsFeedProxyStubData()
    update_list = [{"winfo_id":"222", "unit_id":"333"},{"user_id":"3"}, {"bid":999},{"unit_id":111}]
    fbdata.setAd(4, update_list)
    fbdata.updateAdDiInfoMcid(0, '31')
    fbdata.saveToFile('./conf/response.dat')
