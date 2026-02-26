#!/usr/bin/env python
# -*- coding:gbk -*-
#strategy_plugin_dict

"""
@author:wangxiaoying
@copyright:Baidu Inc
@date:
@Desc: strategy_plugin_dict
@ChangeLog:
"""
from lib.feedasmodule.feedas_common import CommonDictFile
import sys


class user_trade(CommonDictFile):
    """user_trade"""
    def __init__(self):
        col_name_list =["user_id", "trade1", "trade2", "trade3"]
        self.file_init_string = ""
        super(user_trade, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":"12345", "trade1":"12345", "trade2":"12345", "trade3":[]}
        self.file_path = "./data/user_trade_dict.txt"

class NewUserTrade(CommonDictFile):
    """new_user_trade"""
    def __init__(self):
        col_name_list =["user_id", "trade1", "trade2", "trade3"]
        self.file_init_string = ""
        super(NewUserTrade, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":"12345", "trade1":"12345", "trade2":"12345", "trade3":[]}
        self.file_path = "./data/user_trade_new_dict.txt"

class UserTradeMeg(CommonDictFile):
    """user_trade_meg"""
    def __init__(self):
        col_name_list =["user_id", "trade1", "trade2", "trade3"]
        self.file_init_string = ""
        super(UserTradeMeg, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":"12345", "trade1":"12345", "trade2":"12345", "trade3":[]}
        self.file_path = "./data/user_trade_meg.txt"

class UserTradeMegNew(CommonDictFile):
    """meg_user_trade_new"""
    def __init__(self):
        col_name_list =["user_id", "trade1", "trade2", "trade3", "trade1_name"]
        self.file_init_string = ""
        super(UserTradeMegNew, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":"12345", "trade1":"12345", "trade2":"12345", \
                "trade3":[], "trade1_name":"12345"}
        self.file_path = "./data/meg_user_trade_new.txt"

class idea_ctrq(CommonDictFile):
    """idea_ctrq"""
    def __init__(self):
        col_name_list =["idea_id", "ctrq"]
        self.file_init_string = ""
        super(idea_ctrq, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":"12345", "ctrq":"1"}
        self.file_path = "./data/idea_ctrq_dict.txt"

class idea_clkq(CommonDictFile):
    """idea_clkq"""
    def __init__(self):
        col_name_list =["ideaid", "clkq"]
        self.file_init_string = ""
        super(idea_clkq, self).__init__(col_name_list)
        self.data_dict_base = {"ideaid":"12345", "clkq":"1"}
        self.file_path = "./data/idea_clkq_dict.txt"


class title_url_clkq(CommonDictFile):
    """title_url_clkq"""
    def __init__(self):
        col_name_list =["title", "url", "clkq"]
        self.file_init_string = ""
        super(title_url_clkq, self).__init__(col_name_list)
        self.data_dict_base = {"title":"12345", "url":"12345", "clkq":"1"}
        self.file_path = "./data/title_url_clkq_dict.txt"


class src_url_minbid(CommonDictFile):
    """src_url_minbid"""
    def __init__(self):
        col_name_list = ["src_id", "url_sign", "url_minbid"]
        self.file_init_string = ""
        super(src_url_minbid, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":"12345", "url_sign":"123", "url_minbid":"10"}
        self.file_path = "./data/url_minbid_dict.txt"

class src_user_blacklist(CommonDictFile):
    """src_user_blacklist"""
    def __init__(self):
        col_name_list =["src_id", "user_id"]
        self.file_init_string = ""
        super(src_user_blacklist, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":"12345", "user_id":"12345"}
        self.file_path = "./data/src_user_blacklist.txt"

class src_idea_blacklist(CommonDictFile):
    """src_idea_blacklist"""
    def __init__(self):
        col_name_list =["src_id", "idea_id"]
        self.file_init_string = ""
        super(src_idea_blacklist, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":"12345", "idea_id":"12345"}
        self.file_path = "./data/src_idea_blacklist.txt"

class BillingRatioByCmatchDict(CommonDictFile):
    """BillingRatioByCmatchDict"""
    def __init__(self):
        col_name_list = ["id", "tag", "cmatch_level", "billing_ratio"]
        self.file_init_string = ""
        super(BillingRatioByCmatchDict, self).__init__(col_name_list)
        self.data_dict_base = {"id":1, "tag":2, "cmatch_level":1, "billing_ratio":1.0}
        self.file_path = "./data/billing_ratio_by_cmatch_dict.txt"

class SpecialControlDict(CommonDictFile):
    """special_control_dict"""
    def __init__(self):
        col_name_list = ["unit_id", "tag", "owner", "reach_adjust_coe"]
        self.file_init_string = ""
        super(SpecialControlDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":1, "tag":1, "owner":"123", "reach_adjust_coe":1.0}
        self.file_path = "./data/special_control_dict.txt"

class OnlineFeedbackControlSwitches(CommonDictFile):
    """online_feedback_control_switches"""
    def __init__(self):
        col_name_list = ["key"]
        self.file_init_string = ""
        super(OnlineFeedbackControlSwitches, self).__init__(col_name_list)
        self.data_dict_base = {"key":0}
        self.file_path = "./data/online_feedback_control_switches.txt"

class SkipOnlineFeedbackList(CommonDictFile):
    """skip_online_feedback_list"""
    def __init__(self):
        col_name_list = ["skip_feedback_type", "skip_feedback_value"]
        self.file_init_string = ""
        super(SkipOnlineFeedbackList, self).__init__(col_name_list)
        self.data_dict_base = {"skip_feedback_type":1, "skip_feedback_value":123}
        self.file_path = "./data/skip_online_feedback_list.txt"

class ColdBoostReplaceOldByNewWhitelist(CommonDictFile):
    """coldboost_replace_old_by_new_whitelist"""
    def __init__(self):
        col_name_list = ["whitelist_unitid"]
        self.file_init_string = ""
        super(ColdBoostReplaceOldByNewWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"whitelist_unitid":12345678}
        self.file_path = "./data/coldboost_replace_old_by_new_whitelist.txt"

class ColdBoostReplaceOldByNewProbDict(CommonDictFile):
    """coldboost_replace_old_by_new_prob_dict"""
    def __init__(self):
        col_name_list = ["unitid", "prob_for_replace"]
        self.file_init_string = ""
        super(ColdBoostReplaceOldByNewProbDict, self).__init__(col_name_list)
        self.data_dict_base = {"unitid":"12345678", "prob_for_replace":"0.8"}
        self.file_path = "./data/coldboost_replace_old_by_new_prob_dict.txt"

class src_winfo_blacklist(CommonDictFile):
    """src_winfo_blacklist"""
    def __init__(self):
        col_name_list =["src_id", "winfo_id"]
        self.file_init_string = ""
        super(src_winfo_blacklist, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":"12345", "winfo_id":"12345"}
        self.file_path = "./data/src_winfo_blacklist.txt"

class src_plan_blacklist(CommonDictFile):
    """src_plan_blacklist"""
    def __init__(self):
        col_name_list =["src_id", "plan_id"]
        self.file_init_string = ""
        super(src_plan_blacklist, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":"12345", "plan_id":"12345"}
        self.file_path = "./data/src_plan_blacklist.txt"

class src_trade2_blacklist(CommonDictFile):
    """src_trade2_blacklist"""
    def __init__(self):
        col_name_list =["src_id", "trade2"]
        self.file_init_string = ""
        super(src_trade2_blacklist, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":"12345", "trade2":"12345"}
        self.file_path = "./data/src_trade2_blacklist.txt"

class ProgTransBlackList(CommonDictFile):
    """prog_trans_black_list"""
    def __init__(self):
        col_name_list = ["blacklist_id", "id_type"]
        self.file_init_string = ""
        super(ProgTransBlackList, self).__init__(col_name_list)
        self.data_dict_base = {"blacklist_id":"12345", "id_type":"1"}
        self.file_path = "./data/prog_trans_black_list.txt"

class minbid_whitelist(CommonDictFile):
    """minbid_whitelist"""
    def __init__(self):
        col_name_list = ["ideaid"]
        self.file_init_string = ""
        super(minbid_whitelist, self).__init__(col_name_list)
        self.data_dict_base = {"ideaid":"11111"}
        self.file_path = "./data/minbid_whitelist.txt"

class DcaProductIdPrintBlacklistDict(CommonDictFile):
    """DcaProductIdPrintBlacklistDict"""
    def __init__(self):
        col_name_list = ["dca_unitid"]
        self.file_init_string = ""
        super(DcaProductIdPrintBlacklistDict, self).__init__(col_name_list)
        self.data_dict_base = {"dca_unitid": 66666}
        self.file_path = "./data/dcaproductid_printblacklist_dict.txt"

class TransActBesLevelBlacklist(CommonDictFile):
    """trans_act_bes_level_blacklist"""
    def __init__(self):
        col_name_list =["app_sid"]
        self.file_init_string = ""
        super(TransActBesLevelBlacklist, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid":"abcde"}
        self.file_path = "./data/trans_act_bes_level_blacklist.txt"

class GameSupportByUserRatioDict(CommonDictFile):
    "GameSupportByUserRatioDict"
    def __init__(self):
        col_name_list = ["user_or_unit", "level", "reach_adjust_coe", "price_ratio"]
        self.file_init_string = ""
        super(GameSupportByUserRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_or_unit": "1", "level": "2", "reach_adjust_coe": "0.5", "price_ratio": "0.5"}
        self.file_path = "./data/game_spport_by_user_ratio_dict.txt"

class GameSupportAdjustCtrqDict(CommonDictFile):
    "GameSupportAdjustCtrqDict"
    def __init__(self):
        col_name_list = ["user_or_unit", "level", "ctrq_adjust_ratio"]
        self.file_init_string = ""
        super(GameSupportAdjustCtrqDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_or_unit": "1", "level": "2", "ctrq_adjust_ratio": "0.5"}
        self.file_path = "./data/game_support_adjust_ctrq_dict.txt"

class OcpxFeedbackByCmatchDict(CommonDictFile):
    "OcpxFeedbackByCmatchDict"
    def __init__(self):
        col_name_list = ["unit_id", "src_id_level", "pricing_type", "trans_type", \
            "ocpc_bid", "reach_adjust_coe", "price_adjust_coe"]
        self.file_init_string = ""
        super(OcpxFeedbackByCmatchDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 11111, "src_id_level":1, "pricing_type": 1, "trans_type":4, "ocpc_bid":10000,\
                "reach_adjust_coe": 0.8, "price_adjust_coe": 1.2}
        self.file_path = "./data/ocpx_feedback_by_cmatch_dict.txt"

class BesLevelActApplist(CommonDictFile):
    "BesLevelActApplist"
    def __init__(self):
        col_name_list = ["bes_level", "applist"]
        self.file_init_string = ""
        super(BesLevelActApplist, self).__init__(col_name_list)
        self.data_dict_base = {"bes_level": "98", "applist": "[]"}
        self.file_path = "./data/bes_level_act_applist.txt"

class OcpxFeedbackCmatchLevelDict(CommonDictFile):
    "OcpxFeedbackCmatchLevelDict"
    def __init__(self):
        col_name_list = ["src_id", "level"]
        self.file_init_string = ""
        super(OcpxFeedbackCmatchLevelDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": 1092, "src_id_level":1}
        self.file_path = "./data/ocpx_feedback_cmatch_level_dict.txt"

class DeepOcpxFeedbackCmatchLevelDict(CommonDictFile):
    "DeepOcpxFeedbackCmatchLevelDict"
    def __init__(self):
        col_name_list = ["src_id", "cmatch_level"]
        self.file_init_string = ""
        super(DeepOcpxFeedbackCmatchLevelDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": 1092, "cmatch_level":1}
        self.file_path = "./data/deep_ocpx_feedback_cmatch_level_dict.txt"

class DeeplinkFirstInteractiveUserDict(CommonDictFile):
    "DeeplinkFirstInteractiveUserDict"
    def __init__(self):
        col_name_list = ["userid", "app_pkg"]
        self.file_init_string = ""
        super(DeeplinkFirstInteractiveUserDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid":0, "app_pkg":"1"}
        self.file_path = "./data/deeplink_first_interactive_user_dict.txt"

class SelectedOcpxUnitFeedback(CommonDictFile):
    "SelectedOcpxUnitFeedback"
    def __init__(self):
        col_name_list = ["unit_id", "src_id_level", "pricing_type", "trans_type", \
            "ocpc_bid", "reach_adjust_coe", "price_adjust_coe"]
        self.file_init_string = ""
        super(SelectedOcpxUnitFeedback, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 11111, "src_id_level":1, "pricing_type": 1, "trans_type":4, "ocpc_bid":10000,\
                "reach_adjust_coe": 0.8, "price_adjust_coe": 1.2}
        self.file_path = "./data/selected_ocpx_unit_feedback.txt"

class GameInterestQueryLocalDict(CommonDictFile):
    "GameInterestQueryLocalDict"
    def __init__(self):
        col_name_list = ["query"]
        self.file_init_string = ""
        super(GameInterestQueryLocalDict, self).__init__(col_name_list)
        self.data_dict_base = {"query": "abc"}
        self.file_path = "./data/game_interest_query_local_dict.txt"

class SpecialUseridIncreasePermeabilityDict(CommonDictFile):
    "SpecialUseridIncreasePermeabilityDict"
    def __init__(self):
        col_name_list = ["userid", "game_permeability_ratio"]
        self.file_init_string = ""
        super(SpecialUseridIncreasePermeabilityDict, self).__init__(col_name_list)
        self.data_dict_base = {"123": "2.0"}
        self.file_path = "./data/special_userid_increase_permeability_dict.txt"


class RoiSmartbidRatio(CommonDictFile):
    """roi_smart_bid_ratio"""
    def __init__(self):
        col_name_list =["user_id", "src_id", "ratio"]
        self.file_init_string = ""
        super(RoiSmartbidRatio, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":"51", "src_id":"1092", "ratio":"0.7"}
        self.file_path = "./data/roi_smartbid_ratio.txt"


class RoiSmartbidRatioDict(CommonDictFile):
    """roi_smart_bid_ratio"""
    def __init__(self):
        col_name_list =["key_type", "key", "src_id", "ratio"]
        self.file_init_string = ""
        super(RoiSmartbidRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"key_type":3, "key":"51", "src_id":"1092", "ratio":"0.7"}
        self.file_path = "./data/roi_smartbid_ratio_dict.txt"

class TableFrontWhiteListDict(CommonDictFile):
    """table front while list dict"""
    def __init__(self):
        col_name_list =["idea_id", "solution_id"]
        self.file_init_string = ""
        super(TableFrontWhiteListDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":12346864247, "solution_id":48750481}
        self.file_path = "./data/table_front_whitelist.txt"

class FormFrontWhiteListDict(CommonDictFile):
    """form front while list dict"""
    def __init__(self):
        col_name_list =["idea_id", "solution_id", "form_title",\
                "button_name", "pop_form_title", "pop_button_name", "form_type", "form_input_num"]
        self.file_init_string = ""
        super(FormFrontWhiteListDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id": 12346864247, "solution_id": 48750481, "form_title": "立即查看", \
                "button_name": "立即查看", "pop_form_title": "立即查看", "pop_button_name": "立即查看", "form_type": 1,\
                "form_input_num": 2}
        self.file_path = "./data/form_front_whitelist.txt"

class LikesSharesExpDict(CommonDictFile):
    """likes shares exp dict"""
    def __init__(self):
        col_name_list =["user_id", "mtid", "plugtype", "jsonid", "json"]
        self.file_init_string = ""
        super(LikesSharesExpDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":12346864247, "mtid":16569, "plugtype":3, "jsonid":1, "json":"{}"}
        self.file_path = "./data/likes_shares_exp_dict.txt"

class UgcPersonalityDict(CommonDictFile):
    """ugc personality exp dict"""
    def __init__(self):
        col_name_list =["key_id", "key_type", "user_name", "user_portrait"]
        self.file_init_string = ""
        super(UgcPersonalityDict, self).__init__(col_name_list)
        self.data_dict_base = {"key_id":123456, "key_type":2, "user_name":"", "user_portrait":""}
        self.file_path = "./data/ugc_personality_dict.txt"

class RecReasonStyleUpgradeDict(CommonDictFile):
    """rec reason style upgrade dict"""
    def __init__(self):
        col_name_list =["key_id", "key_type", "day_url", "dark_url", "img_ratio"]
        self.file_init_string = ""
        super(RecReasonStyleUpgradeDict, self).__init__(col_name_list)
        self.data_dict_base = {"key_id":123456, "key_type":2,
            "day_url":"http://aod-wushuang-video.cdn.bcebos.com/tag.png",
            "dark_url":"http://aod-wushuang-video.cdn.bcebos.com/tag_dark.png",
            "img_ratio":4.375}
        self.file_path = "./data/rec_reason_style_upgrade_dict.txt"

class RebateStyleDict(CommonDictFile):
    """rebate style dict"""
    def __init__(self):
        col_name_list =["key_type", "key_id", "rebate_method", "rebate_proportion", "img_url", "remind_word", \
                "target_person", "rebate_last_day", "rebate_max_num"]
        self.file_init_string = ""
        super(RebateStyleDict, self).__init__(col_name_list)
        self.data_dict_base = {"key_type":5, "key_id":123456,
            "rebate_method":1, "rebate_proportion":100.123,
            "img_url":"http://aod-wushuang-video.cdn.bcebos.com/tag.png",
            "remind_word":"成功下单后，返利将会在14天内出现在您的账户中，同时我们将会向您发送提醒消息",
            "target_person":1, "rebate_last_day":20210501, "rebate_max_num":9999
            }
        self.file_path = "./data/rebate_style_dict.txt"

class CallToActionTextThompsonDataDict(CommonDictFile):
    """call to action text thompson data dict"""
    def __init__(self):
        col_name_list = ["idea_id", "mt_id", "plugtype", "jsonid", "mt_json_data"]
        self.file_init_string = ""
        super(CallToActionTextThompsonDataDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":1111, "mt_id":16578, "plugtype":3, "jsonid":5, "mt_json_data":[]}
        self.file_path = "./data/call_to_action_thompson_data_dict.txt"

class SrcidCallToActionThompsonDataDict(CommonDictFile):
    """call to action text thompson data dict"""
    def __init__(self):
        col_name_list = ["src_id", "type", "id", "mt_id", "plugtype", "jsonid", "mt_json_data"]
        self.file_init_string = ""
        super(SrcidCallToActionThompsonDataDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1, "type":11, "id":111, "mt_id":16578, "plugtype":3, \
            "jsonid":5, "mt_json_data":[]}
        self.file_path = "./data/srcid_call_to_action_thompson_data_dict.txt"

class DynamicFloatingLayerDict(CommonDictFile):
    """dynamic floating layer dict"""
    def __init__(self):
        col_name_list = ["unit_id", "floating_icon", "floating_title"]
        self.file_init_string = ""
        super(DynamicFloatingLayerDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":1, "floating_icon":"", "floating_title":""}
        self.file_path = "./data/dynamic_floating_layer_dict.txt"

class UlkUrlExpDict(CommonDictFile):
    """ulk url exp dict"""
    def __init__(self):
        col_name_list = ["idea_id", "ulk_scheme", "ulk_url"]
        self.file_init_string = ""
        super(UlkUrlExpDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":1, "ulk_scheme":"", "ulk_url":""}
        self.file_path = "./data/ulk_url_exp_dict.txt"

class PassMthidDict(CommonDictFile):
    """pass mthid dict"""
    def __init__(self):
        col_name_list =["key_id", "key_type", "mthid"]
        self.file_init_string = ""
        super(PassMthidDict, self).__init__(col_name_list)
        self.data_dict_base = {"key_id":11, "key_type":2, "mthid":111}
        self.file_path = "./data/pass_mthid_dict.txt"

class RoiFilter(CommonDictFile):
    """roi filter"""
    def __init__(self):
        col_name_list =["key"]
        self.file_init_string = ""
        super(RoiFilter, self).__init__(col_name_list)
        self.data_dict_base = {"key":""}
        self.file_path = "./data/roi_filter_list.txt"


class PvWinRatioModel(CommonDictFile):
    """pv_win_ratio_model"""
    def __init__(self):
        col_name_list =["attr_text", "weight"]
        self.file_init_string = ""
        super(PvWinRatioModel, self).__init__(col_name_list)
        self.data_dict_base = {"attr_text":"Belta0:Belta0", "weight":"0.5"}
        self.file_path = "./data/pv_win_ratio_model.txt"


class PlanConsumeHistoryDict(CommonDictFile):
    """PlanConsumeHistoryDict"""
    def __init__(self):
        col_name_list =["plan_id", "consume", "t"]
        self.file_init_string = ""
        super(PlanConsumeHistoryDict, self).__init__(col_name_list)
        self.data_dict_base = {"plan_id":"11111", "consume":"11", "t":"1"}
        self.file_path = "./data/plan_consume_history_dict.txt"


class ConsumeHourRatio(CommonDictFile):
    """ConsumeHourRatio"""
    def __init__(self):
        col_name_list =["hour", "ratio"]
        self.file_init_string = ""
        super(ConsumeHourRatio, self).__init__(col_name_list)
        self.data_dict_base = {"hour":"1", "ratio":"0.1"}
        self.file_path = "./data/consume_hour_ratio_dict.txt"


class ConsumeHourRatioMdict(CommonDictFile):
    """ConsumeHourRatioMdict"""
    def __init__(self):
        col_name_list =["hour", "ratio"]
        self.file_init_string = ""
        super(ConsumeHourRatioMdict, self).__init__(col_name_list)
        self.data_dict_base = {"hour":"1", "ratio":"0.1"}
        self.file_path = "./data/consume_hour_ratio_m_dict.txt"


class BudgetPacingExpPlanDict(CommonDictFile):
    """BudgetPacingExpPlanDict"""
    def __init__(self):
        col_name_list =["plan_id"]
        self.file_init_string = ""
        super(BudgetPacingExpPlanDict, self).__init__(col_name_list)
        self.data_dict_base = {"plan_id":"111"}
        self.file_path = "./data/budget_pacing_exp_plan_dict.txt"


class BudgetPacingRoiqDisDict(CommonDictFile):
    """BudgetPacingRoiqDisDict"""
    def __init__(self):
        col_name_list =["src_id", "level", "roiq_threshold"]
        self.file_init_string = ""
        super(BudgetPacingRoiqDisDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":"1092", "level":"1", "roiq_threshold":"100"}
        self.file_path = "./data/budget_pacing_roiq_dis_dict.txt"


class ConstSpeedRoiqDisDict(CommonDictFile):
    """ConstSpeedRoiqDisDict"""
    def __init__(self):
        col_name_list =["src_id", "level", "roiq_threshold"]
        self.file_init_string = ""
        super(ConstSpeedRoiqDisDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":"1092", "level":"1", "roiq_threshold":"100"}
        self.file_path = "./data/const_speed_roiq_dis_dict.txt"


class ConstSpeedExpPlan(CommonDictFile):
    """ConstSpeedExpPlan"""
    def __init__(self):
        col_name_list =["plan_id",]
        self.file_init_string = ""
        super(ConstSpeedExpPlan, self).__init__(col_name_list)
        self.data_dict_base = {"plan_id":123,}
        self.file_path = "./data/const_speed_exp_plan.txt"


class BudgetPacingHourRatio(CommonDictFile):
    """BudgetPacingHourRatio"""
    def __init__(self):
        col_name_list =["hour", "ratio"]
        self.file_init_string = ""
        super(BudgetPacingHourRatio, self).__init__(col_name_list)
        self.data_dict_base = {"hour":"1", "ratio":"0.1"}
        self.file_path = "./data/budget_pacing_hour_ratio_dict.txt"


class ConstSpeedWhiteDict(CommonDictFile):
    """ConstSpeedWhiteDict"""
    def __init__(self):
        col_name_list =["plan_id"]
        self.file_init_string = ""
        super(ConstSpeedWhiteDict, self).__init__(col_name_list)
        self.data_dict_base = {"plan_id":0}
        self.file_path = "./data/const_speed_white_list.txt"


class NovelForceCuidDict(CommonDictFile):
    """NovelForceCuidDict"""
    def __init__(self):
        col_name_list =["cuid"]
        self.file_init_string = ""
        super(NovelForceCuidDict, self).__init__(col_name_list)
        self.data_dict_base = {"cuid":"BYUWFUW67VYU"}
        self.file_path = "./data/novel_force_video_cuids.txt"


class AvgRoiQ(CommonDictFile):
    """AvgRoiQ dict"""
    def __init__(self):
        col_name_list = ["version", "dim", "id", "avg_roiq"]
        self.file_init_string = ""
        super(AvgRoiQ, self).__init__(col_name_list)
        self.data_dict_base = {"vesrion":0, "dim":1, "id":123, "avg_roiq":55555}
        self.file_path = "./data/avg_roiq_dict.txt"


class RoiQThrd(CommonDictFile):
    """RoiQThrd dict"""
    def __init__(self):
        col_name_list = ["version", "dim", "id", "roiq_thrd"]
        self.file_init_string = ""
        super(RoiQThrd, self).__init__(col_name_list)
        self.data_dict_base = {"vesrion":0, "dim":1, "id":123, "roiq_thrd":55555}
        self.file_path = "./data/roiq_thrd_dict.txt"


class AvgConvQ(CommonDictFile):
    """AvgConvQ dict"""
    def __init__(self):
        col_name_list = ["version", "dim", "id", "model_type", "avg_convq"]
        self.file_init_string = ""
        super(AvgConvQ, self).__init__(col_name_list)
        self.data_dict_base = {"vesrion":0, "dim":1, "id":123, "model_type":1, "avg_convq":55555}
        self.file_path = "./data/avg_convq_dict.txt"



class OcpcTransTypeDict(CommonDictFile):
    """OcpcTransTypeDict"""
    def __init__(self):
        col_name_list = ["unit_id", "trans_type", "ocpc_bid", "obid_ratio", "max_roiq"]
        self.file_init_string = ""
        super(OcpcTransTypeDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":12345, "trans_type":1, "ocpc_bid":100, "obid_ratio":1.0,
                                "max_roiq":2}
        self.file_path = "./data/ocpc_trans_type_dict.txt"

class OcpcDeepWhiteDict(CommonDictFile):
    """OcpcDeepWhiteDict"""
    def __init__(self):
        col_name_list = ["unit_id", "deep_trans_type", "ocpc_target_deep_cvr"]
        self.file_init_string = ""
        super(OcpcDeepWhiteDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":123456789, "deep_trans_type":25, "ocpc_target_deep_cvr":80000}
        self.file_path = "./data/ocpc_deep_white.txt"

class OptimizeDeepcvrAdsDict(CommonDictFile):
    """OptimizeDeepcvrAdsDict"""
    def __init__(self):
        col_name_list = ["dim", "ad_id", "opt_deepcvr_coef"]
        self.file_init_string = ""
        super(OptimizeDeepcvrAdsDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "ad_id":1, "opt_deepcvr_coef":1.0}
        self.file_path = "./data/optimize_deepcvr_ads_dict.txt"

class OptimizeDeepcvrAdsNewDict(CommonDictFile):
    """OptimizeDeepcvrAdsNewDict"""
    def __init__(self):
        col_name_list = ["dim", "ad_id", "opt_deepcvr_coef", "deepcvr_diff_max",\
                "deepcvr_ratio_max", "deepcvr_diff_min", "deepcvr_ratio_min", "deeproiq_thr"]
        self.file_init_string = ""
        super(OptimizeDeepcvrAdsNewDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "ad_id":1, "opt_deepcvr_coef":1.0, "deepcvr_diff_max":1.0, \
            "deepcvr_ratio_max":1.0, "deepcvr_diff_min":1.0, "deepcvr_ratio_min":1.0, "deeproiq_thr":0}
        self.file_path = "./data/optimize_deepcvr_ads_new_dict.txt"

class AuthorAdBidAjustDict(CommonDictFile):
    """AuthorAdBidAjustDict"""
    def __init__(self):
        col_name_list = ["dim", "ad_id", "srcid", "author_ad_bid_ratio", "random_set_price_zero_ratio"]
        self.file_init_string = ""
        super(AuthorAdBidAjustDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "ad_id":1, "srcid":0, "author_ad_bid_ratio":1.0, \
                "random_set_price_zero_ratio":1.0}
        self.file_path = "./data/author_ad_bid_adjust_dict.txt"

class OcpcDeepCoecInfo(CommonDictFile):
    """OcpcDeepCoecInfo"""
    def __init__(self):
        col_name_list = ["dim", "cmatch", "key", "deep_trans_type", "coec_click", "coec_trans"]
        self.file_init_string = ""
        super(OcpcDeepCoecInfo, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "cmatch":545, "key":"123456789", "deep_trans_type":25, "coec_click":80000, "coec_trans":400}
        self.file_path = "./data/ocpc_deep_coec.txt"

class OcpcDeepHisDict(CommonDictFile):
    """OcpcDeepHisDict"""
    def __init__(self):
        col_name_list = ["dim", "cmatch", "id", "deep_trans_type", "ocpc_his_deeproiq", "ocpc_his_deep_click", "ocpc_his_deep_trans"]
        self.file_init_string = ""
        super(OcpcDeepHisDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "cmatch":545, "id":1234567890, "deep_trans_type":25, "ocpc_his_deeproiq":50000, "ocpc_his_deep_click":80000, "ocpc_his_deep_trans":400}
        self.file_path = "./data/ocpc_deep_his_dict.txt"

class OcpcDeepBidCoefDict(CommonDictFile):
    """OcpcDeepBidCoefDict"""
    def __init__(self):
        col_name_list = ["dim", "cmatch", "id", "pk_ratio", "thrd_max", "thrd_min"]
        self.file_init_string = ""
        super(OcpcDeepBidCoefDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "cmatch":545, "id":1234567890, "pk_ratio":1.0, "thrd_max":1.0, "thrd_min":1.0}
        self.file_path = "./data/ocpc_deep_bid_coef_dict.txt"


class MultiSrcBudgetDict(CommonDictFile):
    """MultiSrcBudgetDict"""
    def __init__(self):
        col_name_list = ["budget_id", "plan_id", "ratio"]
        self.file_init_string = ""
        super(MultiSrcBudgetDict, self).__init__(col_name_list)
        self.data_dict_base = {"budget_id":"3001", "plan_id":"0", "ratio":"0.1"}
        self.file_path = "./data/multi_src_budget_dict.txt"

class EncourageVideoReduceCostDict(CommonDictFile):
    """EncourageVideoReduceCostDict"""
    def __init__(self):
        col_name_list = ["cmatch", "plan_id", "consume"]
        self.file_init_string = ""
        super(EncourageVideoReduceCostDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":"3001", "plan_id":"0", "consume":"0.1"}
        self.file_path = "./data/encourage_video_reduce_cost_dict.txt"

class MultiSrcChargeDict(CommonDictFile):
    """MultiSrcChargeDict"""
    def __init__(self):
        col_name_list = ["budget_id", "plan_id", "ratio"]
        self.file_init_string = ""
        super(MultiSrcChargeDict, self).__init__(col_name_list)
        self.data_dict_base = {"budget_id":"3001", "plan_id":"0", "ratio":"0.1"}
        self.file_path = "./data/multi_src_charge_dict.txt"

class BesMultiSrcBudgetDict(CommonDictFile):
    """BesMultiSrcBudgetDict"""
    def __init__(self):
        col_name_list = ["budget_id", "plan_id", "ratio"]
        self.file_init_string = ""
        super(BesMultiSrcBudgetDict, self).__init__(col_name_list)
        self.data_dict_base = {"budget_id":"3001", "plan_id":"0", "ratio":"0.1"}
        self.file_path = "./data/bes_multi_src_budget_dict.txt"

class BesMultiSrcChargeDict(CommonDictFile):
    """BesMultiSrcChargeDict"""
    def __init__(self):
        col_name_list = ["budget_id", "plan_id", "ratio"]
        self.file_init_string = ""
        super(BesMultiSrcChargeDict, self).__init__(col_name_list)
        self.data_dict_base = {"budget_id":"3001", "plan_id":"0", "ratio":"0.1"}
        self.file_path = "./data/bes_multi_src_charge_dict.txt"

class UserEntityDict(CommonDictFile):
    """UserEntityDict"""
    def __init__(self):
        col_name_list = ["user_id", "entity_id"]
        self.file_init_string = ""
        super(UserEntityDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":"1001", "entity_id":"100001"}
        self.file_path = "./data/user_entity_dict.txt"

class SrcEntityBlackList(CommonDictFile):
    """SrcEntityBlackList"""
    def __init__(self):
        col_name_list = ["src_id", "entity_id"]
        self.file_init_string = ""
        super(SrcEntityBlackList, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":"1092", "entity_id":"100001"}
        self.file_path = "./data/src_entity_blacklist.txt"

class InstalledAppFilter(CommonDictFile):
    """installed_app_filter"""
    def __init__(self):
        col_name_list =["id_type", "id_value"]
        self.file_init_string = ""
        super(InstalledAppFilter, self).__init__(col_name_list)
        self.data_dict_base = {"id_type":"userid", "id_value":1}
        self.file_path = "./data/installed_app_filter.txt"

class TaxDeductionDict(CommonDictFile):
    """TaxDeductionDict"""
    def __init__(self):
        col_name_list =["user_id", "tax_total", "tax_detail_json"]
        self.file_init_string = ""
        super(TaxDeductionDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 24177428, "tax_total": 35, "tax_detail_json": "{'1':5,'2':10,'3':20}"}
        self.file_path = "./data/tax_deduction_dict.txt"

class ChannelTradeBlackList(CommonDictFile):
    """ChannelTradeDict"""
    def __init__(self):
        col_name_list = ["channel_id", "trade1"]
        self.file_init_string = ""
        super(ChannelTradeBlackList, self).__init__(col_name_list)
        self.data_dict_base = {"channel_id":"2017", "trade1":1}
        self.file_path = "./data/channel_trade_blacklist.txt"

class RefreshStateCountBlk(CommonDictFile):
    """RefreshStateCountBlk"""
    def __init__(self):
        col_name_list = ["src_id", "refresh_state", "session_refresh_count", "id_type", "id_val", "rank"]
        self.file_init_string = ""
        super(RefreshStateCountBlk, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":2019, "refresh_state":"1", "session_refresh_count":"2", "id_type":3, "id_val":4, "rank":5}
        self.file_path = "./data/refresh_state_count_blk.txt"


class PositionControlBlk(CommonDictFile):
    """PositionControlBlk"""
    def __init__(self):
        col_name_list = ["src_id", "refresh_state", "session_refresh_count", "id_type",
        "id_val", "rank", "position_step"]
        self.file_init_string = ""
        super(PositionControlBlk, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1092, "refresh_state":"1", "session_refresh_count":"2",
        "id_type":3, "id_val":4, "rank":2, "position_step":0}
        self.file_path = "./data/position_control_blk.txt"

class PositionShowRatioCoe(CommonDictFile):
    """PositionShowRatioCoe"""
    def __init__(self):
        col_name_list = ["src_id", "adv_position", "feed_charge_level", "ratio_coe"]
        self.file_init_string = ""
        super(PositionShowRatioCoe, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1092, "adv_position":4, "feed_charge_level":8, "ratio_coe":0.5}
        self.file_path = "./data/position_show_ratio_coe.txt"

class PositionShowRatioCoeByArpu(CommonDictFile):
    """PositionShowRatioCoeByArpu"""
    def __init__(self):
        col_name_list = ["src_id", "refresh_ceiling_state", "session_refresh", "adv_position",
                "feed_charge_level", "ratio_coe"]
        self.file_init_string = ""
        super(PositionShowRatioCoeByArpu, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1092, "refresh_ceiling_state":1, "session_refresh":"1",
                "adv_position":4, "feed_charge_level":8, "ratio_coe":0.5}
        self.file_path = "./data/position_show_ratio_coe_by_arpu.txt"

class AdjustAdloadCoeByArpuLevel(CommonDictFile):
    """AdjustAdloadCoeByArpuLevel"""
    def __init__(self):
        col_name_list = ["src_id", "refresh_state", "session_refresh",
                "feed_arpu_level", "ratio_coe"]
        self.file_init_string = ""
        super(AdjustAdloadCoeByArpuLevel, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": 1092, "refresh_state": "4", "session_refresh": "8",
                "feed_arpu_level": 3, "ratio_coe": 0.7}
        self.file_path = "./data/adjust_adload_coe_by_arpu_level.txt"

class PositionShowRatioByChannelid(CommonDictFile):
    """PositionShowRatioByChannelid"""
    def __init__(self):
        col_name_list = ["src_id", "position", "channel_id", "ratio_coe"]
        self.file_init_string = ""
        super(PositionShowRatioByChannelid, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1092, "position":4, "channel_id":"16", "ratio_coe":0.5}
        self.file_path = "./data/position_show_ratio_by_channelid_coe.txt"

class PositionCtrThrRatioByChannelid(CommonDictFile):
    """PositionCtrThrRatioByChannelid"""
    def __init__(self):
        col_name_list = ["src_id", "position", "channel_id", "ratio_coe"]
        self.file_init_string = ""
        super(PositionCtrThrRatioByChannelid, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1092, "position":4, "channel_id":"16", "ratio_coe":0.7}
        self.file_path = "./data/position_ctr_thr_ratio_by_channelid.txt"

class RefreshStateRankWhitelist(CommonDictFile):
    """RefreshStateRankWhitelist"""
    def __init__(self):
        col_name_list = ["src_id", "refresh_state", "id_type", "id_val", "rank"]
        self.file_init_string = ""
        super(RefreshStateRankWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1092, "refresh_state":"1", "id_type":3, "id_val":11, "rank":1}
        self.file_path = "./data/refresh_state_rank_whitelist.txt"

class PositionControlWhitelist(CommonDictFile):
    """PositionControlWhitelist"""
    def __init__(self):
        col_name_list = ["src_id", "refresh_state", "id_type", "id_val", "rank", "position_step"]
        self.file_init_string = ""
        super(PositionControlWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1092, "refresh_state":"1", "id_type":3, "id_val":11, "rank":1,
                "position_step":3}
        self.file_path = "./data/position_control_whitelist.txt"

class PidCidBlklist(CommonDictFile):
    """PidCidBlklist"""
    def __init__(self):
        col_name_list = ["pid", "cid"]
        self.file_init_string = ""
        super(PidCidBlklist, self).__init__(col_name_list)
        self.data_dict_base = {"pid":111, "cid":222}
        self.file_path = "./data/pid_cid_blklist.txt"

class PositionControlBlkWhite(CommonDictFile):
    """PositionControlBlkWhite"""
    def __init__(self):
        col_name_list = ["src_id", "refresh_state", "session_refresh_count", "id_type", "id_val",
                "rank", "position_step"]
        self.file_init_string = ""
        super(PositionControlBlkWhite, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1092, "refresh_state":"1", "session_refresh_count":"2",
                "id_type":3, "id_val":4, "rank":2, "position_step":0}
        self.file_path = "./data/position_control_blk_white.txt"

class RefreshStateCountBlkWhite(CommonDictFile):
    """RefreshStateCountBlkWhite"""
    def __init__(self):
        col_name_list = ["src_id", "refresh_state", "session_refresh_count", "id_type", "id_val", "rank"]
        self.file_init_string = ""
        super(RefreshStateCountBlkWhite, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1092, "refresh_state":"1", "session_refresh_count":"2", "id_type":3,
                "id_val":4, "rank":5}
        self.file_path = "./data/refresh_state_count_blk_white.txt"

class ProgramIdeaVideoMtPosterExtDict(CommonDictFile):
    """ProgramIdeaVideoMtPosterExtDict"""
    def __init__(self):
        col_name_list = ["ideaid", "program_title_id", "csid", "poster_ext", "csid_ext", "bottom_pic", "cover_tag",
                "width_height_ratio", "right_margin_ratio"]
        self.file_init_string = ""
        super(ProgramIdeaVideoMtPosterExtDict, self).__init__(col_name_list)
        self.data_dict_base = {"ideaid":"1111", "program_title_id":1001, "csid":2001, "poster_ext":"www.baidu.com",
                "csid_ext":30001, "bottom_pic":"www.baidu.com", "cover_tag":1, "width_height_ratio":0.5,
                "right_margin_ratio":0.3}
        self.file_path = "./data/program_idea_video_mt_poster_ext_dict.txt"

class ProgElementQDict(CommonDictFile):
    """ProgElementQDict"""
    def __init__(self):
        col_name_list = ["element_id", "element_q"]
        self.file_init_string = ""
        super(ProgElementQDict, self).__init__(col_name_list)
        self.data_dict_base = {"element_id":"1234", "element_q":0.6}
        self.file_path = "./data/prog_element_q_dict.txt"

class ProgCombQDict(CommonDictFile):
    """ProgCombQDict"""
    def __init__(self):
        col_name_list = ["comb_q_key", "comb_q"]
        self.file_init_string = ""
        super(ProgCombQDict, self).__init__(col_name_list)
        self.data_dict_base = {"comb_q_sign":"1234#666#12", "comb_q":0.6}
        self.file_path = "./data/prog_comb_q_dict.txt"

class ChannelTradeWhiteList(CommonDictFile):
    """ChannelTradeDict"""
    def __init__(self):
        col_name_list = ["channel_id", "trade1"]
        self.file_init_string = ""
        super(ChannelTradeWhiteList, self).__init__(col_name_list)
        self.data_dict_base = {"channel_id":"2017", "trade1":1}
        self.file_path = "./data/channel_trade_whitelist.txt"


class IdeaidAdvqDict(CommonDictFile):
    """IdeaidAdvqDict"""
    def __init__(self):
        col_name_list = ["ideaid", "criteria_score"]
        self.file_init_string = ""
        super(IdeaidAdvqDict, self).__init__(col_name_list)
        self.data_dict_base = {"ideaid":"2017", "criteria_score":"1"}
        self.file_path = "./data/ideaid_advq_dict.txt"


class Pic3tobigIdeaidImgSrcDict(CommonDictFile):
    """Pic3tobigIdeaidImgSrcDict"""
    def __init__(self):
        col_name_list = ["ideaid", "image_type", "images"]
        self.file_init_string = ""
        super(Pic3tobigIdeaidImgSrcDict, self).__init__(col_name_list)
        self.data_dict_base = {"ideaid":"2017", "image_type":"1", "images":""}
        self.file_path = "./data/pic_3tobig_ideaid_img_src_dict.txt"


class BcpAuthUserid(CommonDictFile):
    """BcpAuthUserid"""
    def __init__(self):
        col_name_list = ["user_id"]
        self.file_init_string = ""
        super(BcpAuthUserid, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":"123"}
        self.file_path = "./data/bcp_auth_userid.txt"


class FeedsUserTrade(CommonDictFile):
    """FeedsUserTrade dict"""
    def __init__(self):
        col_name_list = ["user_id", "trade_id", "trade_sub_id"]
        self.file_init_string = ""
        super(FeedsUserTrade, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":0, "trade_id":0, "trade_sub_id":0.0}
        self.file_path = "./data/feeds_user_trade_dict.txt"

class AdvCtrqDecay(CommonDictFile):
    """adv_ctrq_decay"""
    def __init__(self):
        col_name_list =["key_attr", "content"]
        self.file_init_string = ""
        super(AdvCtrqDecay, self).__init__(col_name_list)
        self.data_dict_base = {"key_attr":"dimension", "content":"brand"}
        self.file_path = "./data/adv_ctrq_decay.txt"

class AdvCtrqDecayBak(CommonDictFile):
    """adv_ctrq_decay_bak"""
    def __init__(self):
        col_name_list =["key_attr", "content"]
        self.file_init_string = ""
        super(AdvCtrqDecayBak, self).__init__(col_name_list)
        self.data_dict_base = {"key_attr":"dimension", "content":"brand"}
        self.file_path = "./data/adv_ctrq_decay_bak.txt"

class Pic3to1OptSelectDict(CommonDictFile):
    """pic 3to1 opt select dict"""
    def __init__(self):
        col_name_list = ["idea_id", "select_idx"]
        self.file_init_string = ""
        super(Pic3to1OptSelectDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":20171124, "select_idx":0}
        self.file_path = "./data/pic_3to1_opt_select_dict.txt"

class CityLevelDict(CommonDictFile):
    """city level dict"""
    def __init__(self):
        col_name_list = ["pid", "cid", "name", "level"]
        self.file_init_string = ""
        super(CityLevelDict, self).__init__(col_name_list)
        self.data_dict_base = {"pid":0, "cid":0, "name":"beijing", "level":"1"}
        self.file_path = "./data/city_level.txt"

class Pic3to1ThompsonSelectDict(CommonDictFile):
    """pic 3to1 select dict with thompson method"""
    def __init__(self):
        col_name_list = ["idea_id", "img_idx", "eshow", "click"]
        self.file_init_string = ""
        super(Pic3to1ThompsonSelectDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":20171124, "select_idx":0, "eshow":0, "click":0}
        self.file_path = "./data/pic_3to1_thompson_select_dict.txt"


class Pic3toBigPicDict(CommonDictFile):
    """pic 3to1 big pic"""
    def __init__(self):
        col_name_list = ["idea_id", "pic1", "pic2", "pic3", "big_pic"]
        self.file_init_string = ""
        super(Pic3toBigPicDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":20171124, "pic1":"", "pic2":"", "pic3":"", "big_pic":""}
        self.file_path = "./data/pic_3to_big_dict.txt"

class BesMtTransformTuBlackDict(CommonDictFile):
    """bes mt transform tu black dict"""
    def __init__(self):
        col_name_list = ["cmatch", "tu", "black_type"]
        super(BesMtTransformTuBlackDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":"700", "tu":"1288_tu", "black_type":[]}
        self.file_path = "./data/bes_mt_transform_tu_black_dict.txt"

class UCDict(CommonDictFile):
    """UCDict"""
    def __init__(self):
        col_name_list = ["refresh_state", "session_refresh_num", "pid", "cid", "rank", "user_nat_ctrq", "clk_rew_thr_ratio_max", "clk_rew_thr_ratio_min"]
        self.file_init_string = ""
        super(UCDict, self).__init__(col_name_list)
        self.data_dict_base = {"refresh_state":"", "session_refresh_num":"", "pid":1001, "cid":1002, "rank":1003, "user_nat_ctrq":10.04, "clk_rew_thr_ratio_max":10.05, "clk_rew_thr_ratio_min":10.06}
        self.file_path = "./data/uc_dict.txt"


class Pic3OrderWhtlist(CommonDictFile):
    """Pic3OrderWhtlist"""
    def __init__(self):
        col_name_list = ["id"]
        self.file_init_string = ""
        super(Pic3OrderWhtlist, self).__init__(col_name_list)
        self.data_dict_base = {"id":1}
        self.file_path = "./data/pic3_order_whtlist.txt"


class FeedPic3Pic1PeituList(CommonDictFile):
    """pic 3 pic peitu list"""
    def __init__(self):
        col_name_list = ["idea_id"]
        self.file_init_string = ""
        super(FeedPic3Pic1PeituList, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":20171124}
        self.file_path = "./data/pic3_pic1_peitulist.txt"

class PostRoiQ(CommonDictFile):
    """PostRoiQ dict"""
    def __init__(self):
        col_name_list = ["version", "dim", "id", "post_roiq"]
        self.file_init_string = ""
        super(PostRoiQ, self).__init__(col_name_list)
        self.data_dict_base = {"vesrion":0, "dim":1, "id":123, "post_roiq":50000}
        self.file_path = "./data/post_roiq_dict.txt"

class FeedOcpcPlusWhiteList(CommonDictFile):
    """FeedOcpcPlusWhiteList dict"""
    def __init__(self):
        col_name_list = ["dim", "id", "status", "ctl_ratio"]
        self.file_init_string = ""
        super(FeedOcpcPlusWhiteList, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "id":123, "status":1, "ctl_ratio":20}
        self.file_path = "./data/feed_ocpc_plus_white_list_dict.txt"

class OcpcFeedbackSmallFlowDict(CommonDictFile):
    "OcpcFeedbackSmallFlow Dict"
    def __init__(self):
        col_name_list = ["unit_id", "trans_type", "ocpc_bid", "reach_adjust_coe", "price_adjust_coe"]
        self.file_init_string = ""
        super(OcpcFeedbackSmallFlowDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 11111, "trans_type":4, "ocpc_bid":10000, "reach_adjust_coe": 0.9, "price_adjust_coe": 1.4}
        self.file_path = "./data/ocpc_feedback_small_dict.txt"

class OcpcFeedbackFullFlowDict(CommonDictFile):
    "OcpcFeedbackFullFlow Dict"
    def __init__(self):
        col_name_list = ["unit_id", "trans_type", "ocpc_bid", "reach_adjust_coe", "price_adjust_coe"]
        self.file_init_string = ""
        super(OcpcFeedbackFullFlowDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 11111, "trans_type":4, "ocpc_bid":10000, "reach_adjust_coe": 0.8, "price_adjust_coe": 1.2}
        self.file_path = "./data/ocpc_feedback_full_dict.txt"

class GameSupportRatioByCmatchDict(CommonDictFile):
    "GameSupportRatioByCmatchDict"
    def __init__(self):
        col_name_list = ["user_or_unit", "user_or_unit_level", "cmatch_level", "reach_adjust_coe", "price_ratio"]
        self.file_init_string = ""
        super(GameSupportRatioByCmatchDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_or_unit": 1, "user_or_unit_level": 2, "cmatch_level": 2,
            "reach_adjust_coe": 1.0, "price_ratio": 1.0}
        self.file_path = "./data/game_support_ratio_by_cmatch_dict.txt"

class KanOcpcFeedbackSmallFlowDictByCmatchDict(CommonDictFile):
    "KanOcpcFeedbackFullFlow Dict"
    def __init__(self):
        col_name_list = ["unit_id", "src_id_level", "trans_type", "ocpc_bid", "reach_adjust_coe", "price_adjust_coe"]
        self.file_init_string = ""
        super(KanOcpcFeedbackSmallFlowDictByCmatchDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 11111, "src_id_level":1, "trans_type":4, "ocpc_bid":10000,\
                "reach_adjust_coe": 0.8, "price_adjust_coe": 1.2}
        self.file_path = "./data/kan_ocpc_feedback_small_dict_by_cmatch_dict.txt"

class BesOcpcFeedbackSmallFlowDictByCmatchDict(CommonDictFile):
    "BesOcpcFeedbackFullFlow Dict"
    def __init__(self):
        col_name_list = ["unit_id", "src_id_level", "trans_type", "ocpc_bid", "reach_adjust_coe", "price_adjust_coe"]
        self.file_init_string = ""
        super(BesOcpcFeedbackSmallFlowDictByCmatchDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 11111, "src_id_level":1, "trans_type":4, "ocpc_bid":10000,\
                "reach_adjust_coe": 0.8, "price_adjust_coe": 1.2}
        self.file_path = "./data/bes_ocpc_feedback_small_dict_by_cmatch.txt"

class BesOcpcFeedbackDictByTuDict(CommonDictFile):
    "BesOcpcFeedbackDictByTu Dict"
    def __init__(self):
        col_name_list = ["unit_id", "tu", "factor_tag", "reach_adjust_coe", "price_adjust_coe"]
        self.file_init_string = ""
        super(BesOcpcFeedbackDictByTuDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 11111, "tu": "1288_tu", "factor_tag": 0,\
                "reach_adjust_coe": 0.7, "price_adjust_coe": 1.3}
        self.file_path = "./data/bes_ocpc_feedback_by_tu_dict.txt"

class BesOcpcFeedbackByBoostTypeDict(CommonDictFile):
    "BesOcpcFeedbackByBoostType Dict"
    def __init__(self):
        col_name_list = ["boost_type", "rank_type", "user_id", "reach_adjust_coe_boost"]
        self.file_init_string = ""
        super(BesOcpcFeedbackByBoostTypeDict, self).__init__(col_name_list)
        self.data_dict_base = {"boost_type": 11111, "rank_type":222, "user_id":3333, "reach_adjust_coe_boost":1.0}
        self.file_path = "./data/bes_ocpc_feedback_by_boost_type.txt"

class BesAdjustFeedbackDict(CommonDictFile):
    "BesAdjustFeedback Dict"
    def __init__(self):
        col_name_list = ["userid", "app_sid", "tu", "reach_adjust", "price_adjust"]
        self.file_init_string = ""
        super(BesAdjustFeedbackDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 11111, "app_sid":"222", "tu":"3333", "reach_adjust":1.0, "price_adjust":1.0}
        self.file_path = "./data/bes_adjust_feedback_dict.txt"

class GameSupportRatioCmatchLevelDict(CommonDictFile):
    "GameSupportRatioCmatchLevel Dict"
    def __init__(self):
        col_name_list = ["src_id", "level"]
        self.file_init_string = ""
        super(GameSupportRatioCmatchLevelDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": 1092, "level":1}
        self.file_path = "./data/game_support_ratio_cmatch_level_dict.txt"

class KanOcpcFeedbackCmatchLevelDict(CommonDictFile):
    "KanOcpcFeedbackFullFlow Dict"
    def __init__(self):
        col_name_list = ["src_id", "level"]
        self.file_init_string = ""
        super(KanOcpcFeedbackCmatchLevelDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": 1092, "src_id_level":1}
        self.file_path = "./data/kan_ocpc_feedback_cmatch_level_dict.txt"

class BesOcpcFeedbackCmatchLevelDict(CommonDictFile):
    "BesOcpcFeedbackFullFlow Dict"
    def __init__(self):
        col_name_list = ["src_id", "level"]
        self.file_init_string = ""
        super(BesOcpcFeedbackCmatchLevelDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": 1092, "src_id_level":1}
        self.file_path = "./data/bes_ocpc_feedback_cmatch_level_dict.txt"




class OcpcManualBidratioDict(CommonDictFile):
    "OcpcManualBidratio Dict"
    def __init__(self):
        col_name_list = ["id_dim", "id_value", "bidratio"]
        self.file_init_string = ""
        super(OcpcManualBidratioDict, self).__init__(col_name_list)
        self.data_dict_base = {"id_dim": 1, "id_value":1111, "bidratio":1.5}
        self.file_path = "./data/ocpc_manual_bidratio_dict.txt"

class AddIntentLogicAPPdict(CommonDictFile):
    "addintentlogicAPPdict"
    def __init__(self):
        col_name_list = ["query", "pvr"]
        self.file_init_string = ""
        super(AddIntentLogicAPPdict,  self).__init__(col_name_list)
        self.data_dict_base = {"query":"query1", "pvr":0.8}
        self.file_path = "./data/add_intent_logic_APP_dict.txt"

class AddIntentLogicWAPdict(CommonDictFile):
    "addintentlogicWAPdict"
    def __init__(self):
        col_name_list = ["query", "pvr"]
        self.file_init_string = ""
        super(AddIntentLogicWAPdict,  self).__init__(col_name_list)
        self.data_dict_base = {"query":"query1", "pvr":0.8}
        self.file_path = "./data/add_intent_logic_WAP_dict.txt"

class FtrlModel(CommonDictFile):
    """ftrl_model"""
    def __init__(self):
        col_name_list =["attr_sign", "weight"]
        self.file_init_string = ""
        super(FtrlModel, self).__init__(col_name_list)
        self.data_dict_base = {"attr_sign":111, "weight":0.1}
        self.file_path = "./data/ubmq_sign_dict.txt"

class OcpcTransidDict(CommonDictFile):
    """OcpcTransidDict"""
    def __init__(self):
        col_name_list = ["unit_id", "trans_id"]
        self.file_init_string = ""
        super(OcpcTransidDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":12345, "trans_id":1}
        self.file_path = "./data/ocpc_transid_dict.txt"

class LpTitleKeywordDict(CommonDictFile):
    """LpTitleKeywordDict"""
    def __init__(self):
        col_name_list = ["idea_id", "lp_title", "lp_keyword1", "lp_keyword2"]
        self.file_init_string = ""
        super(LpTitleKeywordDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":12345, "lp_title":"this is title",
                        "lp_keyword1": "keyword1", "lp_keyword2": "keyword2"}
        self.file_path = "./data/lp_title_keyword_dict.txt"

class UnitidAttentionDict(CommonDictFile):
    """
    unitid attention dict
    """
    def __init__(self):
        col_name_list = ["unit_id", "unitid_query_profile", "unitid_secondary_category",
                "unitid_attention_video", "unitid_video_sub_category", "unitid_short_attentions"]
        self.file_init_string = ""
        super(UnitidAttentionDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":12345,
                "unitid_query_profile": "unitid query profile",
        "unitid_secondary_category": "unitid secondary category",
        "unitid_attention_video": "unitid attention video",
        "unitid_video_sub_category": "unitid video sub_category",
        "unitid_short_attentions": "unitid short attentions"}
        self.file_path = "./data/unitid_attention.txt"

class TopviewTradeMapPoster(CommonDictFile):
    """TopviewTradeMapPoster"""
    def __init__(self):
        col_name_list =["trade1", "image_url"]
        self.file_init_string = ""
        super(TopviewTradeMapPoster, self).__init__(col_name_list)
        self.data_dict_base = {"trade1": 1111, "image_url": "image_url"}
        self.file_path = "./data/topview_trade_map_poster_dict.txt"


class VideoFloatMultiDict(CommonDictFile):
    """VideoFloatMultiDict"""
    def __init__(self):
        col_name_list =["idea_id", "subtitle"]
        self.file_init_string = ""
        super(VideoFloatMultiDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id": 444, "subtitle": "nihao##hello##bonjour"}
        self.file_path = "./data/video_float_multi_dict.txt"

class FloatingButtonMulti(CommonDictFile):
    """FloatingButtonMulti"""
    def __init__(self):
        col_name_list =["idea_id", "button"]
        self.file_init_string = ""
        super(FloatingButtonMulti, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id": 444, "button": "nihao@hello@bonjour"}
        self.file_path = "./data/floating_button_multi.txt"

class VideoMaxSplitDict(CommonDictFile):
    """VideoMaxSplitDict"""
    def __init__(self):
        col_name_list = ["ori_url", "src_id", "new_url", "duration", "videoid"]
        self.file_init_string = ""
        super(VideoMaxSplitDict, self).__init__(col_name_list)
        self.data_dict_base = {"ori_url": "abc", "src_id": 1092, "new_url": "cba", "duration": 15, "videoid": 12345}
        self.file_path = "./data/video_max_split_dict.txt"

class CroppedVideoDict(CommonDictFile):
    """CroppedVideoDict"""
    def __init__(self):
        col_name_list = ["ori_url", "src_id", "new_url", "duration", "videoid", "video_file_size"]
        self.file_init_string = ""
        super(CroppedVideoDict, self).__init__(col_name_list)
        self.data_dict_base = {"ori_url": "abc", "src_id": 1092, "new_url": "cba", "duration": 15,
            "videoid": 12345, "video_file_size":54321}
        self.file_path = "./data/cropped_video_dict.txt"


class VideoMaxWhitelist(CommonDictFile):
    """VideoMaxWhitelist"""
    def __init__(self):
        col_name_list = ["field_id", "field_type"]
        self.file_init_string = ""
        super(VideoMaxWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"field_id": 142488, "field_type": 1}
        self.file_path = "./data/video_max_whitelist.txt"

class VideoMaxBlacklist(CommonDictFile):
    """VideoMaxBlacklist"""
    def __init__(self):
        col_name_list = ["idea_id"]
        self.file_init_string = ""
        super(VideoMaxBlacklist, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id": 142488}
        self.file_path = "./data/video_max_blacklist.txt"

class VideoUrlReplaceBD265Dict(CommonDictFile):
    """VideoUrlReplaceBD265Dict"""
    def __init__(self):
        col_name_list = ["ori_video_url", "bd265_video_url", "bitRate", "moovSize"]
        self.file_init_string = ""
        super(VideoUrlReplaceBD265Dict, self).__init__(col_name_list)
        self.data_dict_base = {"ori_video_url": "http://vcp.baidu.com/397f3e193cd9a996ca5c168157cc64e7.mp4",
                "bd265_video_url":"bd265videourl", "bitRate":123, "moovSize":321}
        self.file_path = "./data/video_url_replace_bd265_dict.txt"

class VideoUrlReplaceBD264PlusDict(CommonDictFile):
    """VideoUrlReplaceBD264PlusDict"""
    def __init__(self):
        col_name_list = ["ori_video_url", "bd264_plus_video_url", "bitRate", "moovSize"]
        self.file_init_string = ""
        super(VideoUrlReplaceBD264PlusDict, self).__init__(col_name_list)
        self.data_dict_base = {"ori_video_url": "http://vcp.baidu.com/397f3e193cd9a996ca5c168157cc64e7.mp4",
                "bd264_plus_video_url":"bd264plusvideourl", "bitRate":123, "moovSize":321}
        self.file_path = "./data/video_url_replace_bd264_plus_dict.txt"

class VideoMaxImageDict(CommonDictFile):
    """VideoMaxImageDict"""
    def __init__(self):
        col_name_list = ["idea_id", "background_image"]
        self.file_init_string = ""
        super(VideoMaxImageDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id": 142488, "background_image": "dancedancedance"}
        self.file_path = "./data/video_max_image_dict.txt"

class V2hAutoPicBlacklist(CommonDictFile):
    """V2hAutoPicBlacklist"""
    def __init__(self):
        col_name_list = ["idea_id", "program_title_id", "csid"]
        self.file_init_string = ""
        super(V2hAutoPicBlacklist, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id": 142488, "program_title_id": 1, "csid": 1}
        self.file_path = "./data/v2h_auto_pic_blacklist.txt"

class CommonStyleFieldDict(CommonDictFile):
    """CommonStyleFieldDict"""
    def __init__(self):
        col_name_list = ["key_id", "key_type", "src_id", "mt_id", "custom_json"]
        self.file_init_string = ""
        super(CommonStyleFieldDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id": 123, "key_type": 0, "src_id":1092, "mt_id":16518, "custom_json": ""}
        self.file_path = "./data/common_style_field_dict.txt"

class TitleReplaceExpDict(CommonDictFile):
    """TitleReplaceExpDict"""
    def __init__(self):
        col_name_list = ["key_id", "key_type", "title"]
        self.file_init_string = ""
        super(TitleReplaceExpDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id": 123, "key_type": 1, "title": ""}
        self.file_path = "./data/title_replace_exp_dict.txt"

class LinkDownloadInfo(CommonDictFile):
    """LinkDownloadInfo"""
    def __init__(self):
        col_name_list = ["idea_id", "apk_name", "app_url"]
        self.file_init_string = ""
        super(LinkDownloadInfo, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id": 142488, "apk_name": "dancedancedance", "app_url": "dancedancedance"}
        self.file_path = "./data/link_download_info.txt"

class AddLinkDownloadInfoDict(CommonDictFile):
    """AddLinkDownloadInfoDict"""
    def __init__(self):
        col_name_list = ["idea_id", "apk_name", "app_url",
        "app_version", "developer_name", "has_permission", "privacy_url", "doc_id"]
        self.file_init_string = ""
        super(AddLinkDownloadInfoDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id": 142488, "apk_name": "dancedancedance", "app_url": "dancedancedance",
        "app_version": "dancedancedance", "developer_name": "dancedancedance", "has_permission": 0,
        "privacy_url": "dancedancedance", "doc_id": "dancedancedance"}
        self.file_path = "./data/add_link_download_info_dict.txt"

class DownloadLpDict(CommonDictFile):
    """DownloadLpDict"""
    def __init__(self):
        col_name_list = ["idea_id", "slot1", "slot2", "slot3", "slot4", "slot5",
                "slot6", "slot7", "slot8", "slot9", "slot10", "slot11", "slot12",
                "slot13", "slot14", "slot15"]
        self.file_init_string = ""
        super(DownloadLpDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":12345, "slot1": "slot1", "slot2": "slot2",
                "slot3": "slot3", "slot4": "slot4", "slot5": "slot5",
                "slot6": "slot6", "slot7": "slot7", "slot8": "slot8",
                "slot9": "slot9", "slot10": "slot10", "slot11": "slot11",
                "slot12": "slot12", "slot13": "slot13", "slot14": "slot14",
                "slot15": "slot15"}
        self.file_path = "./data/download_lp_dict.txt"

class ProgrammaticCreativeSelectMtDict(CommonDictFile):
    """programmatic_creative_select_mt_dict"""
    def __init__(self):
        col_name_list =["idea_id", "unit_id", "pic_title"]
        self.file_init_string = ""
        super(ProgrammaticCreativeSelectMtDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":"123456", "unit_id":"12345", "pic_title":[]}
        self.file_path = "./data/programmatic_creative_select_mt_dict.txt"


class BigPicDict(CommonDictFile):
    """big_pic_dict"""
    def __init__(self):
        col_name_list =["key", "pic"]
        self.file_init_string = ""
        super(BigPicDict, self).__init__(col_name_list)
        self.data_dict_base = {"key":"12345", "pic":"4"}


class BigPicOptDict(CommonDictFile):
    """big_pic_opt_dict"""
    def __init__(self):
        col_name_list =["idea_id", "keys"]
        self.file_init_string = ""
        super(BigPicOptDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":"12345", "keys":[]}


class FeedNewUserAdvWhiteList(CommonDictFile):
    """FeedNewUserAdvWhiteList"""
    def __init__(self):
        col_name_list = ["idea_id"]
        self.file_init_string = ""
        super(FeedNewUserAdvWhiteList, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":1111}
        self.file_path = "./data/new_user_adv_white_list_dict.txt"

class AutoAddNewstyleDict(CommonDictFile):
    """AutoAddNewstyleDict"""
    def __init__(self):
        col_name_list = ["idea_id", "newstyle_mt_id", "json_id", "newstyle_json"]
        self.file_init_string = ""
        super(AutoAddNewstyleDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":12345, "newstyle_mt_id":1, "json_id":1, "newstyle_json":"klsj"}
        self.file_path = "./data/auto_add_newstyle_dict.txt"

class FormPreposeInfo(CommonDictFile):
    """FormPreposeInfo"""
    def __init__(self):
        col_name_list = ["url_sign", "newstyle_mt_id", "json_id", "newstyle_json", "comment", "add_param_to_lp_url"]
        self.file_init_string = ""
        super(FormPreposeInfo, self).__init__(col_name_list)
        self.data_dict_base = {"url_sign":12345, "newstyle_mt_id":1, "json_id":1, "newstyle_json":"klsj","comment": "123", "add_param_to_lp_url":1}
        self.file_path = "./data/form_prepose_info.txt"

class DownloadMtDict(CommonDictFile):
    """DownloadMtDict"""
    def __init__(self):
        col_name_list = ["idea_id", "os_type",  "newstyle_mt_id", "json_id", "newstyle_json"]
        self.file_init_string = ""
        super(DownloadMtDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":12345, "os_type":2, "newstyle_mt_id":1, "json_id":1, "newstyle_json":"klsj"}
        self.file_path = "./data/download_mt_dict.txt"

class Pic3SelectOrderDict(CommonDictFile):
    """Pic3SelectOrderDict"""
    def __init__(self):
        col_name_list = ["idea_id", "convergence",  "best_idx_fix_value"]
        self.file_init_string = ""
        super(Pic3SelectOrderDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":12345, "convergence":1, "best_idx_fix_value":1}
        self.file_path = "./data/pic3_select_order_dict.txt"

class Pic3SelectOrderUrlDict(CommonDictFile):
    """Pic3SelectOrderUrlDict"""
    def __init__(self):
        col_name_list = ["url1_sign", "url2_sign", "url3_sign", "convergence",  "best_idx_fix_value"]
        self.file_init_string = ""
        super(Pic3SelectOrderUrlDict, self).__init__(col_name_list)
        self.data_dict_base = {"url1_sign":12345, "url2_sign":12345, "url3_sign":12345,"convergence":1, "best_idx_fix_value":1}
        self.file_path = "./data/pic3_select_order_url_dict.txt"

class WifiMtTradeAdjustCtrq(CommonDictFile):
    """MtTradeAdjustCtrq"""
    def __init__(self):
        col_name_list = ["nettype", "mt_id", "trade_id", "ctrq_correct_ratio"]
        self.file_init_string = ""
        super(WifiMtTradeAdjustCtrq, self).__init__(col_name_list)
        self.data_dict_base = {"nettype":1, "mt_id":12345, "trade_id":1, "ctrq_correct_ratio":1.0}
        self.file_path = "./data/wifi_mt_trade_adjust_ctrq.txt"

class SuspectPunishRatioDict(CommonDictFile):
    """SuspectPunishRatioDict"""
    def __init__(self):
        col_name_list = ["suspect_level", "show_prob"]
        self.file_init_string = ""
        super(SuspectPunishRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"suspect_level":1, "show_prob":1.0}
        self.file_path = "./data/suspect_punish_ratio_dict.txt"

class OcpcToOcpmDict(CommonDictFile):
    """OcpcToOcpmDict"""
    def __init__(self):
        col_name_list = ["unit_id"]
        self.file_init_string = ""
        super(OcpcToOcpmDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":12345}
        self.file_path = "./data/ocpc_to_ocpm_dict.txt"

class SubtitleProcessDict(CommonDictFile):
    """SubtitleProcessDict"""
    def __init__(self):
        col_name_list = ["plan_id", "additional_info"]
        self.file_init_string = ""
        super(SubtitleProcessDict, self).__init__(col_name_list)
        self.data_dict_base = {"plan_id":12345, "additional_info":"downloaded 1500"}
        self.file_path = "./data/subtitle_process_dict.txt"

class CommentMingshiDict(CommonDictFile):
    """comment_mingshi_dict"""
    def __init__(self):
        col_name_list = ["idea_id", "comment_flag", "additional_info"]
        self.file_init_string = ""
        super(CommentMingshiDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":12345, "comment_flag":1, "additional_info":"downloaded 1500"}
        self.file_path = "./data/comment_mingshi_dict.txt"

class CpmUnitidTypeDict(CommonDictFile):
    """CpmUnitidTypeDict"""
    def __init__(self):
        col_name_list = ["unit_id", "cpm_unitid_type"]
        self.file_init_string = ""
        super(CpmUnitidTypeDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":12345, "cpm_unitid_type":1}
        self.file_path = "./data/cpm_unitid_type_dict.txt"


class BesSmartBidDict(CommonDictFile):
    """BesSmartBidDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "bid_ratio"]
        self.file_init_string = ""
        super(BesSmartBidDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":716, "app_sid":"appsid111", "tu":"tu222", "bid_ratio":0.9}
        self.file_path = "./data/bes_bid_ratio_dict.txt"


class BesCtrThrDict(CommonDictFile):
    """BesCtrThrDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "matchtype", "ctr_thr"]
        self.file_init_string = ""
        super(BesCtrThrDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":716, "app_sid":"appsid111", "tu":"tu222", "matchtype":0, "ctr_thr":0}
        self.file_path = "./data/bes_ctr_thr_dict.txt"


class BesCvrThrDict(CommonDictFile):
    """BesCvrThrDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "cvr_thr"]
        self.file_init_string = ""
        super(BesCvrThrDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":908, "app_sid":"appsid111", "tu":"tu222", "cvr_thr":1001}
        self.file_path = "./data/cvr_filter_dict.txt"


class BesCpmThrDict(CommonDictFile):
    """BesCpmThrDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "matchtype", "cpm_thr"]
        self.file_init_string = ""
        super(BesCpmThrDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":716, "app_sid":"appsid111", "tu":"tu222", "matchtype":0, "cpm_thr":0}
        self.file_path = "./data/bes_cpm_thr_dict.txt"


class OcpcProductReverseExpDict(CommonDictFile):
    """OcpcProductReverseExpDict"""
    def __init__(self):
        col_name_list = ["id", "dim", "avg_roiq"]
        self.file_init_string = ""
        super(OcpcProductReverseExpDict, self).__init__(col_name_list)
        self.data_dict_base = {"id":1001, "dim":1, "avg_roiq":0.3}
        self.file_path = "./data/ocpc_reverse_as_multi_dict.txt"

class BesUseridMobileBlacklistDict(CommonDictFile):
    """BesUseridMobileBlacklistDict"""
    def __init__(self):
        col_name_list = ["userid", "mobile_model"]
        self.file_init_string = ""
        super(BesUseridMobileBlacklistDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid":11111, "mobile_model":"iphone15,5"}
        self.file_path = "./data/bes_userid_mobile_blacklist_dict.txt"


class BesEntityidUpdateUaDict(CommonDictFile):
    """BesEntityidUpdateUaDict"""
    def __init__(self):
        col_name_list = ["entity_id", "app_sid", "tu", "mobile_model", "os_version", "ua"]
        self.file_init_string = ""
        super(BesEntityidUpdateUaDict, self).__init__(col_name_list)
        self.data_dict_base = {"entity_id":11111, "app_sid":"aaabbb", "tu":"111222",
                "mobile_model":"iphone15,5", "os_version":"15.6.1",
                "ua":"Mozilla/5.0 (iPhone12,1; iOS 15.6.1) BaiDuXAdManager/2016-03-21"}
        self.file_path = "./data/bes_entityid_replace_ua_dict.txt"

class EntityidTuRegenerateUaDict(CommonDictFile):
    """EntityidTuRegenerateUaDict"""
    def __init__(self):
        col_name_list = ["entity_id", "user_id", "app_sid", "tu", "ua"]
        self.file_init_string = ""
        super(EntityidTuRegenerateUaDict, self).__init__(col_name_list)
        self.data_dict_base = {"entity_id":11111, "user_id":"123", "app_sid":"aaabbb", "tu":"111222",
                "ua":"Mozilla/5.0 (iPhone12,1; iOS 15.6.1) BaiDuXAdManager/2016-03-21"}
        self.file_path = "./data/bes_entityid_tu_regenerate_ua_dict.txt"

class AndersenStyleTransferDict(CommonDictFile):
    """AndersenStyleTransferDict"""
    def __init__(self):
        col_name_list = ["idea_id", "andersen_mtid"]
        self.file_init_string = ""
        super(AndersenStyleTransferDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":123, "ctrq_correct_ratio":16515}
        self.file_path = "./data/andersen_style_transfer_dict.txt"


class MultiSrcChargeMingshiYouxuan(CommonDictFile):
    """MultiSrcChargeMingshiYouxuan"""
    def __init__(self):
        col_name_list = ["budget_id", "user_id", "ratio"]
        self.file_init_string = ""
        super(MultiSrcChargeMingshiYouxuan, self).__init__(col_name_list)
        self.data_dict_base = {"budget_id":3001, "user_id":"11111", "ratio":0.15}
        self.file_path = "./data/multi_charge_control_mingshi_youxuan.txt"


class MingshiYouxuanUser(CommonDictFile):
    """MingshiYouxuanUser"""
    def __init__(self):
        col_name_list = ["user_id"]
        self.file_init_string = ""
        super(MingshiYouxuanUser, self).__init__(col_name_list)
        self.file_path = "./data/mingshi_youxuan_user_list.txt"


class ReviseOcpmPriceCtrq(CommonDictFile):
    """ReviseOcpmPriceCtrq"""
    def __init__(self):
        col_name_list = ["src_id", "ctrq_seg", "price_revise_ratio"]
        self.file_init_string = ""
        super(ReviseOcpmPriceCtrq, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1092, "ctrq_seg":100, "price_revise_ratio":0.15}
        self.file_path = "./data/revise_ocpm_price_ctrq.txt"


class MultiSrcTagChargeControl(CommonDictFile):
    """MultiSrcTagChargeControl"""
    def __init__(self):
        col_name_list = ["budget_id", "plan_id", "tag", "ratio"]
        self.file_init_string = ""
        super(MultiSrcTagChargeControl, self).__init__(col_name_list)
        self.file_path = "./data/multi_src_tag_charge_control.txt"


class AppsidTuTagDict(CommonDictFile):
    """AppsidTuTagDict"""
    def __init__(self):
        col_name_list = ["app_sid", "tu", "tag"]
        self.file_init_string = ""
        super(AppsidTuTagDict, self).__init__(col_name_list)
        self.file_path = "./data/appsid_tu_tag_dict.txt"


class ScvrqUnitidBlacklistDict(CommonDictFile):
    """unitid_over_roisortq"""
    def __init__(self):
        col_name_list =["unit_id"]
        self.file_init_string = ""
        super(ScvrqUnitidBlacklistDict, self).__init__(col_name_list)
        self.file_path = "./data/scvrq_unitid_blacklist_dict.txt"


class MiniProgAppid(CommonDictFile):
    """MiniProgAppid"""
    def __init__(self):
        col_name_list = ["app_key", "app_id"]
        self.file_init_string = ""
        super(MiniProgAppid, self).__init__(col_name_list)
        self.file_path = "./data/mini_prog_appid.txt"

class PaWhiteEntityDict(CommonDictFile):
    """PaWhiteEntityDict"""
    def __init__(self):
        col_name_list = ["entity"]
        self.file_init_string = ""
        super(PaWhiteEntityDict, self).__init__(col_name_list)
        self.file_path = "./data/pa_white_entity_dict.txt"

class LowBudgetWhiteList(CommonDictFile):
    """LowBudgetWhiteList"""
    def __init__(self):
        col_name_list = ["id_type", "id_value", "bid"]
        self.file_init_string = ""
        super(LowBudgetWhiteList, self).__init__(col_name_list)
        self.data_dict_base = {"id_type":4, "id_value":123, "bid":200}
        self.file_path = "./data/low_budget_white_list.txt"


class LowBudgetCtrlDict(CommonDictFile):
    """LowBudgetCtrlDict"""
    def __init__(self):
        col_name_list = ["id_type", "id_value"]
        self.file_init_string = ""
        super(LowBudgetCtrlDict, self).__init__(col_name_list)
        self.data_dict_base = {"id_type":4, "id_value":123}
        self.file_path = "./data/low_budget_ctrl_dict.txt"


class UseridCategoryDict(CommonDictFile):
    """UseridCategoryDict"""
    def __init__(self):
        col_name_list = ["user_id", "category"]
        self.file_init_string = ""
        super(UseridCategoryDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":1, "category":1}
        self.file_path = "./data/userid_category_dict.txt"

class ReviseOcpmPriceUnitid(CommonDictFile):
    """ReviseOcpmPriceUnitid"""
    def __init__(self):
        col_name_list = ["src_id", "unit_id", "price_revise_ratio"]
        self.file_init_string = ""
        super(ReviseOcpmPriceUnitid, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1092, "unit_id":100, "price_revise_ratio":0.15}
        self.file_path = "./data/revise_ocpm_price_unitid.txt"

class PicTransferBlackList(CommonDictFile):
    """PicTransferBlackList"""
    def __init__(self):
        col_name_list = ["idea_id"]
        self.file_init_string = ""
        super(PicTransferBlackList, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":1111}
        self.file_path = "./data/pic_transfer_blacklist.txt"

class ProgramBlackList(CommonDictFile):
    """ProgramBlackList"""
    def __init__(self):
        col_name_list = ["idea_id"]
        self.file_init_string = ""
        super(ProgramBlackList, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":1111}
        self.file_path = "./data/prog_blacklist_dict.txt"

class FeedSmartTitleBlacklist(CommonDictFile):
    """FeedSmartTitleBlacklist"""
    def __init__(self):
        col_name_list = ["tit_id"]
        self.file_init_string = ""
        super(FeedSmartTitleBlacklist, self).__init__(col_name_list)
        self.data_dict_base = {"tit_id":12345}
        self.file_path = "./data/feed_smart_title_blacklist.txt"


class FeedSmartTitleUserWhitelist(CommonDictFile):
    """FeedSmartTitleUserWhitelist"""
    def __init__(self):
        col_name_list = ["user_id"]
        self.file_init_string = ""
        super(FeedSmartTitleUserWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":123456}
        self.file_path = "./data/feed_smart_title_user_whitelist.txt"

class FeedSmartTitleDict(CommonDictFile):
    """FeedSmartTitleDict"""
    def __init__(self):
        col_name_list = ["idea_id", "title_sign", "title_info_json"]
        self.file_init_string = ""
        super(FeedSmartTitleDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":123456, "title_sign":111111, "title_info_json":"123"}
        self.file_path = "./data/feed_smart_title_dict.txt"


class AdaptPicImageTypeDict(CommonDictFile):
    """AdaptPicImageTypeDict"""
    def __init__(self):
        col_name_list = ["cmatch", "adapt_pic_width", "adapt_pic_height", "image_type"]
        self.file_init_string = ""
        super(AdaptPicImageTypeDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":700, "adapt_pic_width":640,
                               "adapt_pic_height":270, "image_type":0}
        self.file_path = "./data/adapt_pic_image_type_dict.txt"

class AndersenSelfimgEditDict(CommonDictFile):
    """AndersenSelfimgEditDict"""
    def __init__(self):
        col_name_list =["idea_id", "ori_csid", "change_imgs"]
        self.file_init_string = ""
        super(AndersenSelfimgEditDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":11111, "ori_csid":"111,111#222,222#333,333", \
                               "change_imgs":'[ \
                                {"mode":"1", \
                                 "pictures": [{"image": "www.baidu.com", "csid": "444,444"}, \
                                     {"image": "www.google.com", "csid": "555,555"}, \
                                     {"image": "www.bing.com", "csid": "666,666"}]}, \
                                {"mode":"2", \
                                 "pictures": [{"image": "www.microsoft.com", "csid": "777,777"}, \
                                     {"image": "www.facebook.com", "csid": "888,888"}, \
                                     {"image": "www.amazon.com", "csid": "999,999"}]} \
                               ]'}
        self.file_path = "./data/andersen_selfimg_edit_dict.txt"


class HuichuanGameVerticalInfoDict(CommonDictFile):
    """huichuan_game_vertical_info"""
    def __init__(self):
        col_name_list =["sign", "huichuan_game_query_info"]
        self.file_init_string = ""
        super(user_trade, self).__init__(col_name_list)
        self.data_dict_base = {"sign":12158534609423826944, "huichuan_game_query_info":'[]'}
        self.file_path = "./data/huichuan_game_vertical_info_dict.txt"

class ProgLightFrameworkCombDict(CommonDictFile):
    """proglightframeworkcombdict"""
    def __init__(self):
        col_name_list =["ideaid", "prog_flow_level", "prog_light_framework_comb_info"]
        self.file_init_string = ""
        super(ProgLightFrameworkCombDict, self).__init__(col_name_list)
        self.data_dict_base = {"ideaid":12345, "prog_flow_level":1, "prog_light_framework_comb_info":'[]'}
        self.file_path = "./data/prog_light_framework_comb_dict.txt"

class ProgLightFlowLevelDict(CommonDictFile):
    """proglightflowleveldict"""
    def __init__(self):
        col_name_list =["src_id", "tu", "prog_flow_level"]
        self.file_init_string = ""
        super(ProgLightFlowLevelDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1288, "tu":"*", "prog_flow_level":1}
        self.file_path = "./data/prog_light_flow_level_dict.txt"


class ReviseOcpmPriceScvr(CommonDictFile):
    """ReviseOcpmPriceScvr"""
    def __init__(self):
        col_name_list = ["src_id", "scvr_seg", "price_revise_ratio"]
        self.file_init_string = ""
        super(ReviseOcpmPriceScvr, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1306, "scvr_seg":1000000, "price_revise_ratio":0.15}
        self.file_path = "./data/revise_ocpm_price_scvr.txt"

class IntentRoiqFilterDict(CommonDictFile):
    """intent roiq filter dict"""
    def __init__(self):
        col_name_list = ["unit_id", "intent_level", "roiq_thr"]
        self.file_init_string = ""
        super(IntentRoiqFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":1000, "intent_level":30, "roiq_thr":100}
        self.file_path = "./data/intent_roiq_filter_dict.txt"


class AdvancedStyleDict(CommonDictFile):
    """advanced style dict"""
    def __init__(self):
        col_name_list =["idea_id", "mt_id", "style_json"]
        self.file_init_string = ""
        super(AdvancedStyleDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":111, "mt_id":16546, "style_json":'{"origin_image":"http://www.baidu.com.png","animateInfo":{"cell_move":{"startY":0.8,"endY":0.2},"animation":[{"startX":1,"endX":0,"startY":1,"endY":1,"alphaStart":0,"alphaEnd":1,"image":"http://hip.baidu.com/animate.png"}]}}'}
        self.file_path = "./data/advanced_style_dict.txt"

class AdvancedStyleAnimateDict(CommonDictFile):
    """advanced style animate dict"""
    def __init__(self):
        col_name_list =["idea_id", "mt_id", "style_json"]
        self.file_init_string = ""
        super(AdvancedStyleAnimateDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":111, "mt_id":16546,
                "style_json":'{"origin_image":"http://www.baidu.com.png",\
"animateInfo":{"cell_move":{"startY":0.8,"endY":0.2},\
"animation":[{"startX":1,"endX":0,"startY":1,"endY":1,\
"alphaStart":0,"alphaEnd":1,"image":"http://hip.baidu.com/animate.png"}]}}'}
        self.file_path = "./data/advanced_style_animate_dict.txt"

class AidTradeSrcMtRatioDict(CommonDictFile):
    """AidTradeSrcMtRatioDict"""
    def __init__(self):
        col_name_list = ["trade_id", "src_id", "ori_mt_id", "mt_id", "aid_cpm_w", "aid_cpm_b"]
        self.file_init_string = ""
        super(AidTradeSrcMtRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"trade_id":123, "src_id":1092, "ori_mt_id":123,
                "mt_id":123, "aid_cpm_w":2.0, "aid_cpm_b":5,}
        self.file_path = "./data/aid_trade_src_mt_ratio_dict.txt"

class VideoQualityScoreDict(CommonDictFile):
    """VideoQualityScoreDict"""
    def __init__(self):
        col_name_list = ["videoid", "score"]
        self.file_init_string = ""
        super(VideoQualityScoreDict, self).__init__(col_name_list)
        self.data_dict_base = {"videoid":123, "score":10}
        self.file_path = "./data/video_quality_score_dict.txt"

class VideoQualityScoreRatioDict(CommonDictFile):
    """VideoQualityScoreRatioDict"""
    def __init__(self):
        col_name_list = ["video_quality_score", "trade_id", "ratio", "mincpm_deta_w",
                "min_video_quality_score_w"]
        self.file_init_string = ""
        super(VideoQualityScoreRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"video_quality_score":10, "trade_id":1, "ratio":1.5,
                "mincpm_deta_w":1.2, "min_video_quality_score_w":2}
        self.file_path = "./data/video_quality_score_ratio_dict.txt"

class TiebaTitleIndividuation(CommonDictFile):
    """tieba title individuation"""
    def __init__(self):
        col_name_list =["forum_id", "forum_dir", "trade1", "forum_second_dir",
                "trade2", "title_pre1", "title_pre2", "title_pre3"]
        self.file_init_string = ""
        super(TiebaTitleIndividuation, self).__init__(col_name_list)
        self.data_dict_base = {"forum_id": 123, "forum_dir": "test1", "trade1": 124,
                "forum_second_dir": "test2", "trade2": 125, "title_pre1": "ps1",
                "title_pre2": "ps2", "title_pre3": "ps3"}
        self.file_path = "./data/tieba_title_individuation.txt"

class TiebaLongTitleReplaceDict(CommonDictFile):
    """tieba long title replace"""
    def __init__(self):
        col_name_list =["unit_id", "long_title"]
        self.file_init_string = ""
        super(TiebaLongTitleReplace, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 123, "long_title": "test1"}
        self.file_path = "./data/tieba_long_title_replace.txt"


class TiebaTitleWhitelist(CommonDictFile):
    """tieba title white list"""
    def __init__(self):
        col_name_list =["unit_id"]
        self.file_init_string = ""
        super(TiebaTitleWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 11111}
        self.file_path = "./data/tieba_title_whitelist.txt"


class ProtectAdCpmByMincpmDict(CommonDictFile):
    """protect ad cpm by mincpm"""
    def __init__(self):
        col_name_list = ["app_sid", "tu", "mincpm"]
        self.file_init_string = ""
        super(ProtectAdCpmByMincpmDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid":"1300_appsid", "tu":"1300_tu", "mincpm":1.0}
        self.file_path = "./data/protect_ad_cpm_dict.txt"


class CsidBlacklistDict(CommonDictFile):
    """Csid Blacklist Dict"""
    def __init__(self):
        col_name_list =["userid", "csid"]
        self.file_init_string = ""
        super(CsidBlacklistDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid":11111, "csid":"123,456"}
        self.file_path = "./data/andersen_csid_blacklist.txt"


class BaiJiaHaoBlackList(CommonDictFile):
    """ baijiahao nid blacklist """
    def __init__(self):
        col_name_list = ["nid", "unit_id"]
        self.file_init_string = ""
        super(BaiJiaHaoBlackList, self).__init__(col_name_list)
        self.data_dict_base = {"nid":"111111", "unit_id":123}
        self.file_path = "./data/baijiahao_nid_blacklist.txt"


class CtrqSupportDict(CommonDictFile):
    """ Q support """
    def __init__(self):
        col_name_list = ["id_type", "id_value", "ctrq_adust_ratio"]
        self.file_init_string = ""
        super(CtrqSupportDict, self).__init__(col_name_list)
        self.data_dict_base = {"id_type":2, "id_value":123, "ctrq_adust_ratio":1.2}
        self.file_path = "./data/ctrq_support_dict.txt"

class GameUserSupportDict(CommonDictFile):
    """ game user Q support """
    def __init__(self):
        col_name_list = ["unit_id", "ctrq_support_ratio"]
        self.file_init_string = ""
        super(GameUserSupportDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":24447731, "ctrq_support_ratio":1.2}
        self.file_path = "./data/game_unit_qratio.tsv"

class OcpcLevelBidratioDict(CommonDictFile):
    """ ocpc_level_bid_ratio_dict """
    def __init__(self):
        col_name_list = ["unit_id", "ocpc_ad_state", "bid_ratio"]
        self.file_init_string = ""
        super(OcpcLevelBidratioDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":123, "ocpc_ad_state":1, "bid_ratio":0.8}
        self.file_path = "./data/ocpc_level_bid_ratio_dict.txt"

class FeedPic3Pic1BlackList(CommonDictFile):
    """ feed_pic3_pic1_black_list """
    def __init__(self):
        col_name_list = ["idea_id"]
        self.file_init_string = ""
        super(FeedPic3Pic1BlackList, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":123}
        self.file_path = "./data/pic3_pic1_blacklist.txt"

class ThreePicTransformBlackDict(CommonDictFile):
    """ three_pic_transform_black_dict """
    def __init__(self):
        col_name_list = ["idea_id", "key_type", "filter_level"]
        self.file_init_string = ""
        super(ThreePicTransformBlackDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":12399999, "key_type":1, "filter_level":1}
        self.file_path = "./data/idea_zongkong_zk.txt"


class CtrqSrcIdAdjustDict(CommonDictFile):
    "CtrqSrcIdAdjustDict"
    def __init__(self):
        col_name_list = ["src_id", "ctrq_src_id_adjust_coe"]
        self.file_init_string = ""
        super(CtrqSrcIdAdjustDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1244, "ctrq_src_id_adjust_coe":0.8}
        self.file_path = "./data/ctrq_src_id_adjust_dict.txt"


class CloseqBucketAdjustDict(CommonDictFile):
    "CloseqBucketAdjustDict"
    def __init__(self):
        col_name_list = ["src_id", "bucket_id", "closeq_bucket_adjust_coe"]
        self.file_init_string = ""
        super(CloseqBucketAdjustDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1262, "bucket_id":5, "closeq_bucket_adjust_coe":0.5}
        self.file_path = "./data/closeq_bucket_adjust_dict.txt"


class BesPicImageTypeDict(CommonDictFile):
    """ReviseOcpmPriceCtrq"""
    def __init__(self):
        col_name_list = ["pic_width", "pic_height", "image_type_list"]
        self.file_init_string = ""
        super(BesPicImageTypeDict, self).__init__(col_name_list)
        self.data_dict_base = {"pic_width":"1280", "pic_height":"720", "image_type_list":[]}
        self.file_path = "./data/bes_pic_image_type_dict.txt"


class IdeaShowClkDelayDict(CommonDictFile):
    """IdeaShowClkDelayDict"""
    def __init__(self):
        col_name_list =["idea_id", "show_clk_delay"]
        self.file_init_string = ""
        super(IdeaShowClkDelayDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id": 1, "show_clk_delay": 111}
        self.file_path = "./data/idea_show_clk_delay_dict.txt"

class ShowClkDelayDict(CommonDictFile):
    """ShowClkDelayDict"""
    def __init__(self):
        col_name_list =["key", "show_clk_delay"]
        self.file_init_string = ""
        super(ShowClkDelayDict, self).__init__(col_name_list)
        self.data_dict_base = {"key": "1", "show_clk_delay": 111}
        self.file_path = "./data/show_clk_delay_dict.txt"

class LieBiaoChargeControlDict(CommonDictFile):
    """LieBiaoChargeControlDict"""
    def __init__(self):
        col_name_list = ["budget_id", "plan_id", "ratio"]
        self.file_init_string = ""
        super(LieBiaoChargeControlDict, self).__init__(col_name_list)
        self.data_dict_base = {"budget_id": 2001, "plan_id": 1, "ratio": 0.1}
        self.file_path = "./data/liebiao_charge_control_dict.txt"


class OcpmFeedbackDict(CommonDictFile):
    "OcpmFeedback Dict"
    def __init__(self):
        col_name_list = ["unit_id", "trans_type", "o_bid", "reach_adjust_coe", "price_adjust_coe"]
        self.file_init_string = ""
        super(OcpmFeedbackDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 11111, "trans_type":4, "o_bid":10000, "reach_adjust_coe": 0.8, "price_adjust_coe": 1.2}
        self.file_path = "./data/ocpm_feedback_dict.txt"


class DynamicAdqBlacklist(CommonDictFile):
    """dynamic adq blacklist"""
    def __init__(self):
        col_name_list =["idea_id", "csid"]
        self.file_init_string = ""
        super(DynamicAdqBlacklist, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":0, "csid":"111,222"}
        self.file_path = "./data/dynamic_adq_blacklist.txt"


class OvlIdKfieldWhiteList(CommonDictFile):
    """ovl id kfield white list"""
    def __init__(self):
        col_name_list =["key", "ovlid"]
        self.file_init_string = ""
        super(OvlIdKfieldWhiteList, self).__init__(col_name_list)
        self.data_dict_base = {"key":1, "ovlid":"123-1"}
        self.file_path = "./data/ovl_id_kfield_white_list.txt"


class FeedContentIdeaDict(CommonDictFile):
    """content idea material dict"""
    def __init__(self):
        col_name_list = ["unit_id", "materials"]
        self.file_init_string = ""
        super(FeedContentIdeaDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":20190110, "materials":[]}
        self.file_path = "./data/content_idea_material_dict.txt"


class FeedContentIdeaDictv2(CommonDictFile):
    """content idea upgrade, content idea material dict v2"""
    def __init__(self):
        col_name_list = ["unit_id", "materials"]
        self.file_init_string = ""
        super(FeedContentIdeaDictv2, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":20190110, "materials":[]}
        self.file_path = "./data/content_idea_material_dict_v2.txt"


class GbdtScvrqCoecDict(CommonDictFile):
    """coec statics for gbdt scvrq model"""
    def __init__(self):
        col_name_list = ["type", "id", "cmatch", "coec_pv", "coec_clk", "coec_trans"]
        self.file_init_string = ""
        super(GbdtScvrqCoecDict, self).__init__(col_name_list)
        self.data_dict_base = {"type":1, "id":123456, "cmatch":640, "coec_pv":1000, "coec_clk": 10, "coec_trans":1}
        self.file_path = "./data/gbdt_scvrq_coec_stat.txt"


class BdvidAppendDict(CommonDictFile):
    """BdvidAppendDict"""
    def __init__(self):
        col_name_list =["user_id"]
        self.file_init_string = ""
        super(BdvidAppendDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": "123456"}
        self.file_path = "./data/bdvid_append_dict.txt"


class ClickidRewriteDict(CommonDictFile):
    """ClickidRewriteDic"""
    def __init__(self):
        col_name_list =["user_id"]
        self.file_init_string = ""
        super(ClickidRewriteDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": "123456"}
        self.file_path = "./data/clickid_rewrite_dict.txt"


class BesMediaPackageDict(CommonDictFile):
    """bes media package dict"""
    def __init__(self):
        col_name_list = ["media_package_key", "tag_version"]
        self.file_init_string = ""
        super(BesMediaPackageDict, self).__init__(col_name_list)
        self.data_dict_base = {"media_package_key":"1", "tag_version":"1|2,3|4"}
        self.file_path = "./data/bes_media_package_dict.txt"


class PgCtrqCorrectRatioDict(CommonDictFile):
    """PgCtrqCorrectRatioDict"""
    def __init__(self):
        col_name_list = ["idea_id", "ctrq_correct_ratio"]
        self.file_init_string = ""
        super(PgCtrqCorrectRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":1, "ctrq_correct_ratio":1.0}
        self.file_path = "./data/pg_ctrq_correct_ratio_dict.txt"


class VideoClipDict(CommonDictFile):
    """VideoClipDict"""
    def __init__(self):
        col_name_list =["idea_id", "csid", "video_url", "duration"]
        self.file_init_string = ""
        super(VideoClipDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":11111, "csid":"111,111", \
                               "video_url":"www.video.mp4", "duration":10}
        self.file_path = "./data/video_clip_dict.txt"

class UnitRoiqFilterDict(CommonDictFile):
    """unit roiq filter dict"""
    def __init__(self):
        col_name_list = ["unit_id", "src_id", "match_type", "roiq_thr"]
        self.file_init_string = ""
        super(UnitRoiqFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":1000, "src_id":1092, "match_type":3, "roiq_thr":233}
        self.file_path = "./data/unit_roiq_filter_dict.txt"

class UserRoiqFilterDict(CommonDictFile):
    """unit roiq filter dict"""
    def __init__(self):
        col_name_list = ["user_id", "src_id", "roiq_thr"]
        self.file_init_string = ""
        super(UserRoiqFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":1000, "src_id":1092, "roiq_thr":2000}
        self.file_path = "./data/bes_cmatch_userid_roiq_thr_dict.txt"


class MulRoiqFilterDict(CommonDictFile):
    """Mul roiq filter dict"""
    """user_id * src_id filter dict"""
    def __init__(self):
        col_name_list = ["src_id", "app_sid", "tu", "flag", "id", "roiq_thr"]
        self.file_init_string = ""
        super(MulRoiqFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": 1092, "app_sid": "7mao",
                                "tu": "1.24.4.12", "flag": 1, "id": 1234, "roiq_thr": 2000}
        self.file_path = "./data/bes_mulid_roiq_thr_dict.txt"

class BesOcpcDeepBidTuCoefDict(CommonDictFile):
    """BesOcpcDeepBidTuCoefDict"""
    def __init__(self):
        col_name_list = ["dim", "unit_id", "tu", "reach_adjust_coe"]
        self.file_init_string = ""
        super(BesOcpcDeepBidTuCoefDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "unit_id":123456, "tu":"dedededed", "reach_adjust_coe":1.2}
        self.file_path = "./data/bes_ocpc_deep_bid_tu_coef_dict.txt"

class BesOcpcFeedbackUserLevelDict(CommonDictFile):
    """BesOcpcFeedbackUserLevelDict"""
    def __init__(self):
        col_name_list = ["cust_id", "src_id_level", "reach_adjust_coe", "price_adjust_coe"]
        self.file_init_string = ""
        super(BesOcpcFeedbackUserLevelDict, self).__init__(col_name_list)
        self.data_dict_base = {"cust_id":123123, "src_id_level":1, \
                "reach_adjust_coe":1.0, "price_adjust_coe":1.0}
        self.file_path = "./data/bes_ocpc_feedback_user_level_dict.txt"

class BesOcpcFeedbackWithAggDict(CommonDictFile):
    """BesOcpcFeedbackWithAggDict"""
    def __init__(self):
        col_name_list = ["feedback_agg_tag", "feedback_agg_id", "cmatch", "tu",\
                "reach_adjust_coe", "price_adjust_coe"]
        self.file_init_string = ""
        super(BesOcpcFeedbackWithAggDict, self).__init__(col_name_list)
        self.data_dict_base = {"feedback_agg_tag":1, "feedback_agg_id":12345, \
                "cmatch":700, "tu":"123455", "reach_adjust_coe":1.0, "price_adjust_coe":1.0}
        self.file_path = "./data/bes_ocpc_feedback_with_agg_dict.txt"

class BesOcpcDeepCoefWithAggDict(CommonDictFile):
    """BesOcpcDeepCoefWithAggDict"""
    def __init__(self):
        col_name_list = ["feedback_agg_tag", "feedback_agg_id", "cmatch", "tu",\
                "reach_adjust_coe", "price_adjust_coe"]
        self.file_init_string = ""
        super(BesOcpcDeepCoefWithAggDict, self).__init__(col_name_list)
        self.data_dict_base = {"feedback_agg_tag":1, "feedback_agg_id":12345, \
                "cmatch":700, "tu":"123455", "reach_adjust_coe":1.0, "price_adjust_coe":1.0}
        self.file_path = "./data/bes_ocpc_deepcoef_with_agg_dict.txt"

class BesUseridMaxbidDict(CommonDictFile):
    """BesUseridMaxbidDict"""
    def __init__(self):
        col_name_list = ["userid", "maxbid"]
        self.file_init_string = ""
        super(BesUseridMaxbidDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 123456, "maxbid": 20}
        self.file_path = "./data/bes_userid_maxbid_dict.txt"

class BesUserEntityMaxbidDict(CommonDictFile):
    """BesUserEntityMaxbidDict"""
    def __init__(self):
        col_name_list = ["dim", "adid", "maxbid"]
        self.file_init_string = ""
        super(BesUserEntityMaxbidDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim": 1, "adid": 123456, "maxbid": 20}
        self.file_path = "./data/bes_user_entity_maxbid_dict.txt"

class BesDeepRoiqPremDict(CommonDictFile):
    """BesDeepRoiqPremDict"""
    def __init__(self):
        col_name_list = ["key", "cmatch", "deep_trans_type", "ad_id", "tu", "prem_ratio", "prem_limit"]
        self.file_init_string = ""
        super(BesDeepRoiqPremDict, self).__init__(col_name_list)
        self.data_dict_base = {"key":3, "cmatch":713, "deep_trans_type":28, \
                "ad_id":123456, "tu":"vivovivovivo", \
                "prem_ratio": 0.3, "prem_limit": 1.4}
        self.file_path = "./data/bes_deeproiq_prem_dict.txt"

class BesDeepRoiqPremDoubleDict(CommonDictFile):
    """BesDeepRoiqPremDoubleDict"""
    def __init__(self):
        col_name_list = ["key", "cmatch", "deep_trans_type", "ad_id", "tu", \
                "prem_uper_ratio", "prem_uper_limit", "prem_down_ratio", "prem_down_limit"]
        self.file_init_string = ""
        super(BesDeepRoiqPremDoubleDict, self).__init__(col_name_list)
        self.data_dict_base = {"key":3, "cmatch":713, "deep_trans_type":28, \
                "ad_id":123456, "tu":"vivovivovivo", \
                "prem_uper_ratio": 0.3, "prem_uper_limit": 1.2, \
                "prem_down_ratio": 0.2, "prem_down_limit": 0.8}
        self.file_path = "./data/bes_deeproiq_prem_double_dict.txt"

class BesDeepRoiqPremDoubleDictNew(CommonDictFile):
    """BesDeepRoiqPremDoubleDictNew"""
    def __init__(self):
        col_name_list = ["key", "cmatch", "deep_trans_type", "ad_id", "tu", \
                "prem_uper_ratio", "prem_uper_limit", "prem_down_ratio", "prem_down_limit", "target_dcvr"]
        self.file_init_string = ""
        super(BesDeepRoiqPremDoubleDictNew, self).__init__(col_name_list)
        self.data_dict_base = {"key":3, "cmatch":713, "deep_trans_type":28, \
                "ad_id":123456, "tu":"vivovivovivo", \
                "prem_uper_ratio": 0.3, "prem_uper_limit": 1.2, \
                "prem_down_ratio": 0.2, "prem_down_limit": 0.8, "target_dcvr": 0.2}
        self.file_path = "./data/bes_deeproiq_prem_double_dict_new.txt"

class BesDeepTransTypeBidModeDict(CommonDictFile):
    """BesDeepTransTypeBidModeDict"""
    def __init__(self):
        col_name_list = ["deep_trans_type", "bid_mode"]
        self.file_init_string = ""
        super(BesDeepTransTypeBidModeDict, self).__init__(col_name_list)
        self.data_dict_base = {"deep_trans_type":28, "bid_mode":1}
        self.file_path = "./data/bes_deep_trans_type_bid_mode_dict.txt"

class BesUseridDeepTypeBidModeDict(CommonDictFile):
    """BesUseridDeepTypeBidModeDict"""
    def __init__(self):
        col_name_list = ["deep_trans_type", "user_id", "bid_mode"]
        self.file_init_string = ""
        super(BesUseridDeepTypeBidModeDict, self).__init__(col_name_list)
        self.data_dict_base = {"deep_trans_type":28, "user_id":123456, "bid_mode":1}
        self.file_path = "./data/bes_userid_deeptype_bid_mode_dict.txt"

class BesRemainPremDict(CommonDictFile):
    """BesRemainPremDict"""
    def __init__(self):
        col_name_list = ["userid", "cmatch", "tu", "remain_trans_type", "remain_stack", \
                "right_slope", "left_slope", "prem_max", "prem_min"]
        self.file_init_string = ""
        super(BesRemainPremDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid":123456, "cmatch":713, "tu":"1111111", \
                "remain_trans_type":27, "remain_stack":60000, \
                "right_slope":0.2, "left_slope":0.15, "prem_max": 1.3, "prem_min": 0.8}
        self.file_path = "./data/bes_remain_prem_dict.txt"

class DeepRoiqTuFilterDict(CommonDictFile):
    """DeepRoiqTuFilterDict"""
    def __init__(self):
        col_name_list = ["key", "cmatch", "deep_trans_type", "ad_id", "tu", "deeproiq_thr"]
        self.file_init_string = ""
        super(DeepRoiqTuFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"key":3, "cmatch":713, "deep_trans_type":28, \
                "ad_id":123456, "tu":"vivovivovivo", "deeproiq_thr":240000}
        self.file_path = "./data/deep_roiq_tu_filter_dict.txt"

class BesSkipDeepThrTuDict(CommonDictFile):
    """BesSkipDeepThrTuDict"""
    def __init__(self):
        col_name_list = ["cust_id", "tu"]
        self.file_init_string = ""
        super(BesSkipDeepThrTuDict, self).__init__(col_name_list)
        self.data_dict_base = {"cust_id":123123, "tu":"654321"}
        self.file_path = "./data/bes_skip_deepthr_tu_dict.txt"

class BesCpcRoiqUseridDict(CommonDictFile):
    """BesCpcRoiqUseridDict"""
    def __init__(self):
        col_name_list = ["userid", "trans_type"]
        self.file_init_string = ""
        super(BesCpcRoiqUseridDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid":123456, "trans_type":71}
        self.file_path = "./data/bes_cpc_roiq_user_dict.txt"

class AdidTuRoiqFilterDict(CommonDictFile):
    """adid_tu_roiq_filter_dict"""
    def __init__(self):
        col_name_list = ["dim", "adid", "tu", "roiq_thr"]
        self.file_init_string = ""
        super(AdidTuRoiqFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":3, "adid":123456, "tu":"2323232323", "roiq_thr":2000}
        self.file_path = "./data/adid_tu_roiq_filter_dict.txt"

class DeeproiqFilterDict(CommonDictFile):
    """deeproiq filter dict"""

    def __init__(self):
        col_name_list = ["key", "cmatch", "deep_trans_type", "ad_id", "deeproiq_thr"]
        self.file_init_string = ""
        super(DeeproiqFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"key":1, "cmatch":545, "deep_trans_type":26, "ad_id":345678, "deeproiq_thr":1000}
        self.file_path = "./data/deeproiq_filter_dict.txt"

class RemainDeeproiqFilterDict(CommonDictFile):
    """remain deeproiq filter dict"""

    def __init__(self):
        col_name_list = ["key", "cmatch", "deep_trans_type", "ad_id", "deeproiq_thr"]
        self.file_init_string = ""
        super(RemainDeeproiqFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"key":1, "cmatch":545, "deep_trans_type":26, "ad_id":345678, "deeproiq_thr":1000}
        self.file_path = "./data/remain_deeproiq_filter_dict.txt"

class OcpcDeepBidWeight(CommonDictFile):
    """ocpc deep bid weight"""
    def __init__(self):
        col_name_list = ["dim", "cmatch", "deep_trans_type", "ad_id", "weight_value"]
        self.file_init_string = ""
        super(OcpcDeepBidWeight, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "cmatch":545, "deep_trans_type":26, "ad_id":345678, "weight_value":0.5}
        self.file_path = "./data/ocpc_deep_bid_weight_dict.txt"

class BesOcpcDeepBidCoefDict(CommonDictFile):
    """BesOcpcDeepBidCoefDict"""
    def __init__(self):
        col_name_list = ["dim", "cmatch", "id", "pk_ratio", "thrd_max", "thrd_min"]
        self.file_init_string = ""
        super(BesOcpcDeepBidCoefDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "cmatch":713, "id":12345678, "pk_ratio":1.0, "thrd_max":1.0, "thrd_min":1.0}
        self.file_path = "./data/bes_ocpc_deep_bid_coef_dict.txt"

class BesZeroDeepQFilerSkipDict(CommonDictFile):
    """ BesZeroDeepQFilerSkipDict """
    def __init__(self):
        col_name_list = ["adv_dim", "adv_key"]
        self.file_init_string = ""
        super(BesZeroDeepQFilerSkipDict, self).__init__(col_name_list)
        self.data_dict_base = {"adv_dim":1, "adv_key":12345678}
        self.file_path = "./data/bes_zero_deepq_filter_skip_dict.txt"

class BesOcpcDeepBidWeightDict(CommonDictFile):
    """BesOcpcDeepBidWeightDict"""
    def __init__(self):
        col_name_list = ["dim", "cmatch", "deep_trans_type", "ad_id", "weight_value"]
        self.file_init_string = ""
        super(BesOcpcDeepBidWeightDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "cmatch":713, "deep_trans_type":26, "ad_id":12345678, "weight_value":0.5}
        self.file_path = "./data/bes_ocpc_deep_bid_weight_dict.txt"

class BesDeepRoiqFilterDict(CommonDictFile):
    """BesDeepRoiqFilterDict"""
    def __init__(self):
        col_name_list = ["key", "cmatch", "deep_trans_type", "ad_id", "deeproiq_thr"]
        self.file_init_string = ""
        super(BesDeepRoiqFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"key":1, "cmatch":545, "deep_trans_type":26, "ad_id":345678, "deeproiq_thr":1000}
        self.file_path = "./data/bes_deeproiq_filter_dict.txt"

class PurchaseAmountTransNumDict(CommonDictFile):
    """purchase amount trans num dict"""
    def __init__(self):
        col_name_list = ["dim", "ad_id", "post_sum_pay", "post_trans_num"]
        self.file_init_string = ""
        super(PurchaseAmountTransNumDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "ad_id":0, "post_sum_pay":0, "post_trans_num":0}
        self.file_path = "./data/purchase_amount_trans_num_dict.txt"

class AuthorAdIntegrateDict(CommonDictFile):
    "AuthorAdIntegrateDict"
    def __init__(self):
        col_name_list = ["nid", "ideaid", "min_bid", "source_media_type", "component_type"]
        self.file_init_string = ""
        super(AuthorAdIntegrateDict, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/author_ad_integrate_dict.txt"

class DeeproiqCoecDict(CommonDictFile):
    """deeproiq_coec_dict"""
    def __init__(self):
        col_name_list =["dim", "adinfo", "deep_trans_type", \
            "oneday_coec_info", "threeday_coec_info", "hour_coec_info"]
        self.file_init_string = ""
        super(DeeproiqCoecDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "adinfo":"1", "deep_trans_type":26, \
            "oneday_coec_info":"0_0_0", "threeday_coec_info":"0_0_0", "hour_coec_info":"0_0_0"}
        self.file_path = "./data/deeproiq_coec_dict.txt"

class OcpcReshowDict(CommonDictFile):
    """ocpc reshow"""
    def __init__(self):
        col_name_list = ["cuid", "user_ids"]
        self.file_init_string = ""
        super(OcpcReshowDict, self).__init__(col_name_list)
        self.data_dict_base = {"cuid":123, "user_ids": []}
        self.file_path = "./data/ocpc_reshow_dict.txt"

class UnitCtrqFilterDict(CommonDictFile):
    """unit ctrq filter dict"""
    def __init__(self):
        col_name_list = ["unit_id", "src_id", "match_type", "ctr_thr"]
        self.file_init_string = ""
        super(UnitCtrqFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":1000, "src_id":1092, "match_type":3, "ctr_thr":233}
        self.file_path = "./data/unit_ctrq_filter_dict.txt"

class ImageqCalibDict(CommonDictFile):
    """ImageqCalibDict"""
    def __init__(self):
        col_name_list =["calib_key", "calib_ratio"]
        self.file_init_string = ""
        super(ImageqCalibDict, self).__init__(col_name_list)
        self.data_dict_base = {"calib_key":"51#220,330#330,440#440,550#1201230911550200471", "calib_ratio": 1.1}
        self.file_path = "./data/imageq_calib_dict.txt"

class ProgImageqCalibDict(CommonDictFile):
    """ProgImageqCalibDict"""
    def __init__(self):
        col_name_list =["material_key", "cvr_ratio"]
        self.file_init_string = ""
        super(ProgImageqCalibDict, self).__init__(col_name_list)
        self.data_dict_base = {"material_key":"51#220,330#330,440#440,550#1201230911550200471", "cvr_ratio": 1.1}
        self.file_path = "./data/prog_imageq_calib_dict.txt"

class ArchitectureMasterDict(CommonDictFile):
    """ArchitectureMasterDict"""
    def __init__(self):
        col_name_list =["idea_id", "strategy", "source_sign", "recurls", "reccsids", "reccontent"]
        self.file_init_string = ""
        super(ArchitectureMasterDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":11111, "strategy":1, "source_sign":111,\
                "recurls":"www.img1.jpg|www.img2.jpg|www.img3.jpg", \
                "reccsids":"111,111|222,222|333,333", "reccontent":"11101"}
        self.file_path = "./data/architecture_master_dict.txt"

class ImageEnhancementDict(CommonDictFile):
    """ImageEnhancementDict"""
    def __init__(self):
        col_name_list =["idea_id", "csid", "materials"]
        self.file_init_string = ""
        super(ImageEnhancementDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":11111, "csid":"111,111", \
                "materials":[]}
        self.file_path = "./data/image_enhancement_dict.txt"

class HotTagDict(CommonDictFile):
    """HotTagDict"""
    def __init__(self):
        col_name_list =["idea_id", "tags"]
        self.file_init_string = ""
        super(HotTagDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":11111, "tags":[]}
        self.file_path = "./data/hot_tag_dict.txt"

class RecReasonDict(CommonDictFile):
    """RecReasonDict"""
    def __init__(self):
        col_name_list =["idea_id", "materials"]
        self.file_init_string = ""
        super(RecReasonDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":11111, "materials":[]}
        self.file_path = "./data/rec_reason_dict.txt"

class TiebaRecReasonDict(CommonDictFile):
    """TiebaRecReasonDict"""
    def __init__(self):
        col_name_list =["idea_id", "materials"]
        self.file_init_string = ""
        super(TiebaRecReasonDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":11111, "materials":[]}
        self.file_path = "./data/tieba_rec_reason_dict.txt"

class NovalRecReasonDict(CommonDictFile):
    """NovalRecReasonDict"""
    def __init__(self):
        col_name_list =["idea_id", "materials"]
        self.file_init_string = ""
        super(NovalRecReasonDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":11111, "materials":[]}
        self.file_path = "./data/noval_rec_reason_dict.txt"

class PawRecReasonDict(CommonDictFile):
    """PawRecReasonDict"""
    def __init__(self):
        col_name_list =["idea_id", "src_id", "materials"]
        self.file_init_string = ""
        super(PawRecReasonDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":11111, "src_id":1, "materials":[]}
        self.file_path = "./data/paw_rec_reason_dict.txt"

class RecReasonUserDict(CommonDictFile):
    """RecReasonUserDict"""
    def __init__(self):
        col_name_list =["user_id", "materials"]
        self.file_init_string = ""
        super(RecReasonUserDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":11111, "materials":[]}
        self.file_path = "./data/rec_reason_user_dict.txt"

class RecReasonLpUrlDict(CommonDictFile):
    """RecReasonLpUrlDict"""
    def __init__(self):
        col_name_list =["lp_url_sign", "materials"]
        self.file_init_string = ""
        super(RecReasonLpUrlDict, self).__init__(col_name_list)
        self.data_dict_base = {"llp_url_sign":1, "materials":[]}
        self.file_path = "./data/rec_reason_lp_url_dict.txt"

class RecReasonThompsonDataDict(CommonDictFile):
    """RecReasonThompsonDataDict"""
    def __init__(self):
        col_name_list = ["idea_id", "reasondata"]
        self.file_init_string = ""
        super(RecReasonThompsonDataDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":11111, "reasondata":[]}
        self.file_path = "./data/rec_reason_thompson_data_dict.txt"

class TuMappingMediaId(CommonDictFile):
    """TuMappingMediaId"""
    def __init__(self):
        col_name_list =["tu", "media_id"]
        self.file_init_string = ""
        super(TuMappingMediaId, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"001", "media_id": 101}
        self.file_path = "./data/tu_to_media_id_dict.txt"

class MediaIdMappingDict(CommonDictFile):
    """MediaIdMappingDict"""
    def __init__(self):
        col_name_list =["wosid", "userid", "cur_media_id", "tu", "media_id_list", "probability"]
        self.file_init_string = ""
        super(MediaIdMappingDict, self).__init__(col_name_list)
        self.data_dict_base = {"wosid":0, "userid": 1, "cur_media_id": 0, "tu": "*", \
                                                    "media_id_list": "1000", "probability": "1.0"}
        self.file_path = "./data/bes_adv_mediaid_dict.txt"

class StoreTagDict(CommonDictFile):
    """StoreTagDict"""
    def __init__(self):
        col_name_list =["device_brand", "onstoretag"]
        self.file_init_string = ""
        super(StoreTagDict, self).__init__(col_name_list)
        self.data_dict_base = {"device_brand":"VIVO", "onstoretag": 1}
        self.file_path = "./data/zhitou_device_store_tag_dict.txt"

class SdpaUnionFeatureInfoDict(CommonDictFile):
    """SdpaUnionFeatureInfoDict"""
    def __init__(self):
        col_name_list = ["product_id", "product_name", "product_category", "product_orig_tags",
                        "product_content_tags", "product_seller_tags", "product_price_hot_tags"]
        self.file_init_string = ""
        super(SdpaUnionFeatureInfoDict, self).__init__(col_name_list)
        self.data_dict_base = {"product_id": "0", "product_name": "-", "product_category": "-",
                               "product_orig_tags": "-", "product_content_tags": "-",
                               "product_seller_tags": "-", "product_price_hot_tags": "-"}
        self.file_path = "./data/sdpa_union_feature_info_dict.txt"

class AdvDcaInfoDict(CommonDictFile):
    """AdvDcaInfoDict"""
    def __init__(self):
        col_name_list = ["unitid", "product_id", "schemaid", "dca_userid", "catalogid",
                         "dca_brand", "name", "bizcategory", "sellername",
                         "actor", "director", "tags", "category",
                         "subcategory", "thirdcategory", "price", "ori_price", "discount"]
        self.file_init_string = ""
        super(AdvDcaInfoDict, self).__init__(col_name_list)
        self.data_dict_base = {"unitid": 1, "product_id": 1,
                               "schemaid": 1, "dca_userid": 1,
                               "catalogid": 1, "dca_brand": 1,
                               "name": "-", "bizcategory": "-", "sellername": "-",
                               "actor": "-", "director": "-", "tags": "-",
                               "category": "-", "subcategory": "-", "thirdcategory": "-",
                               "price": 0, "ori_price": 0, "discount": 0}
        self.file_path = "./data/adv_dca_info_dict.txt"


class EncourageVideoChargeControlDict(CommonDictFile):
    """EncourageVideoChargeControlDict"""
    def __init__(self):
        col_name_list = ["budget_id","user_id", "plan_id", "charge"]
        self.file_init_string = ""
        super(EncourageVideoChargeControlDict, self).__init__(col_name_list)
        self.data_dict_base = {"budget_id":"3001","user_id":"1", "plan_id":"0", "charge":"1000"}
        self.file_path = "./data/encourage_video_charge_control_dict.txt"


class BesUserAdjustBidDict(CommonDictFile):
    """BesUserAdjustBidDict"""
    def __init__(self):
        col_name_list = ["user_id", "ad_lib_src", "cmatch", "adv_bid_ratio"]
        self.file_init_string = ""
        super(BesUserAdjustBidDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":50, "ad_lib_src":4, "cmatch":700, "adv_bid_ratio":1.0}
        self.file_path = "./data/bes_user_adjust_bid_dict.txt"


class BesAdjustRatioSupportDict(CommonDictFile):
    """BesAdjustRatioSupportDict"""
    def __init__(self):
        col_name_list = ["cmatch", "key_1", "key_2", "ad_lib_src",
                         "ad_cpm_ratio", "adv_sort_ratio", "adv_price_ratio"]
        self.file_init_string = ""
        super(BesAdjustRatioSupportDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "key_1": 50, "key_2": "2",
                               "ad_cpm_ratio": 1.0, "adv_sort_ratio":1.0,
                               "adv_price_ratio":1.0}
        self.file_path = "./data/bes_adjust_ratio_support.txt"


class BesAdjustRatioSupportFastDict(CommonDictFile):
    """BesAdjustRatioSupportFastDict"""
    def __init__(self):
        col_name_list = ["cmatch", "key_1", "key_2", "ad_lib_src",
                "ad_cpm_ratio", "adv_sort_ratio", "adv_price_ratio"]
        self.file_init_string = ""
        super(BesAdjustRatioSupportFastDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "key_1": 50, "key_2": "2",
                "ad_cpm_ratio": 1.0, "adv_sort_ratio":1.0,
                "adv_price_ratio":1.0}
        self.file_path = "./data/bes_adjust_ratio_support_fast.txt"


class BesOcpcBidLimitFtypeDict(CommonDictFile):
    """BesOcpcBidLimitFtypeDict"""
    def __init__(self):
        col_name_list = ["user_id", "cmatch", "ftype", "max_bid"]
        self.file_init_string = ""
        super(BesOcpcBidLimitFtypeDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 123, "cmatch": 700, "ftype":65535, "max_bid": 100}
        self.file_path = "./data/bes_ocpc_bid_limit_ftype_dict.txt"


class BesOcpcBidLimitDict(CommonDictFile):
    """BesOcpcBidLimitDict"""
    def __init__(self):
        col_name_list = ["user_id", "cmatch", "max_bid"]
        self.file_init_string = ""
        super(BesOcpcBidLimitDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 123, "cmatch": 700, "max_bid": 100}
        self.file_path = "./data/bes_ocpc_bid_limit_dict.txt"


class BesOcpcBidRatioWithMiningTypeDict(CommonDictFile):
    """BesOcpcBidRatioWithMiningTypeDict("""
    def __init__(self):
        col_name_list = ["match_type", "mining_type", "key_1", "cmatch", "tu", "bid_ratio"]
        self.file_init_string = ""
        super(BesOcpcBidRatioWithMiningTypeDict, self).__init__(col_name_list)
        self.data_dict_base = {"match_type": 15, "mining_type": 58, "key_1": 0,
                               "cmatch": 671, "tu": "*",
                               "bid_ratio": 1.0}
        self.file_path = "./data/bes_bid_ratio_ann_miningtype.txt"

class BesAdcpmForAdx(CommonDictFile):
    """BesAdcpmForAdx"""
    def __init__(self):
        col_name_list = ["tu_ideaid", "eshow", "ratio", "std"]
        self.file_init_string = ""
        super(BesAdcpmForAdx, self).__init__(col_name_list)
        self.data_dict_base = {"tu_ideaid": "test_tu_2", "eshow": 1000, "ratio": 0.5, "std": 0.8}
        self.file_path = "./data/bes_adcpm_for_adx_dict.txt"

class FeedStoreRoiqWhiteList(CommonDictFile):
    """FeedStoreRoiqWhiteList"""
    def __init__(self):
        col_name_list = ["user_id"]
        self.file_init_string = ""
        super(FeedStoreRoiqWhiteList, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":50}
        self.file_path = "./data/feedstoreroiq_whitelist.txt"

class TuMappingMediaIdUpdate(CommonDictFile):
    """TuMappingMediaIdUpdate"""
    def __init__(self):
        col_name_list =["src_id", "tu", "media_id"]
        self.file_init_string = ""
        super(TuMappingMediaIdUpdate, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1288, "tu":"001", "media_id": []}
        self.file_path = "./data/tu_to_media_id_update_dict.txt"
class OcpcExploreWhitelist(CommonDictFile):
    """OcpcExploreWhitelist"""
    def __init__(self):
        col_name_list=["unit_id"]
        self.file_init_string=""
        super(OcpcExploreWhitelist, self).__init__(col_name_list)
        self.data_dict_base={"unit_id": 100}
        self.file_path="./data/ocpc_explore_whitelist.txt"

class SrcMingtouPlanDict(CommonDictFile):
    """SrcMingtouPlanDict"""
    def __init__(self):
        col_name_list=["src_id", "plan_id"]
        self.file_init_string = ""
        super(SrcMingtouPlanDict, self).__init__(col_name_list)
        self.file_path = "./data/vertical_video_mingtou_bid_ratio.txt"

class TransferStyle(CommonDictFile):
    """TransferStyle"""
    def __init__(self):
        col_name_list=["baidulite", "os_type", "sdk_version", "cmatch", "mt_id", "style"]
        self.file_init_string = ""
        super(TransferStyle, self).__init__(col_name_list)
        self.file_path = "./data/transfer_style.txt"

class QueryRelateDict(CommonDictFile):
    """after_reding_word_dict"""
    def __init__(self):
        col_name_list =["trade", "word"]
        self.file_init_string = ""
        super(QueryRelateDict, self).__init__(col_name_list)
        self.data_dict_base = {"trade":"123456", "word":[]}
        self.file_path = "./data/query_relate_dict.txt"

class AfterReadDisplayWindowDict(CommonDictFile):
    """after_read_display_window_dict"""
    def __init__(self):
        col_name_list =["idea_id"]
        self.file_init_string = ""
        super(AfterReadDisplayWindowDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":"123456"}
        self.file_path = "./data/after_read_display_window_dict.txt"


class ProgPic3NotSetElementidDict(CommonDictFile):
    """ProgPic3NotSetElementidDict"""
    def __init__(self):
        col_name_list =["element_id"]
        self.file_init_string = ""
        super(ProgPic3NotSetElementidDict, self).__init__(col_name_list)
        self.data_dict_base = {"element_id":"123456"}
        self.file_path = "./data/prog_pic3_not_set_elementid_dict.txt"

class FeedRoiqGameMode(CommonDictFile):
    """FeedRoiqGameMode"""
    def __init__(self):
        col_name_list=["unit_id", "q_mode"]
        self.file_init_string = ""
        super(FeedRoiqGameMode, self).__init__(col_name_list)
        self.file_path = "./data/feedroiq_game_mode.txt"

class CpcToOcpcDict(CommonDictFile):
    """CpcToOcpcDict"""
    def __init__(self):
        col_name_list = ["key", "trans_type", "ocpc_bid"]
        self.file_init_string = ""
        super(CpcToOcpcDict, self).__init__(col_name_list)
        self.file_path = "./data/cpc_to_ocpc_dict.txt"

class MtGroupSizeInfo(CommonDictFile):
    """MtSizeInfoGroupDict"""
    def __init__(self):
        col_name_list = ["mt_id", "pic_info"]
        self.file_init_string = ""
        super(MtGroupSizeInfo, self).__init__(col_name_list)
        self.data_dict_base = {"mt_id": 3177, "pic_info":[]}
        self.file_path = "./data/mt_group_size_info_dict.txt"

class MaxCtrqControlDict(CommonDictFile):
    """max ctrq control dict"""
    def __init__(self):
        col_name_list =["qtype", "unit_id", "q"]
        self.file_init_string = ""
        super(MaxCtrqControlDict, self).__init__(col_name_list)
        self.data_dict_base = {"qtype":"ctrq", "unit_id":1111, "q": 10000}
        self.file_path = "./data/max_ctrq_control.txt"

class BesMtCompRetreatEEFcDict(CommonDictFile):
    """BesMtCompRetreatEEFcDict"""
    def __init__(self):
        col_name_list = ["comp_level", "flow", "ee_ratio_limit"]
        self.file_init_string = ""
        super(BesMtCompRetreatEEFcDict, self).__init__(col_name_list)
        self.data_dict_base = {"comp_level": 3, "flow": "1234_tu", "ee_ratio_limit": 1.2}
        self.file_path = "./data/bes_mtcomp_retreat_eefc_dict.txt"

class UseridRrateDict(CommonDictFile):
    """UseridRrateDict"""
    def __init__(self):
        col_name_list = ["user_id", "rrate"]
        self.file_init_string = ""
        super(UseridRrateDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":1, "rrate":1}
        self.file_path = "./data/userid_rrate_dict.txt"

class TuTradeMapDict(CommonDictFile):
    """TuTradeMapDict"""
    def __init__(self):
        col_name_list = ["tu", "app_trade1", "app_trade2", "site_trade"]
        self.file_init_string = ""
        super(TuTradeMapDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"1", "app_trade1":10, "app_trade2":1001, "site_trade":3}
        self.file_path = "./data/tu_trade_map_dict.txt"

class FeedStoreIdDict(CommonDictFile):
    """FeedStoreIdDict"""
    def __init__(self):
        col_name_list = ["user_id", "store_id"]
        self.file_init_string = ""
        super(FeedStoreIdDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":1, "store_id":2}
        self.file_path = "./data/feed_store_id_dict.txt"

class V2hPlayerHeightClipRatioDict(CommonDictFile):
    """V2hPlayerHeightClipRatioDict"""
    def __init__(self):
        col_name_list = ["videoid", "player_height_clipping_ratio"]
        self.file_init_string = ""
        super(V2hPlayerHeightClipRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"videoid":123, "player_height_clipping_ratio":0.5}
        self.file_path = "./data/v2h_player_height_clip_ratio.txt"

class BesColdBootSupportDict(CommonDictFile):
    """BesColdBootSupportDict"""
    def __init__(self):
        col_name_list = ["tu", "trans_type", "def_roiq"]
        self.file_init_string = ""
        super(BesColdBootSupportDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"123", "trans_type":3, "def_roiq":3000}
        self.file_path = "./data/bes_cold_boot_support_dict.txt"

class BesDeviceFilterDict(CommonDictFile):
    """BesDeviceFilterDict"""
    def __init__(self):
        col_name_list = ["user_id", "bes_device_type", "is_valid"]
        self.file_init_string = ""
        super(BesDeviceFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":666666, "bes_device_type":"0", "is_valid":"0"}
        self.file_path = "./data/bes_device_filter_dict.txt"

class AppsidTuTitleTruncDict(CommonDictFile):
    """AppsidTuTitleTruncDict"""
    def __init__(self):
        col_name_list = ["app_sid", "tu", "trunc_bottom", "trunc_top"]
        self.file_init_string = ""
        super(AppsidTuTitleTruncDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid":"1288_appsid", "tu":"1288_tu", "trunc_bottom":6, "trunc_top":26}
        self.file_path = "./data/appsid_tu_title_trunc_dict.txt"
class BesTuImageTypeDict(CommonDictFile):
    """BesTuImageTypeDict"""
    def __init__(self):
        col_name_list = ["tu", "pic_width", "pic_height", "image_type_list"]
        self.file_init_string = ""
        super(BesTuImageTypeDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"test_tu", "pic_width":1280, "pic_height":640, "image_type_list":[]}
        self.file_path = "./data/bes_tu_image_type_dict.txt"

class BesTuBasedMinbidDict(CommonDictFile):
    """TuBasedMinbidDict"""
    def __init__(self):
        col_name_list = ["src_id", "app_sid", "tu", "trans_type", "tu_based_minbid"]
        self.file_init_string = ""
        super(BesTuBasedMinbidDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1301, "tu":"ffb03d14", "app_sid":"*", "trans_type":"*", "tu_based_minbid":20}
        self.file_path = "./data/bes_tu_based_minbid_dict.txt"

class BesLevelBasedMinbidDict(CommonDictFile):
    """LevelBasedMinbidDict"""
    def __init__(self):
        col_name_list = ["src_id", "bes_level", "level_based_minbid"]
        self.file_init_string = ""
        super(BesLevelBasedMinbidDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1558, "bes_level":"2", "level_based_minbid":20}
        self.file_path = "./data/bes_level_based_minbid_dict.txt"

class CorrectDeeproiqDictNN(CommonDictFile):
    """CorrectDeeproiqDictNN"""
    def __init__(self):
        col_name_list = ["cmatch", "deep_trans_type", "deeproiq", "correct_bias", "correct_grad"]
        self.file_init_string = ""
        super(CorrectDeeproiqDictNN, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":545, "deep_trans_type":26, "deeproiq":0,
                               "correct_bias":0, "correct_grad":1000000}
        self.file_path = "./data/correct_deeproiq_dict_nn.txt"

class CorrectDeeproiqDictLR(CommonDictFile):
    """CorrectDeeproiqDictLR"""
    def __init__(self):
        col_name_list = ["cmatch", "deep_trans_type", "deeproiq", "correct_bias", "correct_grad"]
        self.file_init_string = ""
        super(CorrectDeeproiqDictLR, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":545, "deep_trans_type":26, "deeproiq":0,
                               "correct_bias":0, "correct_grad":1000000}
        self.file_path = "./data/correct_deeproiq_dict_lr.txt"

class UserQratioAdjustDict(CommonDictFile):
    """UserQratioAdjustDict"""
    def __init__(self):
        col_name_list = ["id_type", "id_value", "user_ctrq_adjust_ratio", "user_ocpc_bid_adjust_ratio"]
        self.file_init_string = ""
        super(UserQratioAdjustDict, self).__init__(col_name_list)
        self.data_dict_base = {"id_type":2, "id_value":1, "user_ctrq_adjust_ratio":1.0,
                               "user_ocpc_bid_adjust_ratio":1.0}
        self.file_path = "./data/user_qratio_adjust_dict.txt"

class BidLayerCpmThrDict(CommonDictFile):
    """BidLayerCpmThrDict"""
    def __init__(self):
        col_name_list = ["tu", "bid_layer", "ad_cpm_thr"]
        self.file_init_string = ""
        super(BidLayerCpmThrDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"1288_test", "bid_layer": "100", "ad_cpm_thr":"80"}
        self.file_path = ""
        self.file_path = "./data/bid_layer_cpm_thr_dict.txt"

class PreconvqDict(CommonDictFile):
    """preconvq dict"""
    def __init__(self):
        col_name_list = ["dim", "preconvq_usage_type", "cmatch", "trans_type", "id", "value"]
        self.file_init_string = ""
        super(PreconvqDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "preconvq_usage_type":1, "cmatch":545, "trans_type":4, "id":123456,
                               "value":1000}
        self.file_path = "./data/preconvq_dict.txt"

class ReachqDict(CommonDictFile):
    """reachq dict"""
    def __init__(self):
        col_name_list = ["dim", "reachq_usage_type", "cmatch", "trans_type", "id", "value"]
        self.file_init_string = ""
        super(ReachqDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "reachq_usage_type":1, "cmatch":545, "trans_type":4, "id":123456,
                               "value":1000}
        self.file_path = "./data/reachq_dict.txt"

class FeedpayqDict(CommonDictFile):
    """feedpayq dict"""
    def __init__(self):
        col_name_list = ["dim", "feedpayq_usage_type", "id", "value"]
        self.file_init_string = ""
        super(FeedpayqDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "feedpayq_usage_type": 1, "id":123456, "value":1000}
        self.file_path = "./data/feedpayq_dict.txt"

class UserQratioAdjustRandomDict(CommonDictFile):
    """UserQratioAdjustRandomDict"""
    def __init__(self):
        col_name_list = ["id_type", "id_value", "user_ctrq_adjust_ratio", "user_ocpc_bid_adjust_ratio", "adjust_rate"]
        self.file_init_string = ""
        super(UserQratioAdjustRandomDict, self).__init__(col_name_list)
        self.data_dict_base = {"id_type":2, "id_value":1, "user_ctrq_adjust_ratio":1.0,
                               "user_ocpc_bid_adjust_ratio":1.0, "adjust_rate":0}
        self.file_path = "./data/user_qratio_adjust_random_dict.txt"

class OcpmCmatchFeedbackDict(CommonDictFile):
    """ocpm cmatch feedback dict"""
    def __init__(self):
        col_name_list = ["unit_id", "cmatch", "trans_type", "o_bid", "reach_adjust_coe", "price_adjust_coe"]
        self.file_init_string = ""
        super(OcpmCmatchFeedbackDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":123456, "cmatch":545, "trans_type":4, "o_bid":10000, \
                               "reach_adjust_coe":1.0, "price_adjust_coe":1.0}
        self.file_path = "./data/ocpm_cmatch_feedback_dict.txt"

class EntityidRrateDict(CommonDictFile):
    """EntityidRrateDict"""
    def __init__(self):
        col_name_list = ["entity_id", "rrate", "eneity_name"]
        self.file_init_string = ""
        super(EntityidRrateDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":1, "rrate":1, "eneity_name":"baidu_company"}
        self.file_path = "./data/entityid_rrate_dict.txt"

class GrayscaleOcpcFeedbackDict(CommonDictFile):
    "GrayscaleOcpcFeedbackDict"
    def __init__(self):
        col_name_list = ["unit_id", "src_id_level", "trans_type", "ocpc_bid", "reach_adjust_coe", "price_adjust_coe"]
        self.file_init_string = ""
        super(GrayscaleOcpcFeedbackDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 11111, "src_id_level":1, "trans_type":4, "ocpc_bid":10000,\
                "reach_adjust_coe": 0.8, "price_adjust_coe": 1.2}
        self.file_path = "./data/grayscale_ocpc_feedback_dict.txt"

class GrayscaleOcpcCmatchLevelDict(CommonDictFile):
    "GrayscaleOcpcCmatchLevelDict"
    def __init__(self):
        col_name_list = ["src_id", "level"]
        self.file_init_string = ""
        super(GrayscaleOcpcCmatchLevelDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": 1092, "src_id_level":1}
        self.file_path = "./data/grayscale_ocpc_cmatch_level_dict.txt"


class EncourageVideoOcpcBidAdjustNewDict(CommonDictFile):
    "EncourageVideoOcpcBidAdjustNewDict"
    def __init__(self):
        col_name_list = ["cmatch", "appsid", "tu", "ocpc_bid_ratio"]
        self.file_init_string = ""
        super(EncourageVideoOcpcBidAdjustNewDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 794, "appsid":"test_appsid", "tu":"test_tu", "ocpc_bid_ratio":1.2}
        self.file_path = "./data/encourage_video_ocpc_bid_adjust_new_dict.txt"

class BesOcpcBidRatioAdjustDict(CommonDictFile):
    "BesOcpcBidRatioAdjustDict"
    def __init__(self):
        col_name_list = ["cmatch", "appsid", "tu", "ocpc_bid_ratio"]
        self.file_init_string = ""
        super(BesOcpcBidRatioAdjustDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 672, "appsid":"test_appsid", "tu":"test_tu", "ocpc_bid_ratio":1.2}
        self.file_path = "./data/bes_ocpc_bid_ratio_adjust_dict.txt"

class AppsidUserTranstypeBidratioDict(CommonDictFile):
    "AppsidUserTranstypeBidratioDict"
    def __init__(self):
        col_name_list = ["cmatch", "appsid", "tu", "userid", "trans_type", "ocpc_bid_ratio"]
        self.file_init_string = ""
        super(AppsidUserTranstypeBidratioDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 794, "appsid":"test_appsid", "tu":"test_tu", "userid":11111,
                                "trans_type":4, "ocpc_bid_ratio":1.2}
        self.file_path = "./data/appsid_user_transtype_bidratio_dict.txt"

class BesDuxiaodianDpReplaceUserDict(CommonDictFile):
    """BesDuxiaodianDpReplaceUserDict"""
    def __init__(self):
        col_name_list = ["user_id"]
        self.file_init_string = ""
        super(BesDuxiaodianDpReplaceUserDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":11111}
        self.file_path = "data/bes_duxiaodian_dp_replace_user_dict.txt"

class SjhGoodinfoIdeaDict(CommonDictFile):
    """sjh goodinfo idea dict"""
    def __init__(self):
        col_name_list =["ideaid", "spu_id", "spu_price", "spu_product_name"]
        self.file_init_string = ""
        super(SjhGoodinfoIdeaDict, self).__init__(col_name_list)
        self.data_dict_base = {"ideaid":111, "spu_id":"1", "spu_price":"1", "spu_product_name":"1"}
        self.file_path = "./data/sjh_goodinfo_idea_dict.txt"

class PopViewBlackList(CommonDictFile):
    """PopViewBlackList"""
    def __init__(self):
        col_name_list = ["idea_id"]
        self.file_init_string = ""
        super(PopViewBlackList, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":1111}
        self.file_path = "./data/pop_view_blacklist_dict.txt"

class BesRoiqBrandFormatDict(CommonDictFile):
    """BesRoiqBrandFormatDict"""
    def __init__(self):
        col_name_list =["bes_brand", "bes_brand_format"]
        self.file_init_string = ""
        super(BesRoiqBrandFormatDict, self).__init__(col_name_list)
        self.data_dict_base = {"bes_brand":"asus-asus_z016da", "bes_brand_format":"huawei"}
        self.file_path = "./data/besroiq_brand_format_dict.txt"

class BesRemarketCpmThrDict(CommonDictFile):
    """BesRemarketCpmThrDict"""
    def __init__(self):
        col_name_list =["user_id", "cpm_ratio_thr"]
        self.file_init_string = ""
        super(BesRemarketCpmThrDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":123, "cpm_ratio_thr":0.5}
        self.file_path = "./data/bes_remarket_cpm_thr_dict.txt"

class DeepTradeIdDict(CommonDictFile):
    """deep_trade_id dict"""
    def __init__(self):
        col_name_list = ["deep_trans_type", "trade1", "value"]
        self.file_init_string = ""
        super(DeepTradeIdDict, self).__init__(col_name_list)
        self.data_dict_base = {"deep_trans_type":26, "trade1":10, "value":1}
        self.file_path = "./data/deep_trade_id_dict.txt"

class BesTuMtInfoDict(CommonDictFile):
    """BesTuMtInfoDict"""
    def __init__(self):
        col_name_list = ["src_id", "tu", "mt_size_info"]
        self.file_init_string = ""
        super(BesTuMtInfoDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":"", "tu":"", "mt_size_info":[]}
        self.file_path = "./data/bes_tu_mt_info_dict.txt"

class EleQuality(CommonDictFile):
    """EleQuality"""
    def __init__(self):
        col_name_list = ["adv_ele", "ele_quality_level"]
        self.file_init_string = ""
        super(EleQuality, self).__init__(col_name_list)
        self.data_dict_base = {"adv_ele":2, "ele_quality_level":1}
        self.file_path = "./data/ele_quality.txt"

class LowEleQuality(CommonDictFile):
    """LowEleQuality"""
    def __init__(self):
        col_name_list = ["adv_ele", "ele_quality_level"]
        self.file_init_string = ""
        super(LowEleQuality, self).__init__(col_name_list)
        self.data_dict_base = {"adv_ele":2, "ele_quality_level":1}
        self.file_path = "./data/low_ele_quality.txt"

class BesRtaUseridTagDict(CommonDictFile):
    """BesTuMtInfoDict"""
    def __init__(self):
        col_name_list = ["userid", "is_rta", "user_tag_list"]
        self.file_init_string = ""
        super(BesRtaUseridTagDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid":123, "is_rta":1, "user_tag_list":""}
        self.file_path = "./data/bes_rta_userid_tag_dict.txt"

class TransferVideoQratioAdjustDict(CommonDictFile):
    """TransferVideoQratioAdjustDict"""
    def __init__(self):
        col_name_list = ["idea_id", "src_id", "ctrq_adjust_ratio", "ocpc_bid_adjust_ratio"]
        self.file_init_string = ""
        super(TransferVideoQratioAdjustDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":1, "src_id":1, "ctrq_adjust_ratio":1.0, "ocpc_bid_adjust_ratio":1.0}
        self.file_path = "./data/transfer_video_qratio_adjust_dict.txt"

class VideoInsightAdjustDict(CommonDictFile):
    """VideoInsightAdjustDict"""
    def __init__(self):
        col_name_list = ["video_id", "src_id", "ctrq_adjust_ratio", "ocpc_bid_adjust_ratio"]
        self.file_init_string = ""
        super(VideoInsightAdjustDict, self).__init__(col_name_list)
        self.data_dict_base = {"video_id":"111", "src_id":1, "ctrq_adjust_ratio":1.0, "ocpc_bid_adjust_ratio":1.0}
        self.file_path = "./data/video_insight_adjust_dict.txt"

class PersonalizedCtrThrDict(CommonDictFile):
    """CommonDictFile"""
    def __init__(self):
        col_name_list = ["cuid_post_ctr_group", "session_refresh", "ctr_thr"]
        self.file_init_string = ""
        super(PersonalizedCtrThrDict, self).__init__(col_name_list)
        self.data_dict_base = {"cuid_post_ctr_group":0, "session_refresh":0, "ctr_thr":1000}
        self.file_path = "./data/personalized_ctr_thr_dict.txt"

class PcBesTransformMtWH(CommonDictFile):
    """PcBesTransformMtWHDict"""
    def __init__(self):
        col_name_list = ["src_id", "mt_id", "ratio", "image_type"]
        self.file_init_string = ""
        super(PcBesTransformMtWH, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1409, "mt_id":16570, "ratio":10, "image_type":201}
        self.file_path = "./data/pc_bes_transform_mt_w_h.txt"

class MultiFeaPersonalizedCtrThrDict(CommonDictFile):
    """CommonDictFile"""
    def __init__(self):
        col_name_list = ["cuid_post_ctr_group", "session_refresh", "age", "gender", "educational_level", "ctr_thr"]
        self.file_init_string = ""
        super(MultiFeaPersonalizedCtrThrDict, self).__init__(col_name_list)
        self.data_dict_base = {"cuid_post_ctr_group":0, "session_refresh":0, "age":0, "gender":0, "educational_level":0, "ctr_thr":1000}
        self.file_path = "./data/multi_fea_personalized_ctr_thr_dict.txt"

class EnableFirstFloorTradeWhitelist(CommonDictFile):
    """EnableFirstFloorTradeWhitelist"""
    def __init__(self):
        col_name_list =["trade2"]
        self.file_init_string = ""
        super(EnableFirstFloorTradeWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"trade2":"12345"}
        self.file_path = "./data/enable_first_floor_trade_whitelist.txt"
class AdvancedStyleThompsonDataDict(CommonDictFile):
    """AdvancedStyleThompsonDataDict"""
    def __init__(self):
        col_name_list = ["idea_id", "advanced_style_list"]
        self.file_init_string = ""
        super(AdvancedStyleThompsonDataDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":11111, "advanced_style_list":[]}
        self.file_path = "./data/advanced_style_thompson_data_dict.txt"
class RecommendTagDict(CommonDictFile):
    """RecommendTagDict"""
    def __init__(self):
        col_name_list = ["key", "tags"]
        self.file_init_string = ""
        super(RecommendTagDict, self).__init__(col_name_list)
        self.data_dict_base = {"key":11111, "tags":[]}
        self.file_path = "./data/recommend_tag_dict.txt"
class DownloadTemplateDict(CommonDictFile):
    """DownloadTemplateDict"""
    def __init__(self):
        col_name_list = ["idea_id", "floating_popularity_count", "floating_score"]
        self.file_init_string = ""
        super(DownloadTemplateDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id":444, "floating_popularity_count":"200w下载", "floating_score":4.5}
        self.file_path = "./data/download_template_dict.txt"
class NewRecommendTagDict(CommonDictFile):
    """NewRecommendTagDict"""
    def __init__(self):
        col_name_list = ["key", "materials"]
        self.file_init_string = ""
        super(NewRecommendTagDict, self).__init__(col_name_list)
        self.data_dict_base = {"key":11111, "materials":[]}
        self.file_path = "./data/new_recommend_tag_dict.txt"
class VideoButtonColorByFrame(CommonDictFile):
    """VideoButtonColorByFrame"""
    def __init__(self):
        col_name_list = ["key", "button_color_list"]
        self.file_init_string = ""
        super(VideoButtonColorByFrame, self).__init__(col_name_list)
        self.data_dict_base = {"key":11111, "button_color_list":[]}
        self.file_path = "/data/video_button_color_frame_dict.txt"
class VideoButtonColorByIcon(CommonDictFile):
    """VideoButtonColorByIcon"""
    def __init__(self):
        col_name_list = ["key", "button_color"]
        self.file_init_string = ""
        super(VideoButtonColorByIcon, self).__init__(col_name_list)
        self.data_dict_base = {"key":11111, "button_color": ""}
        self.file_path = "./data/video_button_color_icon_dict.txt"
class RetailersDict(CommonDictFile):
    """VideoButtonColorByIcon"""
    def __init__(self):
        col_name_list = ["key", "url"]
        self.file_init_string = ""
        super(RetailersDict, self).__init__(col_name_list)
        self.data_dict_base = {"key":11111, "url": "www"}
        self.file_path = "./data/retailers_dict.txt"

class HorizontalVideoBottomPicDict(CommonDictFile):
    """VideoButtonColorByIcon"""
    def __init__(self):
        col_name_list = ["key", "title", "subtitle", "pic_url"]
        self.file_init_string = ""
        super(HorizontalVideoBottomPicDict, self).__init__(col_name_list)
        self.data_dict_base = {"key": 11111, "title": "www", "subtitle": "aaa", "pic_url": "bbbb"}
        self.file_path = "./data/horizontal_video_bottom_pic_dict.txt"

class PersonalizedCtrThrExpCuidDict(CommonDictFile):
    """PersonalizedCtrThrExpCuidDict"""
    def __init__(self):
        col_name_list =["cuid", "ctr_thr"]
        self.file_init_string = ""
        super(PersonalizedCtrThrExpCuidDict, self).__init__(col_name_list)
        self.data_dict_base = {"cuid":"0", "ctr_thr":1000}
        self.file_path = "./data/personalized_ctr_thr_exp_cuid_dict.txt"

class PctrqPersonalizedCtrThrDict(CommonDictFile):
    """PctrqPersonalizedCtrThrDict"""
    def __init__(self):
        col_name_list = ["cuid_post_ctr_group", "session_refresh", "age",
                         "gender", "educational_level", "pctrq_bucket", "ctr_thr"]
        self.file_init_string = ""
        super(PctrqPersonalizedCtrThrDict, self).__init__(col_name_list)
        self.data_dict_base = {"cuid_post_ctr_group":0, "session_refresh":0, "age":0,
                               "gender":0, "educational_level":0, "pctrq_bucket":0, "ctr_thr":1000}
        self.file_path = "./data/pctrq_personalized_ctr_thr_dict.txt"

class EsParametersDict(CommonDictFile):
    """EsParametersDict"""
    def __init__(self):
        col_name_list = ["tag", "weights", "bias"]
        self.file_init_string = ""
        super(EsParametersDict, self).__init__(col_name_list)
        self.data_dict_base = {"tag":1, "weights":"0", "bias":0}
        self.file_path = "./data/es_parameters_dict.txt"

class BesThirdAdxPriceBidRatio(CommonDictFile):
    """BesThirdAdxPriceBidRatio"""
    def __init__(self):
        col_name_list = ["src_id", "app_sid", "tu", "userid", "ad_price_bid_ratio"]
        self.file_init_string = ""
        super(BesThirdAdxPriceBidRatio, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": 1301, "app_sid": "*", "tu": "*",
                               "userid": 0, "ad_price_bid_ratio":0.6}
        self.file_path = "./data/bes_third_adx_price_bid_ratio.txt"

class BesThirdAdxPriceBidRatioNew(CommonDictFile):
    """BesThirdAdxPriceBidRatioNew"""
    def __init__(self):
        col_name_list = ["bid_type", "src_id", "app_sid", "tu", "userid", "select_coe", "ad_price_bid_coe"]
        self.file_init_string = ""
        super(BesThirdAdxPriceBidRatioNew, self).__init__(col_name_list)
        self.data_dict_base = {"bid_type": 1, "src_id": 1301, "app_sid": "*", "tu": "*",
                               "userid": 0, "select_coe":1, "ad_price_bid_coe":0.6}
        self.file_path = "./data/bes_third_adx_price_bid_ratio_new.txt"

class PersonalizedCtrqTDict(CommonDictFile):
    """PersonalizedCtrqTDict"""
    def __init__(self):
        col_name_list = ["cuid_post_ctr_group", "session_refresh", "age", "gender",
                         "educational_level", "pctrq_bucket", "hour_bucket", "q_t_ratio"]
        self.file_init_string = ""
        super(PersonalizedCtrqTDict, self).__init__(col_name_list)
        self.data_dict_base = {"cuid_post_ctr_group":0, "session_refresh":0, "age":0, "gender":0,
                               "educational_level":0, "pctrq_bucket":0, "hour_bucket":0, "q_t_ratio":1.0}
        self.file_path = "./data/personalized_ctrq_t_dict.txt"

class CtrqTEsParametersDict(CommonDictFile):
    """CtrqTEsParametersDict"""
    def __init__(self):
        col_name_list = ["tag", "weights", "bias"]
        self.file_init_string = ""
        super(CtrqTEsParametersDict, self).__init__(col_name_list)
        self.data_dict_base = {"tag":1, "weights":"0", "bias":0}
        self.file_path = "./data/ctrq_t_es_parameters_dict.txt"

class CuidRefreshAdvControlDict(CommonDictFile):
    """ CuidRefreshAdvControlDict """
    def __init__(self):
        col_name_list = ["idea_id", "cmatch", "cpm"]
        self.file_init_string = ""
        super(CuidRefreshAdvControlDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id": 1111, "cmatch": 545, "cpm": 20.0}
        self.file_path = "./data/cuid_refresh_control_ad_filter.txt"

class BesColdbootQuitThrDict(CommonDictFile):
    """bes_coldboot_quit_thr_dict"""
    def __init__(self):
        col_name_list = ["user_id", "click_thr", "conv_thr", "cpm_thr"]
        self.file_init_string = ""
        super(BesColdbootQuitThrDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 3, "click_thr": 100, "conv_thr": 5, "cpm_thr": 200}
        self.file_path = "./data/bes_coldboot_quit_thr_dict.txt"

class BesColdbootQuitWhitelist(CommonDictFile):
    """bes_coldboot_quit_whitelist"""
    def __init__(self):
        col_name_list = ["unit_id"]
        self.file_init_string = ""
        super(BesColdbootQuitWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 1111111}
        self.file_path = "./data/bes_coldboot_quit_whitelist.txt"

class BesSupportTuBlacklist(CommonDictFile):
    """BesSupportTuBlacklist"""
    def __init__(self):
        col_name_list = ["tu"]
        self.file_init_string = ""
        super(BesSupportTuBlacklist, self).__init__(col_name_list)
        self.data_dict_base = {"tu": "111111"}
        self.file_path = "./data/bes_support_tu_blacklist.txt"

class BesFeedbackMaxCtrqDict(CommonDictFile):
    """bes_feedback_max_ctrq_dict"""
    def __init__(self):
        col_name_list = ["tu", "user_id", "ctrq"]
        self.file_init_string = ""
        super(BesFeedbackMaxCtrqDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu": "123456", "user_id": 0, "ctrq": 0.1}
        self.file_path = "./data/bes_feedback_max_ctrq_dict.txt"

class VideoColdbootSupportDict(CommonDictFile):
    """VideoColdbootSupportDict"""
    def __init__(self):
        col_name_list = ["ad_key", "support_ratio"]
        self.file_init_string = ""
        super(VideoColdbootSupportDict, self).__init__(col_name_list)
        self.data_dict_base = {"ad_key":11111111, "support_ratio":0.0}
        self.file_path = "./data/video_coldboot_support_dict.txt"

class VideoContentTagDict(CommonDictFile):
    """VideoContentTagDict"""
    def __init__(self):
        col_name_list = ["url_sign", "mmdict_subid_all", "format", "content_type"]
        self.file_init_string = ""
        super(VideoContentTagDict, self).__init__(col_name_list)
        self.data_dict_base = {"url_sign": "12345", "mmdict_subid_all": "666",
                                "format": "横竖屏", "content_type": "产品产品产品"}
        self.file_path = "./data/video_content_tag_dict.txt"

class CpcHourBidRatioDict(CommonDictFile):
    """CpcHourBidRatio dict"""
    def __init__(self):
        col_name_list = ["dim", "id", "hour", "value"]
        self.file_init_string = ""
        super(CpcHourBidRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":3, "id":123456, "hour": 0, "value":1.0}
        self.file_path = "./data/cpc_hour_bid_ratio_dict.txt"

class MultargetWeightPriceDict(CommonDictFile):
    """MultargetWeightPriceDict"""
    def __init__(self):
        col_name_list =["freq_idea_id", "candidate_idea_id", "multarget_score"]
        self.file_init_string = ""
        super(MultargetWeightPriceDict, self).__init__(col_name_list)
        self.data_dict_base = {"freq_idea_id": "12345", "candidate_idea_id": "12345", "multarget_score": 0}
        self.file_path = "./data/multarget_weight_price_dict.txt"
class BesColdbootTagDict(CommonDictFile):
    """ bes_coldboot_tag_dict """
    def __init__(self):
        col_name_list = ["user_id", "bes_coldboot_tag"]
        self.file_init_string = ""
        super(BesColdbootTagDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1111111, "bes_coldboot_tag": 99999}
        self.file_path = "./data/bes_coldboot_tag_dict.txt"

class EplayBlacklistDict(CommonDictFile):
    """EplayBlacklistDict"""
    def __init__(self):
        col_name_list = ["dim", "id"]
        self.file_init_string = ""
        super(EplayBlacklistDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":0, "id":0}
        self.file_path = "./data/eplay_blacklist_dict.txt"

class AutoBidCpcUnitForBudgetExpDict(CommonDictFile):
    """AutoBidCpcUnitForBudgetExpDict"""
    def __init__(self):
        col_name_list = ["unit_id", "lower_bound", "upper_bound", "max_charge", "deep_lower_bound", "deep_upper_bound"]
        self.file_init_string = ""
        super(AutoBidCpcUnitForBudgetExpDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":0, "lower_bound":0, "upper_bound":0, "max_charge":0, "deep_lower_bound":0, "deep_upper_bound":0}
        self.file_path = "./data/auto_bid_cpc_dict.txt"

class AutoBidOcpcUnitForBudgetExpDict(CommonDictFile):
    """AutoBidOcpcUnitForBudgetExpDict"""
    def __init__(self):
        col_name_list = ["unit_id", "lower_bound", "upper_bound", "max_charge", "deep_lower_bound", "deep_upper_bound"]
        self.file_init_string = ""
        super(AutoBidOcpcUnitForBudgetExpDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":0, "lower_bound":0, "upper_bound":0, "max_charge":0, "deep_lower_bound":0, "deep_upper_bound":0}
        self.file_path = "./data/auto_bid_ocpc_dict.txt"

class AutobidUnitCpalevelDict(CommonDictFile):
    """AutobidUnitCpalevelDict"""
    def __init__(self):
        col_name_list = ["unit_id", "cpa_level", "lower_bound_ratio", "upper_bound_ratio"]
        self.file_init_string = ""
        super(AutobidUnitCpalevelDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":0, "cpa_level":0, "lower_bound_ratio":1.0, "upper_bound_ratio":1.0}
        self.file_path = "./data/autobid_unit_cpalevel_dict.txt"

class AutobidGrayscaleUnitDict(CommonDictFile):
    """AutobidGrayscaleUnitDict"""
    def __init__(self):
        col_name_list = ["unit_id"]
        self.file_init_string = ""
        super(AutobidGrayscaleUnitDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":0}
        self.file_path = "./data/autobid_grayscale_unit_dict.txt"

class AutobidPersonalizedDict(CommonDictFile):
    """AutobidPersonalizedDict"""
    def __init__(self):
        col_name_list = ["unit_id", "match_type", "mining_type", "src_id", "autobid_ratio"]
        self.file_init_string = ""
        super(AutobidPersonalizedDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":0, "match_type":0, "mining_type":0,
                "src_id":0, "autobid_ratio":0}
        self.file_path = "./data/autobid_personalized_dict.txt"

class CalcBidGapDict(CommonDictFile):
    """CalcBidGapDict"""
    def __init__(self):
        col_name_list = ["ad_type", "adv_id", "cmatch", "gap"]
        self.file_init_string = ""
        super(CalcBidGapDict, self).__init__(col_name_list)
        self.data_dict_base = {"ad_type":0, "adv_id":0, "cmatch":0, "gap":1.0}
        self.file_path = "./data/calc_bid_gap_dict.txt"

class CalcBidFramQDict(CommonDictFile):
    """CalcBidFramQDict"""
    def __init__(self):
        col_name_list = ["adv_id", "cmatch", "q_value"]
        self.file_init_string = ""
        super(CalcBidFramQDict, self).__init__(col_name_list)
        self.data_dict_base = {"adv_id":0, "cmatch":0, "q_value":1.0}
        self.file_path = "./data/calc_bid_fram_q_dict.txt"


class ModelIdModelVersionDict(CommonDictFile):
    """ModelIdModelVersionDict"""

    def __init__(self):
        col_name_list = ["model_id", "model_version"]
        self.file_init_string = ""
        super(ModelIdModelVersionDict, self).__init__(col_name_list)
        self.data_dict_base = {"model_id":10, "model_version":"abcd"}
        self.file_path = "./data/modelid_modelversion_dict.txt"


class AutobidExploreDict(CommonDictFile):
    """AutobidExploreDict"""
    def __init__(self):
        col_name_list = ["unit_id", "shows", "charge"]
        self.file_init_string = ""
        super(AutobidExploreDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":0, "shows":0, "charge":0}
        self.file_path = "./data/autobid_explore_dict.txt"

class OcpxFeedbackDick(CommonDictFile):
    """OcpxFeedbackDick"""
    def __init__(self):
        col_name_list = ["dim", "id", "cmatch", "reach_adjust_coe"]
        self.file_init_string = ""
        super(OcpxFeedbackDick, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "id":0, "cmatch":0, "reach_adjust_coe":1.0}
        self.file_path = "./data/ocpx_feedback_dict.txt"

class ActiveUnitHandleObidDict(CommonDictFile):
    """ActiveUnitHandleObidDict"""
    def __init__(self):
        col_name_list = ["unit_id", "handle_obid", "obid_bins"]
        self.file_init_string = ""
        super(ActiveUnitHandleObidDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":0, "handle_obid":0, "obid_bins":0}
        self.file_path = "./data/active_unit_handle_obid_dict.txt"

class CmatchBidchargeSampleRatioDict(CommonDictFile):
    """CmatchBidchargeSampleRatioDict"""
    def __init__(self):
        col_name_list = ["src_id", "src_group", "src_sample_ratio"]
        self.file_init_string = ""
        super(CmatchBidchargeSampleRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":0, "src_group":0, "src_sample_ratio":0.1}
        self.file_path = "./data/cmatch_bidcharge_sample_ratio_dict.txt"

class AutobidRangeOcpcDict(CommonDictFile):
    """AutobidRangeOcpcDict"""
    def __init__(self):
        col_name_list = ["unit_id", "ocpc_bid", "ocpc_bid1", "max_charge", "deep_ocpc_bid", "deep_ocpc_bid1"]
        self.file_init_string = ""
        super(AutobidRangeOcpcDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":0, "ocpc_bid":0, "ocpc_bid1":0,
                "max_charge":0, "deep_ocpc_bid":0, "deep_ocpc_bid1":0}
        self.file_path = "./data/autobid_range_ocpc_dict.txt"

class AutobidExploreBackDict(CommonDictFile):
    """AutobidExploreBackDict"""
    def __init__(self):
        col_name_list = ["unit_id", "orig_auto_bid_upper_bound", "orig_auto_bid_deep_upper_bound"]
        self.file_init_string = ""
        super(AutobidExploreBackDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":0, "orig_auto_bid_upper_bound":0, "orig_auto_bid_deep_upper_bound":0}
        self.file_path = "./data/autobid_explore_back_dict.txt"


class TopviewTradeWhitelist(CommonDictFile):
    """TopviewTradeWhitelist"""
    def __init__(self):
        col_name_list =["trade"]
        self.file_init_string = ""
        super(TopviewTradeWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"trade":"12345"}
        self.file_path = "./data/topview_trade_whitelist.txt"

class ColdbootCpmSupportDict(CommonDictFile):
    """coldboot_cpm_support_dict"""
    def __init__(self):
        col_name_list = ["unit_id", "stage", "label", "cpm_delta"]
        self.file_init_string = ""
        super(ColdbootCpmSupportDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 3, "stage": 2, "label": 1, "cpm_delta": 1000000}
        self.file_path = "./data/coldboot_cpm_support_dict.txt"

class BesUnitSupportDict(CommonDictFile):
    """BesUnitSupportDict"""
    def __init__(self):
        col_name_list = ["unit_id", "unit_ids"]
        self.file_init_string = ""
        super(BesUnitSupportDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id": 3, "unit_ids": []}
        self.file_path = "./data/bes_unit_support_dict.txt"

class RefreshStateRankTrueviewTimeDict(CommonDictFile):
    """refresh_state_rank_trueview_dict"""
    def __init__(self):
        col_name_list =["refresh_state", "rank", "trueview_time"]
        self.file_init_string = ""
        super(RefreshStateRankTrueviewTimeDict, self).__init__(col_name_list)
        self.data_dict_base = {"refresh_state": 1, "rank": 1, "trueview_time": 1.0}
        self.file_path = "./data/refresh_state_rank_trueview_time_dict.txt"

class TopviewAdvWhitelist(CommonDictFile):
    """TopviewAdvWhitelist"""
    def __init__(self):
        col_name_list =["field_id", "field_type"]
        self.file_init_string = ""
        super(TopviewAdvWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"field_id":"123456", "field_type":"4"}
        self.file_path = "./data/topview_adv_whitelist.txt"


class RefreshStatePosRankTrueviewTimeDict(CommonDictFile):
    """refresh_state_pos_rank_trueview_dict"""
    def __init__(self):
        col_name_list =["refresh_state", "afd_floor", "rank", "trueview_time"]
        self.file_init_string = ""
        super(RefreshStatePosRankTrueviewTimeDict, self).__init__(col_name_list)
        self.data_dict_base = {"refresh_state": 1, "afd_floor": 1, "rank": 1, "trueview_time": 1.0}
        self.file_path = "./data/refresh_state_pos_rank_trueview_time_dict.txt"

class LiveroiqBidRatioDict(CommonDictFile):
    """liveroiq_bid_ratio_dict"""
    def __init__(self):
        col_name_list =["src_id", "trans_type", "avg_his_q",
                        "liveroiq_bid_ratio_max", "liveroiq_bid_ratio_min",
                        "liveroiq_right_slope", "liveroiq_left_slope"]
        self.file_init_string = ""
        super(LiveroiqBidRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": 1092, "ad_tid": 84, "avg_his_q": 100000,
                               "liveroiq_bid_ratio_max": 1.0, "liveroiq_bid_ratio_min": 1.0,
                               "liveroiq_right_slope": 1.0, "liveroiq_left_slope": 1.0}
        self.file_path = "./data/liveroiq_bid_ratio_dict.txt"

class AssistqHistoryAvgDict(CommonDictFile):
    """assistq_history_avg_q_dict"""
    def __init__(self):
        col_name_list =["ad_type", "ad_tid", "avg_his_q"]
        self.file_init_string = ""
        super(AssistqHistoryAvgDict, self).__init__(col_name_list)
        self.data_dict_base = {"ad_type": 1, "ad_tid": 1234, "avg_his_q": 12300}
        self.file_path = "./data/assistq_history_avg_dict.txt"

class BesRemarketUseridWhitelistDict(CommonDictFile):
    """ bes_remarket_userid_whitelist_dict """
    def __init__(self):
        col_name_list =["user_id"]
        self.file_init_string = ""
        super(BesRemarketUseridWhitelistDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 111111}
        self.file_path = "./data/bes_remarket_userid_whitelist_dict.txt"

class BesRemarketUseridMapDeeplinkUrlDict(CommonDictFile):
    """ bes_remarket_userid_map_deeplink_url_dict """
    def __init__(self):
        col_name_list =["user_id", "deeplink_url"]
        self.file_init_string = ""
        super(BesRemarketUseridMapDeeplinkUrlDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 111111, "deeplink_url":"url_test"}
        self.file_path = "./data/bes_remarket_userid_map_deeplink_url_dict.txt"

class BesRemarketUseridMapDiaoqiDeeplinkUrlDict(CommonDictFile):
    """ bes_remarket_userid_map_diaoqi_deeplink_url_dict """
    def __init__(self):
        col_name_list =["user_id", "deeplink_url"]
        self.file_init_string = ""
        super(BesRemarketUseridMapDiaoqiDeeplinkUrlDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 111111, "deeplink_url":"url_test"}
        self.file_path = "./data/bes_remarket_userid_map_diaoqi_deeplink_url_dict.txt"


class FeedpayqROIBidWeigthDict(CommonDictFile):
    """feedpayq dict"""
    def __init__(self):
        col_name_list = ["dim", "id", "value"]
        self.file_init_string = ""
        super(FeedpayqROIBidWeigthDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "id":123456, "value":1.0}
        self.file_path = "./data/feedpayq_roi_bid_weight_dict.txt"

class FeedpayqROIBidAntouDict(CommonDictFile):
    """feedpayq dict"""
    def __init__(self):
        col_name_list = ["dim", "id", "value"]
        self.file_init_string = ""
        super(FeedpayqROIBidAntouDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "id":123456, "value":1}
        self.file_path = "./data/feedpayq_roi_bid_antou_dict.txt"

class LTVQAppPkgDict(CommonDictFile):
    """LTVQ app_pkg dict"""
    def __init__(self):
        col_name_list = ["app_pkg", "ave_pay", "app_pkg_price_list"]
        self.file_init_string = ""
        super(LTVQAppPkgDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_pkg": "0", "ave_pay": 600.0, "app_pkg_price_list": "600,800"}
        self.file_path = "./data/ltvq_app_pkg_dict.txt"

class LTVQAntouDict(CommonDictFile):
    """ LTVQ antou dict"""
    def __init__(self):
        col_name_list = ["dim", "id", "value"]
        self.file_init_string = ""
        super(LTVQAntouDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "id":123456, "value":1}
        self.file_path = "./data/ltvq_antou_dict.txt"

class LTVQROIBidPaynumWeightDict(CommonDictFile):
    """ LTVQ paynum weight dict"""
    def __init__(self):
        col_name_list = ["paynum", "bid_weight", "adjust_ratio"]
        self.file_init_string = ""
        super(LTVQROIBidPaynumWeightDict, self).__init__(col_name_list)
        self.data_dict_base = {"paynum": 600, "bid_weight": 1.0, "adjust_ratio": 1.3}
        self.file_path = "./data/ltvq_roi_bid_paynum_weight_dict.txt"

class LTVQMultiClassDict(CommonDictFile):
    """ LTVQ_MULTI_CLASS dict"""
    def __init__(self):
        col_name_list = ["dim", "app_pkg", "id", "value"]
        self.file_init_string = ""
        super(LTVQMultiClassDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "app_pkg":123456, "id":123456, "value":1}
        self.file_path = "./data/ltvq_multi_class_dict.txt"

class LTVQMultiClassReachAdjustDict(CommonDictFile):
    """ LTVQ_MULTI_CLASS_REACH_ADJUST_DICT """
    def __init__(self):
        col_name_list = ["dim", "app_pkg", "id", "value"]
        self.file_init_string = ""
        super(LTVQMultiClassReachAdjustDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "app_pkg":123456, "id":123456, "value":1}
        self.file_path = "./data/ltvq_multi_class_reach_adjust_dict.txt"

class LTVQMultiClassHisAveBidRatioDict(CommonDictFile):
    """ LTVQ_MULTI_CLASS_HIS_AVE_BID_RATIO_DICT """
    def __init__(self):
        col_name_list = ["dim", "app_pkg", "id", "value"]
        self.file_init_string = ""
        super(LTVQMultiClassHisAveBidRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "app_pkg":123456, "id":123456, "value":1}
        self.file_path = "./data/ltvq_multi_class_his_ave_bid_ratio_dict.txt"

class ExamqRankDict(CommonDictFile):
    """examq rank dict"""
    def __init__(self):
        col_name_list = ["rank", "examq_th"]
        self.file_init_string = ""
        super(ExamqRankDict, self).__init__(col_name_list)
        self.data_dict_base = {"rank":2, "examq_th":1000}
        self.file_path = "./data/examq_rank_dict.txt"

class ExamqRankCpmFilterNumDict(CommonDictFile):
    """examq rank cpm filter dict"""
    def __init__(self):
        col_name_list = ["rank", "examq_th", "cpm_th", "filter_num_th"]
        self.file_init_string = ""
        super(ExamqRankCpmFilterNumDict, self).__init__(col_name_list)
        self.data_dict_base = {"rank":2, "examq_th":1000, "cpm_th": 1000000, "filter_num_th": 2}
        self.file_path = "./data/examq_rank_cpm_filter_num_dict.txt"

class FeedpayroiqRewriteDict(CommonDictFile):
    """feedpayroiq rewrite dict"""
    def __init__(self):
        col_name_list = ["unit_id", "is_black"]
        self.file_init_string = ""
        super(FeedpayroiqRewriteDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":1, "is_black":0}
        self.file_path = "./data/feedpayroiq_rewrite_dict.txt"

class BesFeedpayqBucketDict(CommonDictFile):
    """BesFeedpayqBucketDict"""
    def __init__(self):
        col_name_list = ["fixed_num", "his_val", "bucket"]
        self.file_init_string = ""
        super(BesFeedpayqBucketDict, self).__init__(col_name_list)
        self.data_dict_base = {"fixed_num": 1, "his_val": 25000, "bucket": []}
        self.file_path = "./data/bes_feedpayq_bucket_dict.txt"

class BesAssistqBucketDict(CommonDictFile):
    """BesAssistqBucketDict"""
    def __init__(self):
        col_name_list = ["dim", "key_id", "his_val", "bucket"]
        self.file_init_string = ""
        super(BesAssistqBucketDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim": 1, "key_id": 123, "his_val": 25000, "bucket": []}
        self.file_path = "./data/bes_assistq_bucket_dict.txt"

class AssistQDedupSubkeyDict(CommonDictFile):
    """AssistQDedupSubkeyDict"""
    def __init__(self):
        col_name_list = ["model_id", "dedup_subkey"]
        self.file_init_string = ""
        super(AssistQDedupSubkeyDict, self).__init__(col_name_list)
        self.data_dict_base = {"model_id": 1, "dedup_subkey": "subject"}
        self.file_path = "./data/assistq_dedup_subkey_dict.txt"

class AssistQParamsDict(CommonDictFile):
    """AssistQParamsDict"""
    def __init__(self):
        col_name_list = ["dim", "key_id", "assistq_type", "model_id", "industry_id",
            "strategy_type", "his_val",
            "bucket_item", "assistq_right_slope", "assistq_left_slope",
            "assistq_bid_ratio_max", "assistq_bid_ratio_min",
            "assistq_bid_ratio_ctrq_threshold", "assistq_bid_ratio_roiq_threshold",
            "assistq_bid_ratio_deeproiq_threshold",
            "assistq_bid_ratio_payq_threshold", "ctrq_w", "roiq_w", "deeproiq_w", "payq_w",
            "assistq_bagging_ctrq_threshold",
            "assistq_bagging_roiq_threshold", "assistq_bagging_deeproiq_threshold",
            "assistq_bagging_payq_threshold",
            "assistq_filter_threshold", "src_ids"]
        self.file_init_string = ""
        super(AssistQParamsDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim": 1, "key_id": 123, "his_val": 25000, "bucket": []}
        self.data_dict_base = {"dim": 1, "key_id": "123", "assistq_type": 0,
            "model_id": 123, "industry_id":22,
            "strategy_type": 7, "his_val": 200000, "bucket_item": [],
            "assistq_right_slope": 1, "assistq_left_slope": 1,
            "assistq_bid_ratio_max": 1, "assistq_bid_ratio_min": 1,
            "assistq_bid_ratio_ctrq_threshold": 1, "assistq_bid_ratio_roiq_threshold":1,
            "assistq_bid_ratio_deeproiq_threshold": 1, "assistq_bid_ratio_payq_threshold": 1,
            "ctrq_w": 1, "roiq_w": 1, "deeproiq_w": 1, "payq_w": 1,
            "assistq_bagging_ctrq_threshold": 1, "assistq_bagging_roiq_threshold": 1,
            "assistq_bagging_deeproiq_threshold": 1, "assistq_bagging_payq_threshold": 1,
            "assistq_filter_threshold": 1, "src_ids": 1}
        self.file_path = "./data/assistq_params_dict.txt"

class AntiQParamsDict(CommonDictFile):
    """AntiQParamsDict"""
    def __init__(self):
        col_name_list = ["dim", "key_id", "antiq_type", "model_id", "industry_id",
            "strategy_type", "src_ids"]
        self.file_init_string = ""
        super(AntiQParamsDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim": 1, "key_id": 123}
        self.data_dict_base = {"dim": 1, "key_id": "123", "antiq_type": 0,
            "model_id": 160, "industry_id":22,
            "strategy_type": 7, "src_ids": 1}
        self.file_path = "./data/antiq_params_dict.txt"

class VvQParamsDict(CommonDictFile):
    """VvQParamsDict"""
    def __init__(self):
        col_name_list = ["dim", "key_id", "vvq_type", "model_id", "industry_id",
            "strategy_type", "src_ids"]
        self.file_init_string = ""
        super(VvQParamsDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim": 1, "key_id": 123}
        self.data_dict_base = {"dim": 1, "key_id": "123", "vvq_type": 0,
            "model_id": 161, "industry_id":22,
            "strategy_type": 7, "src_ids": 1}
        self.file_path = "./data/vvq_params_dict.txt"

class VideofeedasqHistoryQValue(CommonDictFile):
    """VideofeedasqHistoryQValue"""
    def __init__(self):
        col_name_list = ["dim", "key_id", "history_q_val", "right_slope",
            "left_slope", "asq_w_max", "asq_w_min"]
        self.file_init_string = ""
        super(VideofeedasqHistoryQValue, self).__init__(col_name_list)
        self.data_dict_base = {"dim": 1, "key_id": 123, "history_q_val":0,
            "right_slope":0, "left_slope":0, "asq_w_max":0, "asq_w_min":0}
        self.file_path = "./data/videofeedasq_history_q_value.txt"

class BesBrandMapDict(CommonDictFile):
    """BesBrandMapDict"""
    def __init__(self):
        col_name_list = ["brand", "brand_id"]
        self.file_init_string = ""
        super(BesBrandMapDict, self).__init__(col_name_list)
        self.data_dict_base = {"brand": "brand123", "brand_id": "1"}
        self.file_path = "./data/bes_brand_map_dict.txt"

class TuUserEplayTimeDict(CommonDictFile):
    """TuUserEplayTimeDict"""
    def __init__(self):
        col_name_list = ["cmatch", "tu", "userid",
            "min_eplay_duration_threshold", "max_eplay_duration_threshold", "roiq_threshold"]
        self.file_init_string = ""
        super(TuUserEplayTimeDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": "672", "tu": "123", "userid": "123123",
            "min_eplay_duration_threshold": "2", "max_eplay_duration_threshold": "3", "roiq_threshold": "0"}
        self.file_path = "./data/tu_user_eplay_time_dict.txt"

class BesEplayBlackListDict(CommonDictFile):
    """BesEplayBlackListDict"""
    def __init__(self):
        col_name_list = ["dim", "id", "cmatch", "trans_type"]
        self.file_init_string = ""
        super(BesEplayBlackListDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim": "1", "id": "123123", "cmatch": "671", "trans_type": "18"}
        self.file_path = "./data/bes_eplay_black_list_dict.txt"

class BesEplayWhiteListDict(CommonDictFile):
    """BesEplayBlackListDict"""
    def __init__(self):
        col_name_list = ["dim", "id", "cmatch", "trans_type"]
        self.file_init_string = ""
        super(BesEplayWhiteListDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim": "1", "id": "123123", "cmatch": "671", "trans_type": "18"}
        self.file_path = "./data/bes_eplay_white_list_dict.txt"

class BesDelayDeepRoiqWhiteListDict(CommonDictFile):
    """BesDelayDeepRoiqWhiteListDict"""
    def __init__(self):
        col_name_list = ["dim", "id", "trans_type", "deep_trans_type"]
        self.file_init_string = ""
        super(BesDelayDeepRoiqWhiteListDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim": "1", "id": "123123", "trans_type": "71", "deep_trans_type": "18"}
        self.file_path = "./data/bes_delay_deeproiq_whitelist_dict.txt"


class BesTradeTuBidRatio(CommonDictFile):
    """BesTradeTuBidRatio"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "unitid", "bid_adjust_coe"]
        self.file_init_string = ""
        super(BesTradeTuBidRatio, self).__init__(col_name_list)
        self.data_dict_base = {
            "cmatch": "672",
            "app_sid": "aaa",
            "tu": "bbb",
            "unitid": "123",
            "bid_adjust_coe": "2"
        }
        self.file_path = "./data/bes_trade_tu_bid_ratio.txt"

class BesAppTuWhiteList(CommonDictFile):
    """BesAppTuWhiteList"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "unitid"]
        self.file_init_string = ""
        super(BesAppTuWhiteList, self).__init__(col_name_list)
        self.data_dict_base = {
            "cmatch": "672",
            "app_sid": "aaa",
            "tu": "bbb",
            "unitid": "123"
        }
        self.file_path = "./data/bes_app_tu_white_list.txt"

class BesAppsidTranstypeFilter(CommonDictFile):
    """BesAppsidTranstypeFilter"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "trans_type"]
        self.file_init_string = ""
        super(BesAppsidTranstypeFilter, self).__init__(col_name_list)
        self.data_dict_base = {
            "cmatch": "670",
            "app_sid": "aaa",
            "trans_type": "3"
        }
        self.file_path = "./data/bes_appsid_transtype_filter_dict.txt"

class BesTuMingtouProtectFilter(CommonDictFile):
    """BesTuMingtouProtectFilter"""
    def __init__(self):
        col_name_list = ["tu", "under_cpm_limit", "delta_cpm_bound"]
        self.file_init_string = ""
        super(BesTuMingtouProtectFilter, self).__init__(col_name_list)
        self.data_dict_base = {
            "tu": "aaa",
            "under_cpm_limit": 2000.00,
            "delta_cpm_bound": 1000.00
        }
        self.file_path = "./data/bes_tu_mingtou_protect_filter_dict.txt"

class BesTradeUserWhiteList(CommonDictFile):
    """BesTradeUserWhiteList"""
    def __init__(self):
        col_name_list = ["unitid"]
        self.file_init_string = ""
        super(BesTradeUserWhiteList, self).__init__(col_name_list)
        self.data_dict_base = {
            "unitid": "123"
        }
        self.file_path = "./data/bes_trade_user_white_list.txt"

class AssistqSrcidAdEcpcParamDict(CommonDictFile):
    """AssistqSrcidAdEcpcParamDict"""
    def __init__(self):
        col_name_list = ["src_id", "ad_type", "ad_tid", "assistq_bid_ratio_max", "assistq_bid_ratio_min",
            "assistq_right_slope", "assistq_left_slope"]
        self.file_init_string = ""
        super(AssistqSrcidAdEcpcParamDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": "1092", "ad_type": "2", "ad_tid": "12312", "assistq_bid_ratio_max": "1.0",
            "assistq_bid_ratio_min": "1.0", "assistq_right_slope": "1.0", "assistq_left_slope": "1.0"}
        self.file_path = "./data/assistq_srcid_ad_ecpc_param_dict.txt"

class CtrqEcpcBidRatioDict(CommonDictFile):
    """CtrqEcpcBidRatioDict"""
    def __init__(self):
        col_name_list = ["trans_type", "src_id", "id_type", "id", "history_avg_ctrq", "ratio_min", "ratio_max"]
        self.file_init_string = ""
        super(CtrqEcpcBidRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"trans_type": "42", "src_id": "1092", "id_type": "2",
            "id": "22222", "history_avg_ctrq": "3000", "ratio_min": "1.0", "ratio_max": "1.5"}
        self.file_path = "./data/ctrq_ecpc_bid_ratio_dict.txt"

class GradingAssistDict(CommonDictFile):
    """InsuranceCustomerDict"""
    def __init__(self):
        col_name_list = ["src_id", "adv_type", "adv_id", "expected_grade",
                            "min_assist_ratio", "max_assist_ratio", "grade_num", "grade_weights"]
        self.file_init_string = ""
        super(GradingAssistDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": "1092", "adv_type": "2", "adv_id": "22222",
                                "expected_grade": "750000", "min_assist_ratio": "1.0",
                                "max_assist_ratio": "1.4", "grade_num": "3", "grade_weights": "[\t0.6\t0.8\t1.0\t]"}
        self.file_path = "./data/grading_assist_dict.txt"

class CrowdPackageParallelDict(CommonDictFile):
    """CrowdPackageParallelDict"""
    def __init__(self):
        col_name_list = ["adv_type", "adv_id", "crowd_list", "action"]
        self.file_init_string = ""
        super(CrowdPackageParallelDict, self).__init__(col_name_list)
        self.data_dict_base = {"adv_type": 2, "adv_id": 22222,
                                "crowd_list": "1131312,15123124,14214141", "action": 1}
        self.file_path = "./data/crowd_package_parallel_dict.txt"

class BesNaurlUserid(CommonDictFile):
    """"BesNaurlUserid"""
    def __init__(self):
        col_name_list = ["user_id"]
        self.file_init_string = ""
        super(BesNaurlUserid, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": "1"}
        self.file_path = "./data/bes_na_url_userid.txt"

class XiaomiDeeplinkUseridDict(CommonDictFile):
    """"XiaomiDeeplinkUseridDict"""
    def __init__(self):
        col_name_list = ["user_id"]
        self.file_init_string = ""
        super(XiaomiDeeplinkUseridDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": "1"}
        self.file_path = "./data/xiaomi_deeplink_userid_dict.txt"

class BesUseridMInbidDict(CommonDictFile):
    """BesUseridMInbidDict"""
    def __init__(self):
        col_name_list = ["user_id", "cmatch", "minbid"]
        self.file_init_string = ""
        super(BesUseridMInbidDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": "11111", "cmatch": "700", "minbid": "10"}
        self.file_path = "./data/bes_userid_minbid_dict.txt"

class BesRtaBidUseridDict(CommonDictFile):
    """BesRtaBidUseridDict"""
    def __init__(self):
        col_name_list = ["user_id", "bid_type"]
        self.file_init_string = ""
        super(BesRtaBidUseridDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": "11111", "bid_type": "1"}
        self.file_path = "./data/bes_rta_bid_userid_dict.txt"

class UrlWildcardBundleIdWhiteDict(CommonDictFile):
    """UrlWildcardBundleIdWhiteDict"""
    def __init__(self):
        col_name_list = ["customer_id"]
        self.file_init_string = ""
        super(UrlWildcardBundleIdWhiteDict, self).__init__(col_name_list)
        self.data_dict_base = {"customer_id": "11111"}
        self.file_path = "./data/url_wildcard_bundle_id_white_dict.txt"

class BesRtaAntouAppsidWhiteDict(CommonDictFile):
    """BesRtaAntouAppsidWhiteDict"""
    def __init__(self):
        col_name_list = ["app_sid"]
        self.file_init_string = ""
        super(BesRtaAntouAppsidWhiteDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid": "11111"}
        self.file_path = "./data/bes_rta_antou_appsid_white_dict.txt"

class BesRtaAntouTokenWhiteDict(CommonDictFile):
    """BesRtaAntouTokenWhiteDict"""
    def __init__(self):
        col_name_list = ["token"]
        self.file_init_string = ""
        super(BesRtaAntouTokenWhiteDict, self).__init__(col_name_list)
        self.data_dict_base = {"token": "11111"}
        self.file_path = "./data/bes_rta_antou_token_white_dict.txt"

class BesIosNullDeviceTokenWhiteDict(CommonDictFile):
    """BesIosNullDeviceTokenWhiteDict"""
    def __init__(self):
        col_name_list = ["token"]
        self.file_init_string = ""
        super(BesIosNullDeviceTokenWhiteDict, self).__init__(col_name_list)
        self.data_dict_base = {"token": "11111"}
        self.file_path = "./data/bes_ios_null_device_token_white_dict.txt"

class BesRtaAntouUseridWhiteDict(CommonDictFile):
    """BesRtaAntouUseridWhiteDict"""
    def __init__(self):
        col_name_list = ["user_id"]
        self.file_init_string = ""
        super(BesRtaAntouUseridWhiteDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": "11111"}
        self.file_path = "./data/bes_rta_antou_userid_white_dict.txt"

class BesRtaAntouWildcardsBlackDict(CommonDictFile):
    """BesRtaAntouWildcardsBlackDict"""
    def __init__(self):
        col_name_list = ["wildcard"]
        self.file_init_string = ""
        super(BesRtaAntouWildcardsBlackDict, self).__init__(col_name_list)
        self.data_dict_base = {"wildcard": "11111"}
        self.file_path = "./data/bes_rta_antou_wildcards_black_dict.txt"

class BundleIdAppsidBlackDict(CommonDictFile):
    """BundleIdAppsidBlackDict"""
    def __init__(self):
        col_name_list = ["app_sid"]
        self.file_init_string = ""
        super(BundleIdAppsidBlackDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid": "b9de3992"}
        self.file_path = "./data/bundle_id_appsid_black_dict.txt"

class CacheComplementAdvsDict(CommonDictFile):
    """CacheComplementAdvsDict"""
    def __init__(self):
        col_name_list = ["tu", "customer_id", "app_bits", "complement_limit", "ads_info"]
        self.file_init_string = ""
        super(CacheComplementAdvsDict, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/cache_complement_advs_dict.txt"

class BesUseridAppbitDict(CommonDictFile):
    """BesUseridAppbitDict"""
    def __init__(self):
        col_name_list = ["user_id", "app_bit"]
        self.file_init_string = ""
        super(BesUseridAppbitDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": "12345678", "app_bit": "1"}
        self.file_path = "./data/bes_userid_appbit_dict.txt"

class BesUseridInstallBidRatioDict(CommonDictFile):
    """BesUseridInstallBidRatioDict"""
    def __init__(self):
        col_name_list = ["user_id", "cmatch", "install", "bid_ratio"]
        self.file_init_string = ""
        super(BesUseridInstallBidRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": "12345678", "cmatch": "700", "install": "1", "bid_ratio": "1.0"}
        self.file_path = "./data/bes_userid_install_bid_ratio_dict.txt"

class AssistqSrcidAdHistoryAvgDict(CommonDictFile):
    """AssistqSrcidAdHistoryAvgDict"""
    def __init__(self):
        col_name_list = ["src_id", "ad_type", "ad_tid", "avg_his_q"]
        self.file_init_string = ""
        super(AssistqSrcidAdHistoryAvgDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": "1092", "ad_type": "2", "ad_tid": "12312", "avg_his_q": "30000"}
        self.file_path = "./data/assistq_srcid_ad_history_avg_dict.txt"

class LtvqHistoryAvgDict(CommonDictFile):
    """ltvq_history_avg_dict"""
    def __init__(self):
        col_name_list =["ad_type", "ad_tid", "avg_his_q"]
        self.file_init_string = ""
        super(LtvqHistoryAvgDict, self).__init__(col_name_list)
        self.data_dict_base = {"ad_type": 1, "ad_tid": 1234, "avg_his_q": 12300}
        self.file_path = "./data/ltvq_history_avg_dict.txt"

class LtvqSrcidAdEcpcParamDict(CommonDictFile):
    """LtvqSrcidAdEcpcParamDict"""
    def __init__(self):
        col_name_list = ["src_id", "ad_type", "ad_tid", "ltvq_bid_ratio_max", "ltvq_bid_ratio_min",
            "ltvq_right_slope", "ltvq_left_slope"]
        self.file_init_string = ""
        super(LtvqSrcidAdEcpcParamDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": "1092", "ad_type": "2", "ad_tid": "12312", "ltvq_bid_ratio_max": "1.0",
            "ltvq_bid_ratio_min": "1.0", "ltvq_right_slope": "1.0", "ltvq_left_slope": "1.0"}
        self.file_path = "./data/ltvq_srcid_ad_ecpc_param_dict.txt"

class LtvqSrcidAdHistoryAvgDict(CommonDictFile):
    """LtvqSrcidAdHistoryAvgDict"""
    def __init__(self):
        col_name_list = ["src_id", "ad_type", "ad_tid", "avg_his_q"]
        self.file_init_string = ""
        super(LtvqSrcidAdHistoryAvgDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": "1092", "ad_type": "2", "ad_tid": "12312", "avg_his_q": "30000"}
        self.file_path = "./data/ltvq_srcid_ad_history_avg_dict.txt"

class AssistqOvlexpidAdtypeRuleidDict(CommonDictFile):
    """AssistqOvlexpidAdtypeRuleidDict"""
    def __init__(self):
        col_name_list = ["ovlexp_id", "ad_type", "ad_tid", "rule_id"]
        self.file_init_string = ""
        super(AssistqOvlexpidAdtypeRuleidDict, self).__init__(col_name_list)
        self.data_dict_base = {"ovlexp_id": "1092-1", "ad_type": "2", "ad_tid": "12312", "rule_id": "1092c2-1"}
        self.file_path = "./data/assistq_ovlexpid_adtype_ruleid_dict.txt"

class AssistqCrowdBidRuleDict(CommonDictFile):
    """AssistqCrowdBidRuleDict"""
    def __init__(self):
        col_name_list = ["ad_type", "ad_tid", "new_bid_upper", "new_bid_lower", "new_deep_bid_upper",
            "new_deep_bid_lower", "bid_rule_items"]
        self.file_init_string = ""
        super(AssistqCrowdBidRuleDict, self).__init__(col_name_list)
        self.data_dict_base = {"ad_type": 2, "ad_tid": 34880277, "new_bid_upper": 222,
            "new_bid_lower": 111, "new_deep_bid_upper": 2222, "new_deep_bid_lower": 1111,
            "bid_rule_items": "[]"}
        self.file_path = "./data/assistq_crowd_bid_rule_dict.txt"


class AssistQPartitionDict(CommonDictFile):
    """AssistQPartitionDict"""
    def __init__(self):
        col_name_list =["assistq_type", "model_id", "partition", "is_used"]
        self.file_init_string = ""
        super(AssistQPartitionDict, self).__init__(col_name_list)
        self.data_dict_base = {"assistq_type": "0", "model_id": "0", "partition": "0", "is_used": 0}
        self.file_path = "./data/assistq_partition_dict.txt"

class BesTuChangeTitleDict(CommonDictFile):
    """BesTuChangeTitleDict"""
    def __init__(self):
        col_name_list =["idea_id", "title_flag", "title2"]
        self.file_init_string = ""
        super(BesTuChangeTitleDict, self).__init__(col_name_list)
        self.data_dict_base = {"idea_id": "5201567993", "title_flag": "3", "title2": "ad"}
        self.file_path = "./data/bes_tu_change_title_dict.txt"

class BesUseridApkNameDict(CommonDictFile):
    """BesUseridApkNameDict"""
    def __init__(self):
        col_name_list =["app_sid", "user_id", "apk_name"]
        self.file_init_string = ""
        super(BesUseridApkNameDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid": "0", "user_id": "0", "apk_name": "0"}
        self.file_path = "./data/bes_userid_apk_name_dict.txt"

class ToponDocidJumpUrlDict(CommonDictFile):
    """ToponDocidJumpUrlDict"""
    def __init__(self):
        col_name_list =["doc_id", "jump_url"]
        self.file_init_string = ""
        super(ToponDocidJumpUrlDict, self).__init__(col_name_list)
        self.data_dict_base = {"doc_id": "0", "jump_url": "0"}
        self.file_path = "./data/topon_docid_jump_url_dict.txt"

class BesTuAspectRatioDict(CommonDictFile):
    """BesTuAspectRatioDict"""
    def __init__(self):
        col_name_list = ["src_id", "tu", "size_id_info"]
        self.file_init_string = ""
        super(BesTuAspectRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": "1293", "tu": "*", "size_id_info": "[\t4\t56\t1\t]"}
        self.file_path = "./data/bes_tu_aspect_ratio_dict.txt"

class BesCacheDiversityCmatchTuDict(CommonDictFile):
    """BesCacheDiversityCmatchTuDict"""
    def __init__(self):
        col_name_list = ["src_id", "tu", "delta_cpm"]
        self.file_init_string = ""
        super(BesCacheDiversityCmatchTuDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id": "1288", "tu": "1288_tu", "delta_cpm": "100000"}
        self.file_path = "./data/bes_cache_diversity_cmatch_tu_dict.txt"

class BesOpenScreenAdaptUserDict(CommonDictFile):
    """BesOpenScreenAdaptUserDict"""
    def __init__(self):
        col_name_list = ["userid", "mt_id"]
        self.file_init_string = ""
        super(BesOpenScreenAdaptUserDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": "111111", "mt_id": "16540"}
        self.file_path = "./data/bes_open_screen_adapt_user_dict.txt"

class TargetUrlReplaceLiveRoomDict(CommonDictFile):
    """TargetUrlReplaceLiveRoomDict"""
    def __init__(self):
        col_name_list = ["liveroom_id", "liveroom_id_replace"]
        self.file_init_string = ""
        super(TargetUrlReplaceLiveRoomDict, self).__init__(col_name_list)
        self.data_dict_base = {"liveroom_id": "12345", "liveroom_id_replace": "678910"}
        self.file_path = "./data/target_url_replace_liveroom_dict.txt"

class FeedbesroihqColdboostUseridDict(CommonDictFile):
    """FeedbesroihqColdboostDict"""
    def __init__(self):
        col_name_list = ["userid"]
        self.file_init_string = ""
        super(FeedbesroihqColdboostUseridDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid":0}
        self.file_path = "./data/feedbesroihq_coldboost_userid_dict.txt"

class FeedbesroihqColdboostDict(CommonDictFile):
    """FeedbesroihqColdboostDict"""
    def __init__(self):
        col_name_list = ["boost_key", "boost_type"]
        self.file_init_string = ""
        super(FeedbesroihqColdboostDict, self).__init__(col_name_list)
        self.data_dict_base = {"boost_key": "1234", "boost_type": "1"}
        self.file_path = "./data/feedbesroihq_coldboost_dict.txt"


class AntouDeepUnitDict(CommonDictFile):
    """AntouDeepUnitDict"""
    def __init__(self):
        col_name_list = ["unit_id", "deep_trans_type"]
        self.file_init_string = ""
        super(AntouDeepUnitDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":0, "deep_trans_type":0}
        self.file_path = "./data/antou_deep_unit_dict.txt"

class PriceDistAppPkgDict(CommonDictFile):
    """PriceDistAppPkgDict"""
    def __init__(self):
        col_name_list = ["app_pkg", "app_pkg_pricedist_profile"]
        self.file_init_string = ""
        super(PriceDistAppPkgDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_pkg":"0", "app_pkg_pricedist_profile":"600,800"}
        self.file_path = "./data/pricedist_apppkg_dict.txt"
class SDKProfileDict(CommonDictFile):
    """SDKProfileDict"""
    def __init__(self):
        col_name_list = ["cuid", "sdk_total_profile", "sdk_cmatch_profile", "sdk_trade_profile", "sdk_brand_profile", \
                "sdk_apppkg_profile", "sdk_gamename_profile", "sdk_gametag_profile"]
        self.file_init_string = ""
        super(SDKProfileDict, self).__init__(col_name_list)
        self.data_dict_base = {"cuid":"9E4CA45BE3D63E5846BF12BE9B6BC909|0", "sdk_total_profile":"total:2_6", \
                "sdk_cmatch_profile":"545:2_6", "sdk_trade_profile": "2018:2_6", "sdk_brand_profile": "勇士部落:2_6", \
                "sdk_apppkg_profile":"com.cygame.lmdla1.ysbl:2_6", "sdk_gamename_profile":"勇士部落:2_6", \
                "sdk_gametag_profile": "魔幻:2_6"}
        self.file_path = "./data/sdk_profile_dict.txt"

class CommentTradeBlacklistDict(CommonDictFile):
    """CommentTradeWhitelistDict"""
    def __init__(self):
        col_name_list = ["trade2"]
        self.file_init_string = ""
        super(CommentTradeBlacklistDict, self).__init__(col_name_list)
        self.data_dict_base = {"trade2":13579}
        self.file_path = "./data/comment_trade_blacklist_dict.txt"

class CommentUserBlacklistDict(CommonDictFile):
    """CommentUserBlacklistDict"""
    def __init__(self):
        col_name_list = ["user_id"]
        self.file_init_string = ""
        super(CommentUserBlacklistDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":888}
        self.file_path = "./data/comment_user_blacklist_dict.txt"

class EplayCheckTimeDict(CommonDictFile):
    """EplayCheckTimeDict"""
    def __init__(self):
        col_name_list = ["dim", "id", "value"]
        self.file_init_string = ""
        super(EplayCheckTimeDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":0, "id":0, "value":0}
        self.file_path = "./data/eplay_check_time_dict.txt"

class FeedbesrawdeeproiqUseridDict(CommonDictFile):
    """FeedbesrawdeeproiqUseridDict"""
    def __init__(self):
        col_name_list = ["userid"]
        self.file_init_string = ""
        super(FeedbesrawdeeproiqUseridDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid":0}
        self.file_path = "./data/bes_rawdeeproiq_userid_dict.txt"

class BesCtrqCalibrateDict(CommonDictFile):
    """BesCtrqCalibrateDict"""
    def __init__(self):
        col_name_list = ["cmatch", "key", 'level', 'tu',
                         'is_bes_cache_adv', 'bucket_item']
        self.file_init_string = ""
        super(BesCtrqCalibrateDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "key": 1, 'level': 4,
                               'tu': 'baidu', 'is_bes_cache_adv': '0',
                               'bucket_item': []}
        self.file_path = "./data/bes_ctrq_calibrate_dict.txt"

class BesDeepRoiqCalibrationDict(CommonDictFile):
    """BesDeepRoiqCalibrateDict"""
    def __init__(self):
        col_name_list = ["cmatch", "key", 'level', 'tu',
                         'is_bes_cache_adv', 'bucket_item']
        self.file_init_string = ""
        super(BesDeepRoiqCalibrationDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "key": 1, 'level': 4,
                               'tu': 'baidu', 'is_bes_cache_adv': '0',
                               'bucket_item': []}
        self.file_path = "./data/bes_deep_roiq_calibration_dict.txt"

class BesRoiqFactorByIdTypeDict(CommonDictFile):
    """BesRoiqFactorByIdTypeDict"""
    def __init__(self):
        col_name_list = ["userid", "has_idfa", "q_factor"]
        self.file_init_string = ""
        super(BesRoiqFactorByIdTypeDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 1234, 'has_idfa': 0, "q_factor": 0.1}
        self.file_path = "./data/bes_roiq_factor_by_idtype_dict.txt"

class BesRoiqCalibrationDict(CommonDictFile):
    """BesRoiqCalibrateDict"""
    def __init__(self):
        col_name_list = ["cmatch", "key", 'level', 'cn',
                         'is_bes_cache_adv', 'bucket_item']
        self.file_init_string = ""
        super(BesRoiqCalibrationDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "key": 1, 'level': 4,
                               'cn': 'baidu', 'is_bes_cache_adv': '0',
                               'bucket_item': []}
        self.file_path = "./data/bes_roiq_calibration_dict.txt"

class BesRoiqSmallCalibrationDict(CommonDictFile):
    """BesRoiqSmallCalibrateDict"""
    def __init__(self):
        col_name_list = ["cmatch", "key", 'level', 'cn',
                         'is_bes_cache_adv', 'bucket_item']
        self.file_init_string = ""
        super(BesRoiqSmallCalibrationDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "key": 1, 'level': 4,
                               'cn': 'baidu', 'is_bes_cache_adv': '0',
                               'bucket_item': []}
        self.file_path = "./data/bes_roiq_small_calibration_dict.txt"

class BesRoiqLogitDeltaDict(CommonDictFile):
    """BesRoiqLogitDeltaDict"""
    def __init__(self):
        col_name_list = ["cmatch", "key", 'level', 'tu', 'k', 'b']
        self.file_init_string = ""
        super(BesRoiqLogitDeltaDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "key": 1, 'level': 4,
                               'tu': 'baidu', 'k': 0, 'b': 0}
        self.file_path = "./data/bes_roiq_logit_delta_dict.txt"

class BesDeepRoiqLogitDeltaDict(CommonDictFile):
    """BesDeepRoiqLogitDeltaDict"""
    def __init__(self):
        col_name_list = ["cmatch", "key", 'level', 'tu', 'k', 'b']
        self.file_init_string = ""
        super(BesDeepRoiqLogitDeltaDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "key": 1, 'level': 4,
                               'tu': 'baidu', 'k': 1, 'b': 1}
        self.file_path = "./data/bes_deeproiq_logit_delta_dict.txt"

class BesDeeplinkDomainToApkNameDict(CommonDictFile):
    """BesDeeplinkDomainToApkNameDict"""
    def __init__(self):
        col_name_list =["domain", "apk_name"]
        self.file_init_string = ""
        super(BesDeeplinkDomainToApkNameDict, self).__init__(col_name_list)
        self.data_dict_base = {"domain": "0", "apk_name": "0"}
        self.file_path = "./data/bes_deeplink_domain_to_apk_name_dict.txt"

class BesApknameDedupTuDict(CommonDictFile):
    """BesApknameDedupTuDict"""
    def __init__(self):
        col_name_list =["tu"]
        self.file_init_string = ""
        super(BesApknameDedupTuDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu": "688"}
        self.file_path = "./data/bes_apkname_dedup_tu_dict.txt"

class BesMegUserTradeNewDict(CommonDictFile):
    """BesMegUserTradeNewDict"""
    def __init__(self):
        col_name_list =["user_id", "trade1", "trade2", "trade3", "trade1_name"]
        self.file_init_string = ""
        super(BesMegUserTradeNewDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":"12345", "trade1":"12345", "trade2":"12345", \
                "trade3":[], "trade1_name":"12345"}
        self.file_path = "./data/bes_meg_user_trade_new_dict.txt"

class BesDeeproiqBlacklistDict(CommonDictFile):
    """BesDeeproiqBlacklistDict"""
    def __init__(self):
        col_name_list =["dim", "id"]
        self.file_init_string = ""
        super(BesDeeproiqBlacklistDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim": 1, "id": 12345}
        self.file_path = "./data/bes_deeproiq_blacklist_dict.txt"

class BesAppsidEntityBlacklistDict(CommonDictFile):
    """BesAppsidEntityBlacklistDict"""
    def __init__(self):
        col_name_list =["appsid", "dim", "id"]
        self.file_init_string = ""
        super(BesAppsidEntityBlacklistDict, self).__init__(col_name_list)
        self.data_dict_base = {"appsid": "soga", "dim": 1, "id":12345}
        self.file_path = "./data/bes_appsid_entity_blacklist_dict.txt"

class OcpxFeedbackUseridDict(CommonDictFile):
    """OcpxFeedbackUseridDict"""
    def __init__(self):
        col_name_list =["user_id", "src_id_level", "trans_type", "pricing_type", "reach_adjust_coe"]
        self.file_init_string = ""
        super(OcpxFeedbackUseridDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": "101010", "src_id_level": "0", "trans_type":"26",
                "pricing_type":"0", "reach_adjust_coe":"1.012"}
        self.file_path = "./data/ocpx_feedback_userid_dict.txt"

class OcpxFeedbackSubjectidDict(CommonDictFile):
    """OcpxFeedbackSubjectidDict"""
    def __init__(self):
        col_name_list =["subject_id", "src_id_level", "trans_type", "pricing_type", "reach_adjust_coe"]
        self.file_init_string = ""
        super(OcpxFeedbackSubjectidDict, self).__init__(col_name_list)
        self.data_dict_base = {"subject_id": "101010", "src_id_level": "0", "trans_type":"26",
                "pricing_type":"0", "reach_adjust_coe":"1.012"}
        self.file_path = "./data/ocpx_feedback_subjectid_dict.txt"

class BankAccontDict(CommonDictFile):
    """BankAccont"""
    def __init__(self):
        col_name_list =["unitid", "price_adjust_mode", "bank_account_delta_price",
                "cmatch_group_id", "consume_thr_left",
                "consume_thr_right", "bank_account_expid"]
        self.file_init_string = ""
        super(BankAccontDict, self).__init__(col_name_list)
        self.data_dict_base = {"unitid": "101010", "price_adjust_mode": "1", "bank_account_delta_price":"5",
                "cmatch_group_id": "0", "consume_thr_left": "0",
                "consume_thr_right": "0", "bank_account_expid": "0"}
        self.file_path = "./data/bank_accont_dict.txt"

class PositionControlBlkPidCidBlk(CommonDictFile):
    """Position Control Blk Pid Cid Blk"""
    def __init__(self):
        col_name_list = ["pid", "cid", "control_type"]
        self.file_init_string = ""
        super(PositionControlBlkPidCidBlk, self).__init__(col_name_list)
        self.data_dict_base = {"pid": 1, "cid": 1, "control_type": 1}
        self.file_path = "./data/position_control_blk_pid_cid_blk.txt"

class InteractRoiqUseridDict(CommonDictFile):
    """InteractRoiqUseridDict"""
    def __init__(self):
        col_name_list =["userid"]
        self.file_init_string = ""
        super(InteractRoiqUseridDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": "0"}
        self.file_path = "./data/interact_roiq_userid_dict.txt"

class BesBidTruncByUseridCmatch(CommonDictFile):
    """BesBidTruncByUseridCmatch"""
    def __init__(self):
        col_name_list = ["user_id", "cmatch", "strategy_id", "max_bid", "min_bid"]
        self.file_init_string = ""
        super(BesBidTruncByUseridCmatch, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 110110110, "cmatch": 110, "strategy_id": 3, "max_bid": 33, "max_bid": 1}
        self.file_path = "./data/bes_bid_trunc_by_userid_cmatch.txt"

class BesTradeBidTruncDict(CommonDictFile):
    """BesTradeBidTruncDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "ftype", "trans_type", "trade", "user_id", "max_bid"]
        self.file_init_string = ""
        super(BesTradeBidTruncDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 1, "app_sid": "qwe", "ftype": 3, "trans_type": 4, "trade": 5, "user_id": 6, "max_bid": 7}
        self.file_path = "./data/bes_trade_bid_trunc_dict.txt"

class BuySellBidTrunc(CommonDictFile):
    """BuySellBidTrunc"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "ftype", "trans_type", "trade", "user_id", "max_bid"]
        self.file_init_string = ""
        super(BuySellBidTrunc, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 1, "app_sid": "qwe", "ftype": 3,
                "trans_type": 4, "trade": 5, "user_id": 6, "max_bid": 7}
        self.file_path = "./data/buy_sell_bid_trunc.txt"

class GovUseridDict(CommonDictFile):
    """GovUseridDict"""
    def __init__(self):
        col_name_list = ["userid", "tag_index"]
        self.file_init_string = ""
        super(GovUseridDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 0, "tag_index": 1}
        self.file_path = "./data/gov_userid_dict.txt"

class BesRemarkTuBlacklist(CommonDictFile):
    """BesRemarkTuBlacklist"""
    def __init__(self):
        col_name_list = ["tu"]
        self.file_init_string = ""
        super(BesRemarkTuBlacklist, self).__init__(col_name_list)
        self.data_dict_base = {"tu": '111'}
        self.file_path = "./data/bes_remark_tu_blacklist.txt"


class AdvExpidKeidDict(CommonDictFile):
    """AdvExpidKeidDict"""
    def __init__(self):
        col_name_list = ["ad_type", "ad_tid", "expid_keid"]
        self.file_init_string = ""
        super(AdvExpidKeidDict, self).__init__(col_name_list)
        self.data_dict_base = {"ad_type": '1', 'ad_tid': '111', 'expid_keid': []}
        self.file_path = "./data/adv_expid_keid_dict.txt"

class BesWinqRequestDict(CommonDictFile):
    """BesWinqRequestDict"""
    def __init__(self):
        col_name_list = ["request_key", "request_type"]
        self.file_init_string = ""
        super(BesWinqRequestDict, self).__init__(col_name_list)
        self.data_dict_base = {"request_key": '672', 'request_type': "1"}
        self.file_path = "./data/bes_winq_request_dict.txt"

class BesWinqRequestNewDict(CommonDictFile):
    """BesWinqRequestNewDict"""
    def __init__(self):
        col_name_list = ["request_key", "request_type", "winq_request_model_tag"]
        self.file_init_string = ""
        super(BesWinqRequestNewDict, self).__init__(col_name_list)
        self.data_dict_base = {"request_key": '672', 'request_type': "1", "winq_request_model_tag": 1}
        self.file_path = "./data/bes_winq_request_new_dict.txt"

class BesWinqAdxBrandAppsidDict(CommonDictFile):
    """BesWinqAdxBrandAppsidDict"""
    def __init__(self):
        col_name_list = ["app_sid", "winq_adx_brand", "left", "right"]
        self.file_init_string = ""
        super(BesWinqAdxBrandAppsidDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid": '12', 'winq_adx_brand': "oppo", "left": 0, "right": 100}
        self.file_path = "./data/bes_winq_adx_brand_appsid_dict.txt"

class BesWinqAdxBrandBucketDict(CommonDictFile):
    """BesWinqAdxBrandBucketDict"""
    def __init__(self):
        col_name_list = ["winq_adx_brand", "bucket", "left", "right"]
        self.file_init_string = ""
        super(BesWinqAdxBrandBucketDict, self).__init__(col_name_list)
        self.data_dict_base = {'winq_adx_brand': "opps", "bucket":"1", "left": 0, "right": 100}
        self.file_path = "./data/bes_winq_adx_brand_bucket_dict.txt"

class BesRemarketqUseridDict(CommonDictFile):
    """BesRemarketqUseridDict"""
    def __init__(self):
        col_name_list = ["userid", "deep_trans_type", "remarket_deep_trans_type"]
        self.file_init_string = ""
        super(BesRemarketqUseridDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 123, 'deep_trans_type': 28, "remarket_deep_trans_type": 28}
        self.file_path = "./data/bes_remarketq_userid_dict.txt"

class MockCvrqFeasignWeightDict(CommonDictFile):
    """MockCvrqFeasignWeightDict"""
    def __init__(self):
        col_name_list = ["feasign", "weight_lr_person"]
        self.file_init_string = ""
        super(MockCvrqFeasignWeightDict, self).__init__(col_name_list)
        self.data_dict_base = {'feasign': "1", "weight_lr_person":"0.111",}
        self.file_path = "./data/mock_cvrq_feasign_weight_dict.txt"

class MockCvrqFeasignWeightFixDict(CommonDictFile):
    """MockCvrqFeasignWeightFixDict"""
    def __init__(self):
        col_name_list = ["feasign", "weight_lr_person"]
        self.file_init_string = ""
        super(MockCvrqFeasignWeightFixDict, self).__init__(col_name_list)
        self.data_dict_base = {'feasign': "1", "weight_lr_person":"0.111",}
        self.file_path = "./data/mock_cvrq_feasign_weight_fix_dict.txt"

class AssistQUnionModelDict(CommonDictFile):
    """AssistQUnionModelDict"""
    def __init__(self):
        col_name_list = ["assistq_type", "model_id", "is_used"]
        self.file_init_string = ""
        super(AssistQUnionModelDict, self).__init__(col_name_list)
        self.data_dict_base = {"assistq_type": '0', 'model_id': '1', 'is_used': "0"}
        self.file_path = "./data/assistq_union_model_dict.txt"

class NewAssistQUnionModelDict(CommonDictFile):
    """NewAssistQUnionModelDict"""
    def __init__(self):
        col_name_list = ["assistq_type", "models"]
        self.file_init_string = ""
        super(NewAssistQUnionModelDict, self).__init__(col_name_list)
        self.data_dict_base = {"assistq_type": '0', 'modes': []}
        self.file_path = "./data/new_assistq_union_model_dict.txt"

class PvAssistqModelidDict(CommonDictFile):
    """ PvAssistqModelidDict """
    def __init__(self):
        col_name_list = ["assistq_type", "model_ids"]
        self.file_init_string = ""
        super(PvAssistqModelidDict, self).__init__(col_name_list)
        self.data_dict_base = {"assistq_type": "0", "model_ids": "0,1"}
        self.file_path = "./data/pv_assistq_modelid_dict.txt"

class AssistqRequestInfoDict(CommonDictFile):
    """ AssistqRequestInfoDict """
    def __init__(self):
        col_name_list = ["dim", "key_id", "assistq_type", "model_id"]
        self.file_init_string = ""
        super(AssistqRequestInfoDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim": '0', 'key_id': "1", "assistq_type": "0", "model_id": "0"}
        self.file_path = "./data/assistq_request_info_dict.txt"

class UserTypeRefreshStatePositionRatio(CommonDictFile):
    """User Type Refresh State Position Ratio"""
    def __init__(self):
        col_name_list = ["user_type", "user_value", "src_id", "refresh_state", "position", "pos_ratio"]
        self.file_init_string = ""
        super(UserTypeRefreshStatePositionRatio, self).__init__(col_name_list)
        self.data_dict_base = {"user_type": 1, "user_value": '1', "src_id": 109200,
                "refresh_state": '4', "position": 6, "pos_ratio": 5.2}
        self.file_path = "./data/user_type_refresh_state_position_ratio.txt"

class BesSupportTuBlacklistNew(CommonDictFile):
    """BesSupportTuBlacklistNew"""
    def __init__(self):
        col_name_list = ["tu", "bes_boost_black_support_type"]
        self.file_init_string = ""
        super(BesSupportTuBlacklistNew, self).__init__(col_name_list)
        self.data_dict_base = {"tu": '111', "bes_boost_black_support_type": 0}
        self.file_path = "./data/bes_support_tu_blacklist_new.txt"

class BesColdBootDict(CommonDictFile):
    """BesColdBootDict"""
    def __init__(self):
        col_name_list = ["dim", "key_id", "delta_cpm"]
        self.file_init_string = ""
        super(BesColdBootDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":19, "key_id": '127_11111', "delta_cpm": 1000}
        self.file_path = "./data/bes_coldboot_dict.txt"

class AdjustLowBidBsroiq(CommonDictFile):
    """AdjustLowBidBsroiq"""
    def __init__(self):
        col_name_list = ["adv_dim", "adv_id", "bid_threshold", "bid_upper_bound", "bid_ratio"]
        self.file_init_string = ""
        super(AdjustLowBidBsroiq, self).__init__(col_name_list)
        self.data_dict_base = {"adv_dim": 1, "adv_id": 111111, "bid_threshold": 1,
                "bid_upper_bound": 10, "bid_ratio": 1.0}
        self.file_path = "./data/adjust_low_bid_bsroiq.txt"

class AdjustLowBidTuThr(CommonDictFile):
    """AdjustLowBidTuThr"""
    def __init__(self):
        col_name_list = ["tu", "cpm_thr"]
        self.file_init_string = ""
        super(AdjustLowBidTuThr, self).__init__(col_name_list)
        self.data_dict_base = {"tu": "tu_777", "cpm_thr": 1000.0}
        self.file_path = "./data/adjust_low_bid_tu_thr.txt"

class CalRecallqScoreParamDict(CommonDictFile):
    """CalRecallqScoreParamDict"""
    def __init__(self):
        col_name_list = ["mining_type", "user_id", "src_id", "w_cpm_recallq", "base_ratio"]
        self.file_init_string = ""
        super(CalRecallqScoreParamDict, self).__init__(col_name_list)
        self.data_dict_base = {"mining_type": 67, "user_id": 111111, "src_id": 1251,
                "w_cpm_recallq": 10000, "base_ratio": 0.5}
        self.file_path = "./data/cal_recallq_score_param_dict.txt"

class CalDeepRoiqScoreParamDict(CommonDictFile):
    """CalDeepRoiqScoreParamDict"""
    def __init__(self):
        col_name_list = ["user_id", "unit_id", "deep_trans_type", "tu", "app_sid", "bes_level", \
                "src_id", "w_cpm_deeproiq", "base_ratio"]
        self.file_init_string = ""
        super(CalDeepRoiqScoreParamDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 111111, "unit_id": 111, "deep_trans_type": 28, "tu": "1288_tu", \
                "app_sid": "1288_appsid", "bes_level": 6, "src_id": 1288, \
                "w_cpm_deeproiq": 10000, "base_ratio": 0.5}
        self.file_path = "./data/cal_deeproiq_score_param_dict.txt"

class BesSceneRatioDict(CommonDictFile):
    """BesSceneRatioDict"""
    def __init__(self):
        col_name_list = ["user_id", "unit_id", "tu", "app_sid", "bes_level", "src_id", "bes_scene_ratio"]
        self.file_init_string = ""
        super(BesSceneRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 111111, "unit_id": 111, "tu": "1288_tu", \
                "app_sid": "1288_appsid", "bes_level": 6, "src_id": 1288, "bes_scene_ratio": 0.5}
        self.file_path = "./data/bes_scene_ratio_dict.txt"

class BesSuppressMultargetScoreDict(CommonDictFile):
    """BesSuppressMultargetScoreDict"""
    def __init__(self):
        col_name_list = ["user_id", "bid_type", "trans_type", "deep_trans_type", "tu", "app_sid", \
            "suppress_dim", "suppress_ratio", "suppress_cpm"]
        self.file_init_string = ""
        super(BesSuppressMultargetScoreDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 111, "bid_type": 1, "trans_type": 4, \
                "deep_trans_type":26, "tu": "1288_tu", "app_sid": "1288_appsid", \
                "suppress_dim": 1, "suppress_ratio": 0.5, "suppress_cpm": 1000}
        self.file_path = "./data/bes_suppress_multarget_score_dict.txt"

class FeedpayroiqMegUseridDict(CommonDictFile):
    """feedpayroiq_meg_userid_dict"""
    def __init__(self):
        col_name_list =["user_id"]
        self.file_init_string = ""
        super(FeedpayroiqMegUseridDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": "1"}
        self.file_path = "./data/feedpayroiq_meg_userid_dict.txt"

class LiveAdtagWhitelistDict(CommonDictFile):
    """LiveAdtagWhitelistDict"""
    def __init__(self):
        col_name_list =["user_id"]
        self.file_init_string = ""
        super(LiveAdtagWhitelistDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": "1"}
        self.file_path = "./data/live_adtag_whitelist.txt"

class BesMvpTuAdcpmThrDict(CommonDictFile):
    """BesMvpTuAdcpmThrDict"""
    def __init__(self):
        col_name_list =["tu", "ad_cpm_thr", "low_ad_cpm_thr"]
        self.file_init_string = ""
        super(BesMvpTuAdcpmThrDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu": "123", "ad_cpm_thr": "100", "ad_cpm_thr": "200"}
        self.file_path = "./data/bes_mvp_tu_adcpm_thr_dict.txt"

class UseridMapTranstypeDict(CommonDictFile):
    """UseridMapTranstypeDict"""
    def __init__(self):
        col_name_list =["user_id", "trans_type", "trg_trans_type"]
        self.file_init_string = ""
        super(UseridMapTranstypeDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 123, "trans_type": 99, "trg_trans_type": 100}
        self.file_path = "./data/userid_map_transtype_dict.txt"

class BesMvpAllocateRemainDict(CommonDictFile):
    """BesMvpAllocateRemainDict"""
    def __init__(self):
        col_name_list =["adv_dim", "adv_key", "tu", "bes_boost_id", "bes_boost_type", \
                "remainq_thr", "remainq_bucket_bid", "remainq_bucket_cpm", "ad_cpm_top_thr_ratio"]
        self.file_init_string = ""
        super(BesMvpAllocateRemainDict, self).__init__(col_name_list)
        self.data_dict_base = {"adv_dim": 110, "adv_key": "688", "tu": "1111", \
                "bes_boost_id": 688110, "bes_boost_type": 128, \
                "remainq_thr": 100, "remainq_bucket_bid": "[]", \
                "remainq_bucket_cpm": "[]", "ad_cpm_top_thr_ratio": 1.0}
        self.file_path = "./data/bes_mvp_allocate_remain_dict.txt"

class BesMvpAllocateDict(CommonDictFile):
    """BesMvpAllocateDict"""
    def __init__(self):
        col_name_list =["adv_dim", "adv_key", "tu", "bes_boost_id", "bes_boost_type", \
                "deeproiq_thr", "deeproiq_bucket_bid", "deeproiq_bucket_cpm", \
                "assistq_thr", "assistq_bucket_bid", "assistq_bucket_cpm", \
                "roiq_thr", "roiq_bucket_bid", "roiq_bucket_cpm", \
                "ctrq_thr", "ctrq_bucket_bid", "ctrq_bucket_cpm", "ad_cpm_top_thr_ratio"]
        self.file_init_string = ""
        super(BesMvpAllocateDict, self).__init__(col_name_list)
        self.data_dict_base = {"adv_dim": 110, "adv_key": "688", "tu": "1111", \
                "bes_boost_id": 688110, "bes_boost_type": 128, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[]", "deeproiq_bucket_cpm": "[]", \
                "assistq_thr": 100, "assistq_bucket_bid": "[]", "assistq_bucket_cpm": "[]", \
                "roiq_thr": 100, "roiq_bucket_bid": "[]", "roiq_bucket_cpm": "[]", \
                "ctrq_thr": 100, "ctrq_bucket_bid": "[]", "ctrq_bucket_cpm": "[]", \
                "ad_cpm_top_thr_ratio": 1.0}
        self.file_path = "./data/bes_mvp_allocate_dict.txt"


class BesMvpBankDict(CommonDictFile):
    """BesMvpBankDict"""
    def __init__(self):
        col_name_list =["userid", "tu", "push_ratio", "user_bank_ratio", "tu_bank_ratio"]
        self.file_init_string = ""
        super(BesMvpBankDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid":  110, "tu": "1111", \
                "push_ratio": 1.0, "user_bank_ratio": 1.0, "tu_bank_ratio": 1.0}
        self.file_path = "./data/bes_mvp_bank_dict.txt"

class AdjustBidRatioMatchSceneDict(CommonDictFile):
    """AdjustBidRatioMatchSceneDict"""
    def __init__(self):
        col_name_list =["adv_dim", "adv_key", "tu", "bes_match_scene_bid_ratio"]
        self.file_init_string = ""
        super(AdjustBidRatioMatchSceneDict, self).__init__(col_name_list)
        self.data_dict_base = {"adv_dim": 2, "adv_key": "1111", \
                "tu": "1288_tu", "bes_match_scene_bid_ratio": 1.0}
        self.file_path = "./data/adjust_bid_ratio_match_scene_dict.txt"

class ProductRoiFltProdGmvDict(CommonDictFile):
    """ProductRoiFltProdGmvDict"""
    def __init__(self):
        col_name_list =["dxd_product_id", "gmv"]
        self.file_init_string = ""
        super(ProductRoiFltProdGmvDict, self).__init__(col_name_list)
        self.data_dict_base = {"dxd_product_id":  "111", "gmv": 150}
        self.file_path = "./data/product_roi_flt_prod_gmv.txt"

class ProductRoiFltUserAcpDict(CommonDictFile):
    """ProductRoiFltUserAcpDict"""
    def __init__(self):
        col_name_list =["user_id", "acp"]
        self.file_init_string = ""
        super(ProductRoiFltUserAcpDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":  111111, "acp": 30}
        self.file_path = "./data/product_roi_flt_user_acp.txt"

class ProductRoiFltRoiLimitDict(CommonDictFile):
    """ProductRoiFltRoiLimitDict"""
    def __init__(self):
        col_name_list =["user_id", "trans_type", "roi_limit"]
        self.file_init_string = ""
        super(ProductRoiFltRoiLimitDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":  111111, "trans_type": 90, "roi_limit": 0.5}
        self.file_path = "./data/product_roi_flt_roi_limit.txt"

class EshowConvqWhitelistDict(CommonDictFile):
    """EshowConvqWhitelistDict"""
    def __init__(self):
        col_name_list = ["dim", "id"]
        self.file_init_string = ""
        super(EshowConvqWhitelistDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":0, "id":0}
        self.file_path = "./data/eshow_convq_whitelist_dict.txt"

class EshowCpmRatioDict(CommonDictFile):
    """EshowCpmRatioDict"""
    def __init__(self):
        col_name_list = ["dim", "id", "value"]
        self.file_init_string = ""
        super(EshowCpmRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":0, "id":0, "value":0.0}
        self.file_path = "./data/eshow_cpm_ratio_dict.txt"


class UnitBidRatioDict(CommonDictFile):
    """UnitBidRatioDict"""
    def __init__(self):
        col_name_list = ["unit_id", "cmatch", "unit_bid_ratio"]
        self.file_init_string = ""
        super(UnitBidRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"unit_id":0, "cmatch":0, "value":1.0}
        self.file_path = "./data/unit_bid_ratio_dict.txt"

class SrcPidCidLottieBlackDict(CommonDictFile):
    """SrcPidCidLottieBlackDict"""
    def __init__(self):
        col_name_list =["srcid", "localid"]
        self.file_init_string = ""
        super(SrcPidCidLottieBlackDict, self).__init__(col_name_list)
        self.data_dict_base = {"srcid":  2401, "localid": 14}
        self.file_path = "./data/gesture_lottie_type_black_city.txt"

class ViticalAdjustRatioSupportDict(CommonDictFile):
    """ViticalAdjustRatioSupportDict"""
    def __init__(self):
        col_name_list = ["cmatch", "key_1", "ad_cpm_ratio", "adv_sort_ratio", "adv_price_ratio"]
        self.file_init_string = ""
        super(ViticalAdjustRatioSupportDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "key_1": 50, "ad_cpm_ratio": 1.0,
                               "adv_sort_ratio":1.0, "adv_price_ratio":1.0}
        self.file_path = "./data/vitical_adjust_ratio_support_dict.txt"

class BesMultiAdcpmDict(CommonDictFile):
    """BesMultiAdcpmDict"""
    def __init__(self):
        col_name_list =["app_sid", "tu", "req_ad_num", "multi_adcpm_ratio_vec"]
        self.file_init_string = ""
        super(BesMultiAdcpmDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid": "710_app_sid", "tu": "710_tu", \
                "req_ad_num": 3, "multi_adcpm_ratio_vec": "[]"}
        self.file_path = "./data/bes_multi_adcpm_dict.txt"

class BesAdcpmStrategyDict(CommonDictFile):
    """BesAdcpmStrategyDict"""
    def __init__(self):
        col_name_list =["app_sid", "tu", "flow_type", "target_ratio", "min_ratio", \
                "max_ratio", "bes_adcpm_bucket"]
        self.file_init_string = ""
        super(BesAdcpmStrategyDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid": "1288_appsid", "tu": "1288_tu", "flow_type": 1, \
                "target_ratio": 0.6, "min_ratio": 0.0, "max_ratio": 2.0, "bes_adcpm_bucket": "[]"}
        self.file_path = "./data/bes_adx_strategy_dict.txt"

class BesNotCacheAdcpmRatioAdjustDict(CommonDictFile):
    """BesNotCacheAdcpmRatioAdjustDict"""
    def __init__(self):
        col_name_list =["app_sid", "tu", "ad_cpm_ratio"]
        self.file_init_string = ""
        super(BesNotCacheAdcpmRatioAdjustDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid": "1288_appsid", "tu": "1288_tu", "ad_cpm_ratio": 1.20}
        self.file_path = "./data/bes_not_cache_adcpm_ratio_adjust_dict.txt"

class TuUseridAdcpmRatioDict(CommonDictFile):
    """TuUseridAdcpmRatioDict"""
    def __init__(self):
        col_name_list =["app_sid", "tu", "user_id", "ad_cpm_ratio"]
        self.file_init_string = ""
        super(TuUseridAdcpmRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid": "1288_appsid", "tu": "1288_tu", "user_id": 111, \
                "ad_cpm_ratio": 1.20}
        self.file_path = "./data/tu_userid_adcpm_ratio_dict.txt"

class TuUseridRoiqBucketDict(CommonDictFile):
    """TuUseridRoiqBucketDict"""
    def __init__(self):
        col_name_list =["cmatch", "appsid_tu", "user_id", "tu_userid_roiq_bucket"]
        self.file_init_string = ""
        super(TuUseridRoiqBucketDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 1288, "appsid_tu": "1288_tu", "user_id": 111, \
                "tu_userid_roiq_bucket": "[]"}
        self.file_path = "./data/tu_userid_roiq_bucket_dict.txt"

class BesFcRatioDict(CommonDictFile):
    """BesFcRatioDict"""
    def __init__(self):
        col_name_list =["cmatch", "tu", "user_id", "shuaci_level", "roiq_bucket", \
                "compet_effect", "ee_ratio"]
        self.file_init_string = ""
        super(BesFcRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 1288, "tu": "1288_tu", "user_id": 111, "shuaci_level": 1, \
                "roiq_bucket": 2, "compet_effect": 0, "ee_ratio": 0.60}
        self.file_path = "./data/bes_fc_ratio_dict.txt"

class TuUseridDivisionDict(CommonDictFile):
    """TuUseridDivisionDict"""
    def __init__(self):
        col_name_list =["cmatch", "tu", "userid", "shuaci_level", "roiq_bucket", "explore_ratio"]
        self.file_init_string = ""
        super(TuUseridDivisionDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 1288, "tu": "1288_tu", "userid": 111, \
                "shuaci_level": 2, "roiq_bucket": 3, "explore_ratio": 1.20}
        self.file_path = "./data/tu_userid_division_dict.txt"

class BesProfitPromotionDict(CommonDictFile):
    """BesProfitPromotionDict"""
    def __init__(self):
        col_name_list =["cmatch", "app_sid", "tu", "userid", "gap_cpm_limit", "r_ratio"]
        self.file_init_string = ""
        super(BesProfitPromotionDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 1288, "app_sid": "1288_appsid", "tu": "1288_tu", \
                "userid": 111, "gap_cpm_limit": 1000, "r_ratio": 0.60}
        self.file_path = "./data/bes_profit_promotion_dict.txt"

class MtCompBlacklistDict(CommonDictFile):
    """MtCompBlacklistDict"""
    def __init__(self):
        col_name_list =["app_sid", "tu", "p_id", "c_id"]
        self.file_init_string = ""
        super(MtCompBlacklistDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid": "1288_appsid", "tu": "1288_tu", "p_id": 10, \
                "c_id": 11}
        self.file_path = "./data/mt_comp_blacklist_dict.txt"

class MtCompBlacklistNewDict(CommonDictFile):
    """MtCompBlacklistNewDict"""
    def __init__(self):
        col_name_list =["cmatch", "app_sid", "tu", "p_id", "c_id"]
        self.file_init_string = ""
        super(MtCompBlacklistNewDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": "700", "app_sid": "1288_appsid", "tu": "1288_tu", \
                "p_id": 10, "c_id": 11}
        self.file_path = "./data/mt_comp_blacklist_new_dict.txt"

class MtCompWhitelistDict(CommonDictFile):
    """MtCompWhitelistDict"""
    def __init__(self):
        col_name_list =["app_sid", "tu", "p_id", "c_id"]
        self.file_init_string = ""
        super(MtCompWhitelistDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid": "1288_appsid", "tu": "1288_tu", "p_id": 10, \
                "c_id": 11}
        self.file_path = "./data/mt_comp_whitelist_dict.txt"

class MtCompLevelNewDict(CommonDictFile):
    """MtCompLevelNewDict"""
    def __init__(self):
        col_name_list =["dim", "mt_comp_info", "comp_level", "deeproiq_thr", "roiq_thr", "pv_limit", \
                "obid_thr", "ad_cpm_ratio", "adv_price_ratio"]
        self.file_init_string = ""
        super(MtCompLevelNewDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim": 1, "mt_comp_info": "11111_127_1288tu", "deeproiq_thr": 10000, \
                "roiq_thr": 100, "comp_level": 1, "pv_limit": 6, "obid_thr": 10, "ad_cpm_ratio": 1.50, \
                "adv_price_ratio": 0.80}
        self.file_path = "./data/mt_comp_level_new_dict.txt"

class MtCompTuLevelQcaliDIct(CommonDictFile):
    """MtCompTuLevelQcaliDIct"""
    def __init__(self):
        col_name_list = ["tu", 'comp_level', 'bucket_item']
        self.file_init_string = ""
        super(MtCompTuLevelQcaliDIct, self).__init__(col_name_list)
        self.data_dict_base = {"tu": 'baidu', 'comp_level': 3,
                               'bucket_item': []}
        self.file_path = "./data/mt_comp_tu_level_qcali_dict.txt"

class MtCompAcbControlDict(CommonDictFile):
    """MtCompAcbControlDict"""
    def __init__(self):
        col_name_list =["tu", "acb_thr"]
        self.file_init_string = ""
        super(MtCompAcbControlDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu": "1288tu", "acb_thr": 1000}
        self.file_path = "./data/mt_comp_acb_control_dict.txt"

class MtCompAcbLevelDict(CommonDictFile):
    """MtCompAcbLevelDict"""
    def __init__(self):
        col_name_list =["tu", "acb_level_bucket"]
        self.file_init_string = ""
        super(MtCompAcbLevelDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu": "1288tu", "acb_level_bucket": []}
        self.file_path = "./data/mt_comp_acb_level_dict.txt"

class BesBidRatioReplaceDict(CommonDictFile):
    """BesBidRatioReplaceDict"""
    def __init__(self):
        col_name_list = ["userid", "cmatch", "trans_type", "reach_adjust", "price_adjust"]
        self.file_init_string = ""
        super(BesBidRatioReplaceDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 123, "cmatch": 672, "trans_type": 4, \
                "reach_adjust": 1.0, "price_adjust": 1.0}
        self.file_path = "./data/bes_bid_ratio_replace_dict.txt"

class BesCoefAdjustRatioDict(CommonDictFile):
    """BesCoefAdjustRatioDict"""
    def __init__(self):
        col_name_list = ["id_tag", "ad_id", "flow", "reach_adjust", "price_adjust"]
        self.file_init_string = ""
        super(BesCoefAdjustRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"id_tag": 2, "ad_id": 123, "flow": "12344", \
                "reach_adjust": 1.0, "price_adjust": 1.0}
        self.file_path = "./data/bes_coef_adjust_ratio_dict.txt"

class BesMtCompDeepRetreatDict(CommonDictFile):
    """BesMtCompDeepRetreatDict"""
    def __init__(self):
        col_name_list = ["cust_id", "deep_trans_type", "cmatch", "tu", "roiq_thr", "deepq_thr"]
        self.file_init_string = ""
        super(BesMtCompDeepRetreatDict, self).__init__(col_name_list)
        self.data_dict_base = {"cust_id": 123, "deep_trans_type":28, "cmatch": 713, \
                "tu": "12344", "roiq_thr": 200000, "deepq_thr": 200000}
        self.file_path = "./data/bes_mt_comp_deep_retreat_dict.txt"

class WeakSupportBidDeltaDict(CommonDictFile):
    """WeakSupportBidDeltaDict"""
    def __init__(self):
        col_name_list = ["mining_type", "user_id", "bid_ratio", "bid_delta"]
        self.file_init_string = ""
        super(WeakSupportBidDeltaDict, self).__init__(col_name_list)
        self.data_dict_base = {"mining_type": 109, "user_id": 123, "bid_ratio": 1.1, "bid_delta": 1000}
        self.file_path = "./data/weak_support_bid_delta_dict.txt"

class NewTradeCrowdSupport(CommonDictFile):
    """NewTradeCrowdSupport"""
    def __init__(self):
        col_name_list = ["userid", "cmatch", "appsid", "tu", "pv_thr", "crowds_tag_buk"]
        self.file_init_string = ""
        super(NewTradeCrowdSupport, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 101, "cmatch": 700, "appsid": "1288_sid", "tu": "1288_tu", \
            "pv_thr": 3, "crowds_tag_buk": "[\t]"}
        self.file_path = "./data/new_trade_crowd_support_dict.txt"

class BesDeepRoiqMiningFilterDict(CommonDictFile):
    """BesDeepRoiqMiningFilterDict"""
    def __init__(self):
        col_name_list = ["id_tag", "ad_id", "deep_trans_type", "flow", "miningtype", "deeproiq_thr"]
        self.file_init_string = ""
        super(BesDeepRoiqMiningFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"id_tag": 2, "ad_id": 123, "deep_trans_type": 28, "flow": "12344", \
                "miningtype": 109, "deeproiq_thr": 300000}
        self.file_path = "./data/bes_deeproiq_mining_filter_dict.txt"

class BesCostRetreatInfoDict(CommonDictFile):
    """BesCostRetreatInfoDict"""
    def __init__(self):
        col_name_list = ["userid", "flow", "coef_ratio"]
        self.file_init_string = ""
        super(BesCostRetreatInfoDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 1234, "flow": "12344", "coef_ratio": 1.2}
        self.file_path = "./data/bes_cost_retreat_info_dict.txt"

class BesCpmRetreatInfoDict(CommonDictFile):
    """BesCpmRetreatInfoDict"""
    def __init__(self):
        col_name_list = ["userid", "flow", "miningtype"]
        self.file_init_string = ""
        super(BesCpmRetreatInfoDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 1234, "flow": "12344", "miningtype": 109}
        self.file_path = "./data/bes_cpm_retreat_info_dict.txt"

class BesVVQFuncInfoNewDict(CommonDictFile):
    """BesVVQFuncInfoNewDict"""
    def __init__(self):
        col_name_list = ["userid", "flow", "miningtype", "thr1", "slope1", "thr2", "slope2", \
                "ratio_min", "ratio_max", "roiq_thr"]
        self.file_init_string = ""
        super(BesVVQFuncInfoNewDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 1234, "flow": "12344", "miningtype": 109, \
                "thr1": 200000, "slope1": 0.4, "thr2": 600000, "slope2": 0.3, \
                "ratio_min": 0.3, "ratio_max": 1.8, "roiq_thr": 50000}
        self.file_path = "./data/bes_vvq_func_info_new_dict.txt"

class BesVVQFuncInfoDict(CommonDictFile):
    """BesVVQFuncInfoDict"""
    def __init__(self):
        col_name_list = ["userid", "flow", "miningtype", "thr1", "slope1", "thr2", "slope2", "ratio_min", "ratio_max"]
        self.file_init_string = ""
        super(BesVVQFuncInfoDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 1234, "flow": "12344", "miningtype": 109, \
                "thr1": 200000, "slope1": 0.4, "thr2": 600000, "slope2": 0.3, "ratio_min": 0.3, "ratio_max": 1.8}
        self.file_path = "./data/bes_vvq_func_info_dict.txt"

class BesAntiqFuncInfoDict(CommonDictFile):
    """BesAntiqFuncInfoDict"""
    def __init__(self):
        col_name_list = ["userid", "flow", "miningtype", "thr1", "slope", "ratio_min", "ratio_max", "thr2"]
        self.file_init_string = ""
        super(BesAntiqFuncInfoDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 1234, "flow": "12344", "miningtype": 109, \
                "thr1": 600000, "slope": 0.3, "ratio_min": 0.2, "ratio_max": 1.0, "thr2": 800000}
        self.file_path = "./data/bes_antiq_func_info_dict.txt"

class BesRemainCpaLimitDict(CommonDictFile):
    """BesRemainCpaLimitDict"""
    def __init__(self):
        col_name_list = ["userid", "cmatch", "remain_cpa", "limit_ratio"]
        self.file_init_string = ""
        super(BesRemainCpaLimitDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 1234, "cmatch": 713, "remain_cpa": 3000, "limit_ratio": 1.3}
        self.file_path = "./data/bes_remain_cpa_limit_dict.txt"

class BesInstalledRemarkDict(CommonDictFile):
    """BesInstalledRemarkDict"""
    def __init__(self):
        col_name_list = ["userid", "trans_type", "cmatch", "appsid", "roiq", "pv_limit", "installed_remark"]
        self.file_init_string = ""
        super(BesInstalledRemarkDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 1234, "trans_type": 4, "cmatch": 713, "appsid": "12344", \
                "roiq": 1000, "pv_limit": 10, "installed_remark": 1}
        self.file_path = "./data/bes_installed_remark_dict.txt"

class EffectiveInteractionTimeDict(CommonDictFile):
    """EffectiveInteractionTimeDict"""
    def __init__(self):
        col_name_list = ["id_tag", "ad_id", "flow", "miningtype", "roiq_thr", "pv_limit", "effective_time"]
        self.file_init_string = ""
        super(EffectiveInteractionTimeDict, self).__init__(col_name_list)
        self.data_dict_base = {"id_tag": 2, "ad_id": 123, "flow": "12344", "miningtype": 0, \
                "roiq_thr": 12345, "pv_limit": 10, "effective_time": 20}
        self.file_path = "./data/effective_interaction_time_dict.txt"

class EffectiveInteractionOnShowsDict(CommonDictFile):
    """EffectiveInteractionOnShowsDict"""
    def __init__(self):
        col_name_list = ["level", "unitid", "flow", "miningtype", "roiq_thr", "pv_limit", \
            "effective_time", "effective_type"]
        self.file_init_string = ""
        super(EffectiveInteractionOnShowsDict, self).__init__(col_name_list)
        self.data_dict_base = {"level": 2, "unitid": 123, "flow": "12344", "miningtype": 0, \
                "roiq_thr": 12345, "pv_limit": 10, "effective_time": 20, "effective_type": 1}
        self.file_path = "./data/effective_interaction_on_shows_dict.txt"

class BesPvBrushAdcpmBidDict(CommonDictFile):
    """BesPvBrushAdcpmBidDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "user_id", "mining_type", "pv_brush_info"]
        self.file_init_string = ""
        super(BesPvBrushAdcpmBidDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "app_sid": "123", "tu": "12344", "user_id": 0, \
                "mining_type": -2, "pv_brush_info": []}
        self.file_path = "./data/bes_pv_brush_adpcm_bid_dict.txt"

class EshowFreqCrtlCrowdsDict(CommonDictFile):
    """EshowFreqCrtlCrowdsDict"""
    def __init__(self):
        col_name_list =["md5_deviceid"]
        self.file_init_string = ""
        super(EshowFreqCrtlCrowdsDict, self).__init__(col_name_list)
        self.data_dict_base = {"md5_deviceid": "danjfanfakfa"}
        self.file_path = "./data/eshow_freq_ctrl_crowds_dict.txt"

class EshowFreqCrtlUseridWhitelist(CommonDictFile):
    """EshowFreqCrtlUseridWhitelist"""
    def __init__(self):
        col_name_list =["user_id"]
        self.file_init_string = ""
        super(EshowFreqCrtlUseridWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": "11111"}
        self.file_path = "./data/eshow_freq_ctrl_userid_whitelist.txt"

class EshowMediaGroupidDict(CommonDictFile):
    """EshowMediaGroupidDict"""
    def __init__(self):
        col_name_list =["cmatch", "app_sid", "tu", "media_groupid"]
        self.file_init_string = ""
        super(EshowMediaGroupidDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 1288, "app_sid": "1288_appsid", "tu": "1288_tu", "media_groupid": "chapin"}
        self.file_path = "./data/eshow_media_groupid_dict.txt"

class EshowFreqControlDict(CommonDictFile):
    """EshowFreqControlDict"""
    def __init__(self):
        col_name_list =["deviceid_media_groupid", "eshow_freq_cnt"]
        self.file_init_string = ""
        super(EshowFreqControlDict, self).__init__(col_name_list)
        self.data_dict_base = {"deviceid_media_groupid": "adbscsd_jili", "eshow_freq_cnt": 10}
        self.file_path = "./data/eshow_freq_control_dict.txt"

class MediaGroupidStrategyThrDict(CommonDictFile):
    """MediaGroupidStrategyThrDict"""
    def __init__(self):
        col_name_list =["media_groupid", "bid_eshow_thr", "price_eshow_thr", "adcpm_ratio_eshow_thr", \
                "mt_comp_eshow_thr", "eshow_tac_eeratio"]
        self.file_init_string = ""
        super(MediaGroupidStrategyThrDict, self).__init__(col_name_list)
        self.data_dict_base = {"media_groupid": "chapin", "bid_eshow_thr": 3, "price_eshow_thr": 4, \
                "adcpm_ratio_eshow_thr": 5, "mt_comp_eshow_thr": 10, "eshow_tac_eeratio": "[]"}
        self.file_path = "./data/media_groupid_strategy_thr_dict.txt"

class OverChargeAdcpmThrDict(CommonDictFile):
    """OverChargeAdcpmThrDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "adcpm_thr"]
        self.file_init_string = ""
        super(OverChargeAdcpmThrDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 1288, "app_sid": "1288_appsid", "tu": "1288_tu", "adcpm_thr": 10}
        self.file_path = "./data/over_charge_adcpm_thr_dict.txt"

class BesAdjustBidRatioDict(CommonDictFile):
    """BesAdjustBidRatioDict"""
    def __init__(self):
        col_name_list = ["cmatch", "key_1", "key_2", "ad_lib_src", "adjust_bid_ratio"]
        self.file_init_string = ""
        super(BesAdjustBidRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "key_1": 111, "key_2": "700_tu", "ad_lib_src": 1, \
            "adjust_bid_ratio": 1.0}
        self.file_path = "./data/bes_adjust_bid_ratio_dict.txt"

class BesAdjustAdcpmRatioDict(CommonDictFile):
    """BesAdjustAdcpmRatioDict"""
    def __init__(self):
        col_name_list = ["cmatch", "key_1", "key_2", "ad_lib_src", "adjust_adcpm_ratio"]
        self.file_init_string = ""
        super(BesAdjustAdcpmRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "key_1": 111, "key_2": "700_tu", "ad_lib_src": 1, \
            "adjust_adcpm_ratio": 1.0}
        self.file_path = "./data/bes_adjust_adcpm_ratio_dict.txt"

class BesCtrEeRatioDict(CommonDictFile):
    """BesCtrEeRatioDict"""
    def __init__(self):
        col_name_list = ["flow_type", "ctr_ee_ratio_bucket"]
        self.file_init_string = ""
        super(BesCtrEeRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"flow_type": 700, "ctr_ee_ratio_bucket": "[]"}
        self.file_path = "./data/bes_ctr_ee_ratio_dict.txt"

class OverChargeYouxuanAntouWhitelist(CommonDictFile):
    """OverChargeYouxuanAntouWhitelist"""
    def __init__(self):
        col_name_list = ["user_id"]
        self.file_init_string = ""
        super(OverChargeYouxuanAntouWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 111111}
        self.file_path = "./data/over_charge_youxuan_antou_whitelist.txt"

class OverChargeDanxuanBlacklist(CommonDictFile):
    """OverChargeDanxuanBlacklist"""
    def __init__(self):
        col_name_list = ["user_id"]
        self.file_init_string = ""
        super(OverChargeDanxuanBlacklist, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 222222}
        self.file_path = "./data/over_charge_daxuan_blacklist.txt"

class UseridTradeTagDict(CommonDictFile):
    """UseridTradeTagDict"""
    def __init__(self):
        col_name_list = ["user_id", "userid_trade_tag"]
        self.file_init_string = ""
        super(UseridTradeTagDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 222222, "userid_trade_tag": 1}
        self.file_path = "./data/userid_trade_tag_dict.txt"

class RetreatTradeAdcpmSupportDict(CommonDictFile):
    """RetreatTradeAdcpmSupportDict"""
    def __init__(self):
        col_name_list = ["app_sid", "tu", "userid_trade_tag", "retreat_trade_adcpm_support", \
            "retreat_trade_adcpm_limit"]
        self.file_init_string = ""
        super(RetreatTradeAdcpmSupportDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid": "1288sid", "tu": "1288tu", "userid_trade_tag": 1, \
            "retreat_trade_adcpm_support": 4, "retreat_trade_adcpm_limit": 2}
        self.file_path = "./data/retreat_trade_adcpm_support_dict.txt"

class EplayCpmRatioDict(CommonDictFile):
    """EplayCpmRatioDict"""
    def __init__(self):
        col_name_list = ["dim", "id", "value"]
        self.file_init_string = ""
        super(EplayCpmRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":0, "id":0, "value":0.0}
        self.file_path = "./data/eplay_cpm_ratio_dict.txt"

class PlaceAdloadCpmRatioDict(CommonDictFile):
    """PlaceAdloadCpmRatioDict"""
    def __init__(self):
        col_name_list = ["place_id", "adload_cpm_ratio"]
        self.file_init_string = ""
        super(PlaceAdloadCpmRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"place_id": "abcdefg", "adload_cpm_ratio": 1.0}
        self.file_path = "./data/place_adload_cpm_ratio_dict.txt"

class MultiFormAnchorWhitelist(CommonDictFile):
    """MultiFormAnchorWhitelist"""
    def __init__(self):
        col_name_list = ["user_id"]
        self.file_init_string = ""
        super(MultiFormAnchorWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1686}
        self.file_path = "./data/multi_form_anchor_whitelist.txt"

class BesUnifyRankQuitDict(CommonDictFile):
    """BesUnifyRankQuitDict"""
    def __init__(self):
        col_name_list =["tu", "app_sid", "bes_level", "cmatch", "multarget_pricesort_score_thr"]
        self.file_init_string = ""
        super(BesUnifyRankQuitDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu": "1288_tu", "app_sid": "1288_appsid", "bes_level": 3, \
                "cmatch": 700, "multarget_pricesort_score_thr": 1000.0}
        self.file_path = "./data/bes_unify_rank_quit_dict.txt"

class BesTuIdeaFinalWhitelist(CommonDictFile):
    """BesTuIdeaFinalWhitelist"""
    def __init__(self):
        col_name_list = ["tu", "idea_id"]
        self.file_init_string = ""
        super(BesTuIdeaFinalWhitelist, self).__init__(col_name_list)
        self.file_path = "./data/bes_tu_idea_final_whitelist.txt"

class AppsidTruncateTimeDict(CommonDictFile):
    """AppsidTruncateTimeDict"""
    def __init__(self):
        col_name_list = ["appsid", "adv_time", "base_time", "package_num"]
        self.file_init_string = ""
        super(AppsidTruncateTimeDict, self).__init__(col_name_list)
        self.file_path = "./data/appsid_truncate_time_dict.txt"

class BesAntouMvpBidLimit(CommonDictFile):
    """BesAntouMvpBidLimit"""
    def __init__(self):
        col_name_list = ["user_id", "bid_delta_limit_ratio"]
        self.file_init_string = ""
        super(BesAntouMvpBidLimit, self).__init__(col_name_list)
        self.file_path = "./data/bes_antou_mvp_bid_limit.txt"

class BesSkipMinbidFilterDict(CommonDictFile):
    """BesSkipMinbidFilterDict"""
    def __init__(self):
        col_name_list =["cmatch", "app_sid", "tu"]
        self.file_init_string = ""
        super(BesSkipMinbidFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "app_sid": "12345", "tu": "700_tu"}
        self.file_path = "./data/bes_skip_minbid_filter_dict.txt"

class BesHudongyeDict(CommonDictFile):
    """BesHudongyeDict"""
    def __init__(self):
        col_name_list =["cmatch", "app_sid", "tu"]
        self.file_init_string = ""
        super(BesHudongyeDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "app_sid": "12345", "tu": "700_tu"}
        self.file_path = "./data/bes_hudongye_dict.txt"

class BesHudongyeUserUrlDict(CommonDictFile):
    """BesHudongyeUserUrlDict"""
    def __init__(self):
        col_name_list =["user_id", "mt_id", "hudongye_url", "picture_url", "title", \
                "brand", "video_url", "hudongye_trade"]
        self.file_init_string = ""
        super(BesHudongyeUserUrlDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1111, "mt_id": 16540, \
            "hudongye_url": "https://i.zbmwl.top/activities?appKey=bf1089b001eb4c", \
            "picture_url": "https://feed-image.baidu.com//0//pic//-1248440903_1537515589_-19538072.png", \
            "title": "test_title", \
            "brand": "test_brand", \
            "video_url": "https://feed-image.baidu.com//0//pic//-1248440903_1537515589_-19538072.png", \
            "hudongye_trade":"2020"}
        self.file_path = "./data/bes_hudongye_user_url_dict.txt"


class BesJinrongBoostDict(CommonDictFile):
    """BesJinrongBoostDict"""
    def __init__(self):
        col_name_list =["tag", "cmatch", "app_sid", "tu", "userid", "target_cpm", "max_cpm_delta", \
                "max_cpm_ratio_limit"]
        self.file_init_string = ""
        super(BesJinrongBoostDict, self).__init__(col_name_list)
        self.data_dict_base = {"tag":0, "cmatch": 700, "app_sid": "12345", "tu": "700_tu", "user_id": 1111, \
            "target_cpm":100000, "max_cpm_delta":200000, "max_cpm_ratio_limit":1.0}
        self.file_path = "./data/bes_jinrong_boost_dict.txt"


class BesRtaAdjustRatioDict(CommonDictFile):
    """BesRtaAdjustRatioDict"""
    def __init__(self):
        col_name_list =["user_id", "tu", "rta_type", "rta_thr", "rta_bucket_ratio"]
        self.file_init_string = ""
        super(BesRtaAdjustRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1111, "tu": "1111", "rta_type": 1, "rta_thr": 10.00, "rta_bucket_ratio": "[]"}
        self.file_path = "./data/bes_rta_adjust_ratio_dict.txt"

class BesDianshangRtaAdjustDict(CommonDictFile):
    """BesDianshangRtaAdjustDict"""
    def __init__(self):
        col_name_list =["user_id", "tu", "rta_type", "obid_thr", "rta_bucket_bid", "rta_bucket_cpm"]
        self.file_init_string = ""
        super(BesDianshangRtaAdjustDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1111, "tu": "1111", "rta_type": 1, "obid_thr": 1000, \
                "rta_bucket_bid": "[]", "rta_bucket_cpm": "[]"}
        self.file_path = "./data/bes_dianshang_rta_adjust_dict.txt"

class BesRemarkAdjustRatioDict(CommonDictFile):
    """BesRemarkAdjustRatioDict"""
    def __init__(self):
        col_name_list =["user_id", "bes_remark_adcpm_ratio", "bes_remark_price_ratio"]
        self.file_init_string = ""
        super(BesRemarkAdjustRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1111, "bes_remark_adcpm_ratio": 0.80, "bes_remark_price_ratio": 1.20}
        self.file_path = "./data/bes_remark_adjust_ratio_dict.txt"

class BesGeneralizedFirstPriceDict(CommonDictFile):
    """BesGeneralizedFirstPriceDict"""
    def __init__(self):
        col_name_list =["cmatch", "app_sid", "tu", "cpx_price_ratio"]
        self.file_init_string = ""
        super(BesGeneralizedFirstPriceDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 710, "app_sid": "1293_appsid", "tu": "1293_tu", "cpx_price_ratio": 1.0}
        self.file_path = "./data/bes_generalized_first_price_dict.txt"

class GameCategoryDict(CommonDictFile):
    """GameCategoryDict"""
    def __init__(self):
        col_name_list = ["user_id", "game_category"]
        self.file_init_string = ""
        super(GameCategoryDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":0, "game_category":"求生游戏"}
        self.file_path = "./data/game_category_dict.txt"

class BesCacheTuCacheTruncNumDict(CommonDictFile):
    """BesCacheTuCacheTruncNumDict"""
    def __init__(self):
        col_name_list =["tu"]
        self.file_init_string = ""
        super(BesCacheTuCacheTruncNumDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu": "1288_tu"}
        self.file_path = "./data/bes_cache_tu_cacheq_trunc_num_dict.txt"

class BesUserMtBlackListDict(CommonDictFile):
    """ BesUserMtBlackListDict """
    def __init__(self):
        col_name_list =["user_id", "mt_id", "cmatch"]
        self.file_init_string = ""
        super(BesUserMtBlackListDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1, "mt_id": 1, "cmatch": 794}
        self.file_path = "./data/bes_user_mt_blacklist_dict.txt"

class BesOcpcToOcpmMulSrcDict(CommonDictFile):
    """BesOcpcToOcpmMulSrcDict"""
    def __init__(self):
        col_name_list = ["src_id", "unit_id"]
        self.file_init_string = ""
        super(BesOcpcToOcpmMulSrcDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1092, "unit_id":12345}
        self.file_path = "./data/bes_ocpc_to_ocpm_mul_src_dict.txt"

class BesOcpcToOcpmBlackListDict(CommonDictFile):
    """BesOcpcToOcpmBlackListDict"""
    def __init__(self):
        col_name_list = ["user_id", "unit_id"]
        self.file_init_string = ""
        super(BesOcpcToOcpmBlackListDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":1092, "unit_id":12345}
        self.file_path = "./data/bes_ocpc_to_ocpm_black_list_dict.txt"

class BesOcpcToOcpmMtComp(CommonDictFile):
    """BesOcpcToOcpmMtComp"""
    def __init__(self):
        col_name_list = ["cmatch", "trans_type", "userid", "mt_comp_level", "skip_persent"]
        self.file_init_string = ""
        super(BesOcpcToOcpmMtComp, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":700, "trans_type":-1, "userid":100001, "mt_comp_level":3, "skip_persent":100}
        self.file_path = "./data/bes_ocpc_to_ocpm_mt_comp.txt"

class NotificationBarTitleDict(CommonDictFile):
    """NotificationBarTitleDict"""
    def __init__(self):
        col_name_list = ["entity_id", "user_id", "app_sid", "tu", "unit_id", "cmatch", "title"]
        self.file_init_string = ""
        super(NotificationBarTitleDict, self).__init__(col_name_list)
        self.data_dict_base = {"entity_id":1, "user_id":"*", "app_sid":"*", \
            "tu":"*", "unit_id":1, "cmatch":794, "title":"test title"}
        self.file_path = "./data/notification_bar_title_dict.txt"


class QimaoBoostRatio(CommonDictFile):
    """bes_qimao_max_boost_ratio"""
    def __init__(self):
        col_name_list =["cust_id", "mining_type", "ad_cpm_top_thr_ratio"]
        self.file_init_string = ""
        super(QimaoBoostRatio, self).__init__(col_name_list)
        self.data_dict_base = {"cust_id":123, "mining_type":58, "ad_cpm_top_thr_ratio":1.0}
        self.file_path = "./data/qimao_boost_ratio.txt"


class CompetMediaDict(CommonDictFile):
    """compet_media_dict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "compet_dsp", "compet_type"]
        self.file_init_string = ""
        super(CompetMediaDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":713, "app_sid":'123', "tu":'234', "compet_dsp":2, "compet_type":3}
        self.file_path = "./data/compet_media_dict.txt"


class CompetCustDict(CommonDictFile):
    """compet_cust_dict"""
    def __init__(self):
        col_name_list = ["cust_id", "mining_type", "bid_top_thr_ratio", "roiq_thr"]
        self.file_init_string = ""
        super(CompetCustDict, self).__init__(col_name_list)
        self.data_dict_base = {"cust_id":123, "mining_type":234, "bid_top_thr_ratio":1.0, "roiq_thr":0}
        self.file_path = "./data/compet_cust_dict.txt"


class CompetMediaNewDict(CommonDictFile):
    """compet_media_new_dict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "compet_dsp", "compet_type", "bid_top_thr_ratio", "compet_fc_ratio"]
        self.file_init_string = ""
        super(CompetMediaNewDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":713, "app_sid":'123', "tu":'234', "compet_dsp":2, "compet_type":3, \
                "bid_top_thr_ratio":3.0, "compet_fc_ratio":0.6}
        self.file_path = "./data/compet_media_new_dict.txt"


class CompetCustNewDict(CommonDictFile):
    """compet_cust_new_dict"""
    def __init__(self):
        col_name_list = ["cust_id", "mining_type", "cmatch", "key_media", "roiq_thr"]
        self.file_init_string = ""
        super(CompetCustNewDict, self).__init__(col_name_list)
        self.data_dict_base = {"cust_id":123, "mining_type":234, "cmatch":713, "key_media":"123", "roiq_thr":0}
        self.file_path = "./data/compet_cust_new_dict.txt"


class BesAdxAdcpmStrategyDict(CommonDictFile):
    """bes_adx_adcpm_strategy_dict"""
    def __init__(self):
        col_name_list = ["app_sid", "tu", "userid", "event_hour", "mining_type", "flow_type", \
                "target_ratio", "min_ratio", "max_ratio", "bes_adx_adcpm_bucket"]
        self.file_init_string = ""
        super(BesAdxAdcpmStrategyDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid":"123", "tu":"123", "userid":123, "event_hour":12, "mining_type":12, \
                "flow_type":12, "target_ratio":0.6, "min_ratio":0.2, "max_ratio":4.0, "bes_adx_adcpm_bucket": "[]"}
        self.file_path = "./data/bes_adx_adcpm_strategy_dict.txt"


class BesAntouAdjustRatioDict(CommonDictFile):
    """bes_antou_adjust_ratio_dict"""
    def __init__(self):
        col_name_list = ["cmatch", "key_media", "ad_lib_src", "ad_cpm_ratio", "adv_price_ratio"]
        self.file_init_string = ""
        super(BesAntouAdjustRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":700, "key_media":"123", "ad_lib_src":1, "ad_cpm_ratio":0.1, \
                "adv_price_ratio":0.1}
        self.file_path = "./data/bes_antou_adjust_ratio_dict.txt"

class BesOcpcToOcpmMediaDict(CommonDictFile):
    """bes_ocpc_to_ocpm_media_dict"""
    def __init__(self):
        col_name_list =["cmatch", "app_sid", "tu"]
        self.file_init_string = ""
        super(BesOcpcToOcpmMediaDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 777, "app_sid": '111', "tu": '222'}
        self.file_path = "./data/bes_ocpc_to_ocpm_media_dict.txt"

class BesYaoBlacklistDict(CommonDictFile):
    """yao"""
    def __init__(self):
        col_name_list =["user_id"]
        self.file_init_string = ""
        super(BesYaoBlacklistDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":11111}
        self.file_path = "./data/bes_yao_blacklist_dict.txt"

class BesHdChapingUseridDict(CommonDictFile):
    """BesHdChapingUseridDict"""
    def __init__(self):
        col_name_list =["userid"]
        self.file_init_string = ""
        super(BesHdChapingUseridDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid":11111}
        self.file_path = "./data/bes_hd_chaping_userid_dict.txt"

class BesEncouragePicsAdcpmDict(CommonDictFile):
    """BesEncouragePicsAdcpmDict"""
    def __init__(self):
        col_name_list =["cmatch", "tu", "total_adcpm_ratio", "pics_adcpm_ratio_vec"]
        self.file_init_string = ""
        super(BesEncouragePicsAdcpmDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 794, "tu": "1408_tu", \
                "total_adcpm_ratio": 1.0, "pics_adcpm_ratio_vec": "[]"}
        self.file_path = "./data/bes_encourage_pics_adcpm_dict.txt"

class WechatModeDict(CommonDictFile):
    """wechat mode"""
    def __init__(self):
        col_name_list = ["user_id", "mode"]
        self.file_init_string = ""
        super(WechatModeDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":142857, "mode":0}
        self.file_path = "./data/wechat_mode_dict.txt"

class WechatSkipModeDict(CommonDictFile):
    """wechat skip mode"""
    def __init__(self):
        col_name_list = ["cmatch", "appsid", "tu", "tu_type"]
        self.file_init_string = ""
        super(WechatSkipModeDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":1, "appsid":"1", "tu":"1", "tu_type":1}
        self.file_path = "./data/wechat_skip_mode_dict.txt"

class BesEplayTopUserWhiteListDict(CommonDictFile):
    """wechat mode"""
    def __init__(self):
        col_name_list = ["entityid", "userid", "unitid"]
        self.file_init_string = ""
        super(BesEplayTopUserWhiteListDict, self).__init__(col_name_list)
        self.data_dict_base = {"entityid":1, "userid":1, "unitid":1}
        self.file_path = "./data/bes_eplay_top_user_whitelist_dict.txt"


class AppsidCrowdTag(CommonDictFile):
    """AppsidCrowdTag"""
    def __init__(self):
        col_name_list = ["app_sid", "device_id", "tag"]
        self.file_init_string = ""
        super(AppsidCrowdTag, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid":"test", "device_id":"test", "tag":1}
        self.file_path = "./data/appsid_crowd_tag.txt"


class AppsidCrowdBid(CommonDictFile):
    """AppsidCrowdBid"""
    def __init__(self):
        col_name_list = ["app_sid", "budget_tag", "crowd_tag", "bid_ratio", "bid_delta"]
        self.file_init_string = ""
        super(AppsidCrowdBid, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid":"test", "budget_tag":12345, "crowd_tag":1, "bid_ratio":1.0, "bid_delta":1}
        self.file_path = "./data/appsid_crowd_bid.txt"


class AppsidCrowdBidNew(CommonDictFile):
    """AppsidCrowdBidNew"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "budget_tag", "crowd_tag", "bid_ratio", "bid_delta"]
        self.file_init_string = ""
        super(AppsidCrowdBidNew, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":0, "app_sid":"test", "tu": "*",
                "budget_tag":12345, "crowd_tag":1, "bid_ratio":1.0, "bid_delta":1}
        self.file_path = "./data/appsid_crowd_bid_new.txt"


class BuySellUseridTag(CommonDictFile):
    """BuySellUseridTag"""
    def __init__(self):
        col_name_list = ["user_id", "tag"]
        self.file_init_string = ""
        super(BuySellUseridTag, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":12345, "tag":1}
        self.file_path = "./data/buy_sell_userid_tag.txt"


class BesSkipDeepThrMiningtypeDict(CommonDictFile):
    """BesSkipDeepThrMiningtypeDict"""
    def __init__(self):
        col_name_list = ["user_id", "miningtype", "app_sid", "tu"]
        self.file_init_string = ""
        super(BesSkipDeepThrMiningtypeDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":123123, "miningtye":111, "app_sid":"test", "tu":"test"}
        self.file_path = "./data/bes_skip_deepthr_miningtype_dict.txt"


class AppsidPayCategorizeDict(CommonDictFile):
    """AppsidPayCategorizeDict"""
    def __init__(self):
        col_name_list =["app_sid", "medium_category", "sub_medium_category", "is_earning_online"]
        self.file_init_string = ""
        super(AppsidPayCategorizeDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid": "ffb03d11", "medium_category": 0, \
                "sub_medium_category": 1, "is_earning_online": 1}


class BuySellBudgetTag(CommonDictFile):
    """BuySellBudgetTag"""
    def __init__(self):
        col_name_list = ["user_tag", "f_type", "trans_type", "tag"]
        self.file_init_string = ""
        super(BuySellBudgetTag, self).__init__(col_name_list)
        self.data_dict_base = {"user_tag":0, "f_type":4, "trans_type":0, "tag":1}
        self.file_path = "./data/buy_sell_budget_tag.txt"


class UserTagDeviceidBlacklist(CommonDictFile):
    """UserTagDeviceidBlacklist"""
    def __init__(self):
        col_name_list = ["user_tag", "device_id"]
        self.file_init_string = ""
        super(UserTagDeviceidBlacklist, self).__init__(col_name_list)
        self.data_dict_base = {"user_tag":0, "device_id":"aaa"}
        self.file_path = "./data/user_tag_deviceid_blacklist.txt"

class UserTagDeviceidBlacklistSmall(CommonDictFile):
    """UserTagDeviceidBlacklistSmall"""
    def __init__(self):
        col_name_list = ["user_tag", "device_id"]
        self.file_init_string = ""
        super(UserTagDeviceidBlacklistSmall, self).__init__(col_name_list)
        self.data_dict_base = {"user_tag":0, "device_id":"aaa"}
        self.file_path = "./data/user_tag_deviceid_blacklist_small.txt"

class BesEplayDeepqWhiteListDict(CommonDictFile):
    """BesEplayDeepqWhiteListDict"""
    def __init__(self):
        col_name_list = ["src_id", "entityid", "userid", "unitid"]
        self.file_init_string = ""
        super(BesEplayDeepqWhiteListDict, self).__init__(col_name_list)
        self.data_dict_base = {"src_id":1251, "entityid":1, "userid":1, "unitid":1}
        self.file_path = "./data/bes_eplay_deepq_whitelist_dict.txt"

class ZhitouMediaBlacklist(CommonDictFile):
    """ZhitouMediaBlacklist"""
    def __init__(self):
        col_name_list = ["cmatch", "appsid", "tu", "userid", "mode", "brands"]
        self.file_init_string = ""
        super(ZhitouMediaBlacklist, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":0, "appsid":"*", "tu":"*", "userid":0, "mode":0, "brands":"[\t]"}
        self.file_path = "./data/zhitou_media_blacklist.txt"

class BuySellBudgetBlacklist(CommonDictFile):
    """BuySellBudgetBlacklist"""
    def __init__(self):
        col_name_list = ["cmatch", "budget_tag"]
        self.file_init_string = ""
        super(BuySellBudgetBlacklist, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":1, "budget_tag":2}
        self.file_path = "./data/buy_sell_budget_blacklist.txt"

class DevicePricesDict(CommonDictFile):
    """DevicePricesDict"""
    def __init__(self):
        col_name_list =["device_model", "selling_price", "current_price", "selling_timestamp"]
        self.file_init_string = ""
        super(DevicePricesDict, self).__init__(col_name_list)
        self.data_dict_base = {"device_model": "HUAWEI-MED-AL20", "selling_price": 3, \
                               "current_price": 1, "selling_timestamp": 1564588800}
        self.file_path = "./data/bes_brand_dict.txt"

class OneClickLiftChargeDistributionDict(CommonDictFile):
    """OneClickLiftChargeDistributionDict"""
    def __init__(self):
        col_name_list = ["hour", "minute", "entity_id", "charge"]
        self.file_init_string = ""
        super(OneClickLiftChargeDistributionDict, self).__init__(col_name_list)
        self.data_dict_base = {"hour":"01", "minute":"00", "entity_id":"123", "charge":"1000"}
        self.file_path = "./data/one_click_lift_charge_distribution_dict.txt"

class OneClickLiftPidHyperparameterDict(CommonDictFile):
    """one_click_lift_pid_hyperparameter_dict"""
    def __init__(self):
        col_name_list = ["id", "kp", "ki", "kd"]
        self.file_init_string = ""
        super(OneClickLiftPidHyperparameterDict, self).__init__(col_name_list)
        self.data_dict_base = {"id":0, "kp":1.0, "ki":0.1, "kd":0.01}
        self.file_path = "./data/one_click_lift_pid_hyperparameter_dict.txt"

class OneClickLiftTuUseridSupportRatioDict(CommonDictFile):
    """one_click_lift_tu_userid_support_ratio_dict"""
    def __init__(self):
        col_name_list = ["tu", "cmatch", "userid", "ratio"]
        self.file_init_string = ""
        super(OneClickLiftTuUseridSupportRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"tu_123", "cmatch":672, "userid":123, "ratio":2.0}
        self.file_path = "./data/one_click_lift_tu_userid_support_ratio_dict.txt"

class OneClickLiftUserMaxSupportRatioDict(CommonDictFile):
    """one_click_lift_user_max_support_ratio_dict"""
    def __init__(self):
        col_name_list = ["entity_id", "userid", "planid", "ratio"]
        self.file_init_string = ""
        super(OneClickLiftUserMaxSupportRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"entity_id":100001, "userid":10001, "planid":123456768, "ratio":2.0}
        self.file_path = "./data/one_click_lift_user_max_support_ratio_dict.txt"

class OneClickInheritPlanMaxConsumeDict(CommonDictFile):
    """one_click_inherit_plan_max_consume_dict"""
    def __init__(self):
        col_name_list = ["dim", "adid", "trans_type", "p_conv", "p_deep_conv", "max_comsume"]
        self.file_init_string = ""
        super(OneClickInheritPlanMaxConsumeDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "adid":0, "trans_type":"*", "p_conv":20, "p_deep_conv":4, "max_comsume":100000}
        self.file_path = "./data/one_click_inherit_plan_max_consume_dict.txt"

class OneClickInheritCtrqBlackDict(CommonDictFile):
    """one_click_inherit_ctrq_black_dict"""
    def __init__(self):
        col_name_list = ["dim", "id", "is_black"]
        self.file_init_string = ""
        super(OneClickInheritCtrqBlackDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim":1, "id":672, "is_black":1}
        self.file_path = "./data/one_click_inherit_ctrq_black_dict.txt"

class TuUseridToNewtuDict(CommonDictFile):
    """tu_userid_to_newtu_dict"""
    def __init__(self):
        col_name_list = ["tu", "userid", "mapping_tu", "mapping_appsid"]
        self.file_init_string = ""
        super(TuUseridToNewtuDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"tu_123", "userid":123, "mapping_tu":"tu_333", "mapping_appsid":"appsid_333"}
        self.file_path = "./data/tu_userid_to_newtu_dict.txt"

class AigcProductTitleDict(CommonDictFile):
    """aigc_product_title_dict"""
    def __init__(self):
        col_name_list = ["product_id", "com_idea_id", "aigc_title_weight"]
        self.file_init_string = ""
        super(AigcProductTitleDict, self).__init__(col_name_list)
        self.data_dict_base = {"product_id":"123", "com_idea_id":0, "aigc_title_weight":"[\t\"title_123\"\t1.0\t]"}
        self.file_path = "./data/aigc_product_title_dict.txt"

class BuySellUidTag(CommonDictFile):
    """BuySellUidTag"""
    def __init__(self):
        col_name_list = ["dim_key", "uid", "tag"]
        self.file_init_string = ""
        super(BuySellUidTag, self).__init__(col_name_list)
        self.data_dict_base = {"dim_key":0, "uid":0, "tag":1}
        self.file_path = "./data/buy_sell_uid_tag.txt"

class BuySellCrowdMiningType(CommonDictFile):
    """BuySellCrowdMiningType"""
    def __init__(self):
        col_name_list = ["crowd_tag", "mining_type"]
        self.file_init_string = ""
        super(BuySellCrowdMiningType, self).__init__(col_name_list)
        self.data_dict_base = {"crowd_tag":1011, "tag":1027}
        self.file_path = "./data/buy_sell_crowd_mining_type.txt"


class BesTuUserAdcpmDividBarrelDict(CommonDictFile):
    """BesTuUserAdcpmDividBarrelDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "adv_id", "mining_type",
        "high_level", "adcpm_divid_info"]
        self.file_init_string = ""
        super(BesTuUserAdcpmDividBarrelDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":123, "app_sid":"123", "tu":"123", "adv_id":123,
        "mining_type":0, "high_level":0, "adcpm_divid_info": "[]"}
        self.file_path = "./data/bes_tu_user_adcpmdividbarrel_dict.txt"


class BesMediaAccelerateFlowControlDict(CommonDictFile):
    """BesMediaAccelerateFlowControlDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "flow_control_ratio", "flow_control_bucket_ratio"]
        self.file_init_string = ""
        super(BesMediaAccelerateFlowControlDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":123, "app_sid":"123", "tu":"123", "flow_control_ratio":1.0,
            "flow_control_bucket_ratio":1.0}
        self.file_path = "./data/bes_media_accelerate_flow_control_dict.txt"


class BesMediaAccelerateColdboostDict(CommonDictFile):
    """BesMediaAccelerateColdboostDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "trans_type",
            "mining_type", "entity_id_new", "user_id", "target_cpm", "upper_limit"]
        self.file_init_string = ""
        super(BesMediaAccelerateColdboostDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":123, "app_sid":"123", "tu":"123", "trans_type":0,
            "miningtype":-1, "entity_id_new":0, "user_id":0, "target_cpm":20, "upper_limit":100.0}
        self.file_path = "./data/bes_media_accelerate_coldboost_dict.txt"


class BesMediaAccelerateColdboostBucketDict(CommonDictFile):
    """BesMediaAccelerateColdboostBucketDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "trans_type",
            "mining_type", "entity_id_new", "user_id", "upper_limit", "bucket_type", "bucket_target_cpm"]
        self.file_init_string = ""
        super(BesMediaAccelerateColdboostBucketDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":123, "app_sid":"123", "tu":"123", "trans_type":0,
            "miningtype":-1, "entity_id_new":0, "user_id":0, "upper_limit":100.0, "bucket_type":1,
            "bucket_target_cpm": "[]"}
        self.file_path = "./data/bes_media_accelerate_coldboost_bucket_dict.txt"


class BesCompetVivoDict(CommonDictFile):
    """BesCompetVivoDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "cust_id", "mining_type", "high_level", "bes_compet_vivo_bucket"]
        self.file_init_string = ""
        super(BesCompetVivoDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":123, "app_sid":"123", "tu":"123", "cust_id":123, \
                "mining_type":12, "high_level":3, "bes_compet_vivo_bucket": "[]"}
        self.file_path = "./data/bes_compet_vivo_dict.txt"

class BesHuaweiSugDict(CommonDictFile):
    """BesHuaweiSugDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "cust_id", "mining_type", "bes_huawei_sug_bucket"]
        self.file_init_string = ""
        super(BesHuaweiSugDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":123, "app_sid":"123", "tu":"123", "cust_id":123, \
                "mining_type":12, "bes_huawei_sug_bucket": "[]"}
        self.file_path = "./data/bes_huawei_sug_dict.txt"

class BesOVCompetDict(CommonDictFile):
    """BesOVCompetDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "cust_id", "mining_type", "high_level", "bes_ov_compet_bucket"]
        self.file_init_string = ""
        super(BesOVCompetDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":123, "app_sid":"123", "tu":"123", "cust_id":123, \
                "mining_type":12, "high_level":3, "bes_ov_compet_bucket": "[]"}
        self.file_path = "./data/bes_ov_compet_dict.txt"

class BesHuaweiCompetDict(CommonDictFile):
    """BesHuaweiCompetDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "cust_id", "mining_type", "bes_huawei_compet_bucket"]
        self.file_init_string = ""
        super(BesHuaweiCompetDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":123, "app_sid":"123", "tu":"123", "cust_id":123, \
                "mining_type":12, "bes_huawei_compet_bucket": "[]"}
        self.file_path = "./data/bes_huawei_compet_dict.txt"

class BesYaoLottieDict(CommonDictFile):
    """BesYaoLottieDict"""
    def __init__(self):
        col_name_list = ["user_id", "shake_lottie", "shake_text"]
        self.file_init_string = ""
        super(BesYaoLottieDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":123,
                "shake_lottie":"https://mobads-pre-config.cdn",
                "shake_text":"京东618"}
        self.file_path = "./data/bes_yao_lottie_dict.txt"

class BesUseridYouhuiLottieDict(CommonDictFile):
    """BesUseridYouhuiLottieDict"""
    def __init__(self):
        col_name_list = ["user_id", "youhui_text", "youhui_lottie_url", "youhui_image_url"]
        self.file_init_string = ""
        super(BesUseridYouhuiLottieDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":123,
                "youhui_text":"满1000减50",
                "youhui_lottie_url":"https://mobads-pre-config.cdn.1",
                "youhui_image_url":"https://mobads-pre-config.cdn.2"}
        self.file_path = "./data/bes_userid_youhui_lottie_dict.txt"

class BesUseridLottieParamsDict(CommonDictFile):
    """BesUseridLottieParamsDict"""
    def __init__(self):
        col_name_list = ["user_id", "params_key", "params_value", "params_value_list"]
        self.file_init_string = ""
        super(BesUseridLottieParamsDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":123,
                "params_key":"coupon_float_card_flag",
                "params_value":"@@",
                "params_value_list":"2"}
        self.file_path = "./data/bes_userid_lottie_params_dict.txt"

class BesAntouAdjustWhiteDict(CommonDictFile):
    """BesAntouAdjustWhiteDict"""
    def __init__(self):
        col_name_list = ["user_id"]
        self.file_init_string = ""
        super(BesAntouAdjustWhiteDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":123}
        self.file_path = "./data/bes_antou_adjust_white_dict.txt"


class BesCompetShuaciDict(CommonDictFile):
    """BesCompetShuaciDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "bes_compet_shuaci_bucket"]
        self.file_init_string = ""
        super(BesCompetShuaciDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":123, "app_sid":"123", "tu":"123", "bes_compet_shuaci_bucket":"[]"}
        self.file_path = "./data/bes_compet_shuaci_dict.txt"


class CompetMediaNewDictV2(CommonDictFile):
    """CompetMediaNewDictV2"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "compet_shuaci_level", "compet_dsp", "compet_type", \
                "bid_top_thr_ratio", "compet_fc_ratio"]
        self.file_init_string = ""
        super(CompetMediaNewDictV2, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":713, "app_sid":'123', "tu":'234', "compet_shuaci_level":0, \
                "compet_dsp":2, "compet_type":3, "bid_top_thr_ratio":3.0, "compet_fc_ratio":0.6}
        self.file_path = "./data/compet_media_new_dict_v2.txt"


class PersuitUseridWhitelist(CommonDictFile):
    """PersuitUseridWhitelist"""
    def __init__(self):
        col_name_list = ["user_id", "cmatch", "app_sid", "tu", "mt_comp_level"]
        self.file_init_string = ""
        super(PersuitUseridWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":1, "cmatch":713, "app_sid":'123', "tu":'234', "mt_comp_level":1}
        self.file_path = "./data/persuit_userid_whitelist.txt"


class AppsidCrowdAdcpmMode(CommonDictFile):
    """AppsidCrowdAdcpmMode"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "t_adcpm", "mode", "t_max_adcpm"]
        self.file_init_string = ""
        super(AppsidCrowdAdcpmMode, self).__init__(col_name_list)
        self.file_path = "./data/appsid_crowd_adcpm_mode.txt"

class BuySellCustTag(CommonDictFile):
    """BuySellCustTag"""
    def __init__(self):
        col_name_list = ["user_id", "f_type", "trans_type", "bid_flag", "tag"]
        self.file_init_string = ""
        super(BuySellCustTag, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1, "f_type": 0, "trans_type": 0, "bid_flag": 0, "tag": 0}
        self.file_path = "./data/buy_sell_cust_tag.txt"

class AppsidCrowdAdcpmNew(CommonDictFile):
    """AppsidCrowdAdcpmNew"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "crowd_tag", "cust_tag", "adcpm_thr",
                "adcpm_ratio", "adcpm_delta", "max_ratio"]
        self.file_init_string = ""
        super(AppsidCrowdAdcpmNew, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 0, "app_sid": "*", "tu": "*", "crowd_tag": 1, "cust_tag": 2, "adcpm_thr": 1,
                "adcpm_ratio": 1, "adcpm_delta": 2, "max_ratio": 1}
        self.file_path = "./data/appsid_crowd_adcpm_new.txt"

class MarketComponentWhitelist(CommonDictFile):
    """MarketComponentWhitelist"""
    def __init__(self):
        col_name_list = ["cmatch", "userid", "mode", "value", "text_mode"]
        self.file_init_string = ""
        super(MarketComponentWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 0, "userid":0, "mode":0, "value":0.1, "text_mode":"1|1|1|1"}
        self.file_path = "./data/market_component_whitelist.txt"
class DynamicComponentDictNew(CommonDictFile):
    """DynamicComponentDictNew"""
    def __init__(self):
        col_name_list = ["cmatch", "appsid", "crowd_tag", "adv_key", "value_list"]
        self.file_init_string = ""
        super(DynamicComponentDictNew, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":0, "appsid":"*", "crowd_tag":0, "adv_key":0,
                "value_list":"[\t]"}
        self.file_path = "./data/dynamic_component_dict_new.txt"

class BidByAgeDict(CommonDictFile):
    """BidByAgeDict"""
    def __init__(self):
        col_name_list = ["user_id", "age_tag", "cmatch", "app_sid", "tu", "bid_ratio"]
        self.file_init_string = ""
        super(BidByAgeDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1, "age_tag": 0, "cmatch": 0, "app_sid": "*",
                "tu": "*", "bid_ratio": 1.0}
        self.file_path = "./data/bid_by_age_dict.txt"

class BidByRegionDict(CommonDictFile):
    """BidByRegionDict"""
    def __init__(self):
        col_name_list = ["user_id", "type_tag", "cmatch", "app_sid", "tu", "pid", "bid_ratio"]
        self.file_init_string = ""
        super(BidByRegionDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1, "type_tag": 0, "cmatch": 0, "app_sid": "*",
                "tu": "*", "pid":1, "bid_ratio": 1.0}
        self.file_path = "./data/bid_by_region_dict.txt"

class BidByRegionOperatorDict(CommonDictFile):
    """BidByRegionDict"""
    def __init__(self):
        col_name_list = ["user_id", "type_tag", "cmatch", \
            "app_sid", "tu", "pid", "bes_operator", "bid_ratio", "bid_delta"]
        self.file_init_string = ""
        super(BidByRegionOperatorDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1, "type_tag": 0, "cmatch": 0, "app_sid": "*",
                "tu": "*", "pid":1, "bes_operator":1, "bid_ratio": 1.0, "bid_delta":0}
        self.file_path = "./data/bid_by_region_operator_dict.txt"


class BesJinrongAdcpmLimitDict(CommonDictFile):
    """BesJinrongAdcpmLimitDict"""
    def __init__(self):
        col_name_list = ["user_id", "cmatch", "app_sid", "tu", "min_adcpm", "max_adcpm"]
        self.file_init_string = ""
        super(BesJinrongAdcpmLimitDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1, "cmatch": 0, "app_sid": "*", "tu": "*",
            "min_adcpm": 1000000, "max_adcpm": 200000000}
        self.file_path = "./data/bes_jinrong_adcpm_limit_dict.txt"

class BesUseridTuRoiqFilterDict(CommonDictFile):
    """BesUseridTuRoiqFilterDict"""
    def __init__(self):
        col_name_list = ["user_id", "cmatch", "app_sid", "tu", "roiq_thr"]
        self.file_init_string = ""
        super(BesUseridTuRoiqFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1, "cmatch": 0, "app_sid": "*", "tu": "*",
            "roiq_thr": 100}
        self.file_path = "./data/bes_userid_tu_roiq_filter_dict.txt"

class MarketComponentText(CommonDictFile):
    """MarketComponentText"""
    def __init__(self):
        col_name_list = ["index", "texts"]
        self.file_init_string = ""
        super(MarketComponentText, self).__init__(col_name_list)
        self.data_dict_base = {"index":1, "texts":"[\tafsfa\t]"}
        self.file_path = "./data/market_component_text.txt"

class MinCpmCheckDict(CommonDictFile):
    """MinCpmCheckDict"""
    def __init__(self):
        col_name_list = ["layer", "mode", "ratio"]
        self.file_init_string = ""
        super(MinCpmCheckDict, self).__init__(col_name_list)
        self.data_dict_base = {"layer":1, "mode":1, "ratio":1.0}
        self.file_path = "./data/min_cpm_check_dict.txt"

class BesTuMtShowProbDict(CommonDictFile):
    """BesTuMtShowProbDict"""
    def __init__(self):
        col_name_list = ["tu", "prob"]
        self.file_init_string = ""
        super(BesTuMtShowProbDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":1, "prob":20}
        self.file_path = "./data/bes_tu_mt_show_prob_dict.txt"

class BuySellRedisInfo(CommonDictFile):
    """BuySellRedisInfo"""
    def __init__(self):
        col_name_list = ["appsid", "device_id_bits", "redis_infos"]
        self.file_init_string = ""
        super(BuySellRedisInfo, self).__init__(col_name_list)
        self.data_dict_base = {"appsid":"aaa", "device_id_bits":31, "redis_infos":"[\t]"}
        self.file_path = "./data/buy_sell_redis_info.txt"

class BuySellBaseinfo(CommonDictFile):
    """BuySellBaseinfo"""
    def __init__(self):
        col_name_list = ["userid", "appsid"]
        self.file_init_string = ""
        super(BuySellBaseinfo, self).__init__(col_name_list)
        self.data_dict_base = {"userid":1111, "appsid":"aaaa"}
        self.file_path = "./data/buy_sell_baseinfo.txt"

class BesAdvChannelDict(CommonDictFile):
    """BesAdvChannelDict"""
    def __init__(self):
        col_name_list = ["src_id", "app_sid", "tu", "user_id", "plan_id", "attribution", "apk_channel_id"]
        self.file_init_string = ""
        super(BesAdvChannelDict, self).__init__(col_name_list)
        self.file_path = "./data/bes_adv_channel_dict.txt"

class BrandApkSizeDict(CommonDictFile):
    """BrandApkSizeDict"""
    def __init__(self):
        col_name_list = ["apk_name", "app_store_id", "apk_size"]
        self.file_init_string = ""
        super(BrandApkSizeDict, self).__init__(col_name_list)
        self.file_path = "./data/brand_apk_size_dict.txt"

class BesJimuyuUrlDict(CommonDictFile):
    """BesJimuyuUrlDict"""
    def __init__(self):
        col_name_list = ["apk_name", "doc_id", "user_id", "jimuyu_url"]
        self.file_init_string = ""
        super(BesJimuyuUrlDict, self).__init__(col_name_list)
        self.file_path = "./data/bes_jimuyu_url_dict.txt"

class BesMediaUrlFlowControlDict(CommonDictFile):
    """BesMediaUrlFlowControlDict"""
    def __init__(self):
        col_name_list = ["cmatch", "app_sid", "tu", "flow_control"]
        self.file_init_string = ""
        super(BesMediaUrlFlowControlDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":123, "app_sid":"123", "tu":"123", "flow_control":1}
        self.file_path = "./data/bes_media_url_flow_control_dict.txt"

class TuUserProgSupportRatioDict(CommonDictFile):
    """BuySellBaseinfo"""
    def __init__(self):
        col_name_list = ["tu", "cmatch", "userid", "unitid", "ratio"]
        self.file_init_string = ""
        super(TuUserProgSupportRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu":"tmp_tu", "cmatch":672, "userid":1111, "unitid":1111, "ratio":1.0}
        self.file_path = "./data/tu_user_prog_support_ratio_dict.txt"

class DirtyDeviceID(CommonDictFile):
    """DirtyDeviceID"""
    def __init__(self):
        col_name_list = ["device_id", "tag"]
        self.file_init_string = ""
        super(DirtyDeviceID, self).__init__(col_name_list)
        self.data_dict_base = {"device_id":"111", "tag":1}
        self.file_path = "./data/dirty_device_id.txt"

class AppsidProperty(CommonDictFile):
    """AppsidProperty"""
    def __init__(self):
        col_name_list = ["appsid", "trade1", "trade2", "if_wangzhuan"]
        self.file_init_string = ""
        super(AppsidProperty, self).__init__(col_name_list)
        self.data_dict_base = {"appsid":"1", "trade1":"1", "trade2":"1", "if_wangzhuan":1}
        self.file_path = "./data/appsid_property.txt"

class AntouEntityFilterDict(CommonDictFile):
    """AntouEntityFilterDict"""
    def __init__(self):
        col_name_list = ["entity_id_new"]
        self.file_init_string = ""
        super(AntouEntityFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"entity_id_new":1}
        self.file_path = "./data/antou_entity_filter_dict.txt"

class AntouUseridFilterDict(CommonDictFile):
    """AntouUseridFilterDict"""
    def __init__(self):
        col_name_list = ["user_id"]
        self.file_init_string = ""
        super(AntouUseridFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id":1}
        self.file_path = "./data/antou_userid_filter_dict.txt"

class AntouFreqControlWithRedisNew(CommonDictFile):
    """AntouFreqControlWithRedisNew"""
    def __init__(self):
        col_name_list = ["cmatch", "f_type", "crowd_tag", "userid", "trans_type", "ttl", "value"]
        self.file_init_string = ""
        super(AntouFreqControlWithRedisNew, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":12, "f_type":1, "crowd_tag":1, "userid":0, "trans_type":0, "ttl":1, "value":1}
        self.file_path = "./data/antou_freq_control_with_redis_new.txt"


class BesMiningTypeBranchDict(CommonDictFile):
    """BesMiningTypeBranchDict"""
    def __init__(self):
        col_name_list =["mining_type", "trigger_level"]
        self.file_init_string = ""
        super(BesMiningTypeBranchDict, self).__init__(col_name_list)
        self.data_dict_base = {"mining_type": 109, "trigger_level": 3}
        self.file_path = "./data/bes_mining_type_branch_dict.txt"


class BesCompetPriceDict(CommonDictFile):
    """BesCompetPriceDict"""
    def __init__(self):
        col_name_list =["cmatch", "app_sid", "tu", "compet_dsp", "user_id", "compet_level_info"]
        self.file_init_string = ""
        super(BesCompetPriceDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":672, "app_sid": "*", "tu": "*", "compet_dsp": 1, "user_id": 111, \
                 "compet_level_info": "[]"}
        self.file_path = "./data/bes_compet_price_dict.txt"


class IapMediaInfo(CommonDictFile):
    """IapMediaInfo"""
    def __init__(self):
        col_name_list =["cmatch", "app_sid", "tu", "media_level", "skip_minbid_level",
                "bid_ratio", "bid_ratio_k", "bid_ratio_b", "bid_ratio_max"]
        self.file_init_string = ""
        super(IapMediaInfo, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch":672, "app_sid": "*", "tu": "*", "media_level":0, "skip_minbid_level":0,
                "bid_ratio":0, "bid_ratio_k":0, "bid_ratio_b":0, "bid_ratio_max":0}
        self.file_path = "./data/iap_media_info.txt"

class IapUseridInfo(CommonDictFile):
    """IapUseridInfo"""
    def __init__(self):
        col_name_list =["userid", "planid", "iap_trade", "iap_level"]
        self.file_init_string = ""
        super(IapUseridInfo, self).__init__(col_name_list)
        self.data_dict_base = {"userid":0, "planid":0, "iap_trade":0, "iap_level":0}
        self.file_path = "./data/iap_userid_info.txt"

class IapVoteDict(CommonDictFile):
    """IapVoteDict"""
    def __init__(self):
        col_name_list =["media_level", "user_trade", "user_level", "mining_type", "weight"]
        self.file_init_string = ""
        super(IapVoteDict, self).__init__(col_name_list)
        self.data_dict_base = {"media_level":0, "user_trade":0, "user_level":0, "mining_type":0, "weight":0}
        self.file_path = "./data/iap_vote_dict.txt"


class AntouMediaAdvFilterDict(CommonDictFile):
    """AntouMediaAdvFilterDict"""
    def __init__(self):
        col_name_list =["media_adv_dim", "media_key", "ftype", "adv_key"]
        self.file_init_string = ""
        super(AntouMediaAdvFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"media_adv_dim": 2, "media_key": "abadc162", "ftype": 1, "adv_key": 4}
        self.file_path = "./data/antou_media_adv_filter_dict.txt"



class BesRealtimeQueryWhiteListDict(CommonDictFile):
    """bes_ocpc_to_ocpm_media_dict"""
    def __init__(self):
        col_name_list =["cmatch", "app_sid", "tu"]
        self.file_init_string = ""
        super(BesRealtimeQueryWhiteListDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 777, "app_sid": '111', "tu": '222'}
        self.file_path = "./data/bes_realtime_query_whitelist.txt"


class PvEeRatioDict(CommonDictFile):
    """pv_ee_ratio_dict"""
    def __init__(self):
        col_name_list =["cmatch", "app_sid", "tu", "pv_ee_ratio"]
        self.file_init_string = ""
        super(PvEeRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 777, "app_sid": '111', "tu": '222', "pv_ee_ratio": 0.9}
        self.file_path = "./data/pv_ee_ratio_dict.txt"


class WeakSupportBidRatioDict(CommonDictFile):
    """weak_support_bid_ratio_dict"""
    def __init__(self):
        col_name_list =["mining_type", "user_id", "bid_ratio"]
        self.file_init_string = ""
        super(WeakSupportBidRatioDict, self).__init__(col_name_list)
        self.data_dict_base = {"mining_type": 234, "user_id": 24177428, "bid_ratio": 1.1}
        self.file_path = "./data/weak_support_bid_ratio_dict.txt"

class WechatFieldAppend(CommonDictFile):
    """wechat_field_append.txt"""
    def __init__(self):
        col_name_list =["userid", "ideaid", "hostid", "pagepath", "version", "name"]
        self.file_init_string = ""
        super(WechatFieldAppend, self).__init__(col_name_list)
        self.file_path = "./data/wechat_field_append.txt"

class MonitorUrlBlackList(CommonDictFile):
    """MonitorUrlBlackList"""
    def __init__(self):
        col_name_list = ["type", "value", "addition"]
        self.file_init_string = ""
        super(MonitorUrlBlackList, self).__init__(col_name_list)
        self.data_dict_base = {"type": 0, "value": 10, "addition": ""}
        self.file_path = "./data/monitor_url_black_list.txt"

class RemarketHierarchyTriggerDict(CommonDictFile):
    """remarket_hierarchy_trigger_dict.txt"""
    def __init__(self):
        col_name_list =["deviceid", "remarked_sinals"]
        self.file_init_string = ""
        super(RemarketHierarchyTriggerDict, self).__init__(col_name_list)
        self.data_dict_base = {"deviceid": 'adgf3254', "remarked_sinals": '[\t]'}
        self.file_path = "./data/remarket_hierarchy_trigger_dict.txt"


class BesClickFreqThrDict(CommonDictFile):
    """BesClickFreqThrDict"""
    def __init__(self):
        col_name_list = ["entity_id", "click_thr"]
        self.file_init_string = ""
        super(BesClickFreqThrDict, self).__init__(col_name_list)
        self.data_dict_base = {"entity_id":1234, "click_thr":10}
        self.file_path = "./data/bes_click_freq_thr_dict.txt"


class BesWinqSupportDict(CommonDictFile):
    """bes_winq_support_dict"""
    def __init__(self):
        col_name_list =["dim", "adv_key", "media_key", "boost_winq_info"]
        self.file_init_string = ""
        super(BesWinqSupportDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim": 1, "adv_key": "*", "media_key": "1288_tu", "boost_winq_info":"[]"}
        self.file_path = "./data/bes_winq_support_dict.txt"


class BesMaxbidTargetEcpmDict(CommonDictFile):
    """bes_max_bid_target_ecpm_dict"""
    def __init__(self):
        col_name_list =["user_id", "media_key", "maxbid", "target_ecpm", "ee_fc_ratio_min"]
        self.file_init_string = ""
        super(BesMaxbidTargetEcpmDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 111, "media_key": "*", "maxbid": 1000,
                "target_ecpm":10000000, "ee_fc_ratio_min": 0.5}
        self.file_path = "./data/bes_max_bid_target_ecpm_dict.txt"

class ReplaceMediaIdSet(CommonDictFile):
    """ReplaceMediaIdSet"""
    def __init__(self):
        col_name_list =["tag", "media_id"]
        self.file_init_string = ""
        super(ReplaceMediaIdSet, self).__init__(col_name_list)
        self.data_dict_base = {"tag": 111, "media_id": "[\t]"}
        self.file_path = "./data/replace_media_id_set.txt"

class BesNewtradeAppsidProfileDict(CommonDictFile):
    """BesNewtradeAppsidProfileDict"""
    def __init__(self):
        col_name_list =["appsid", "tu", "appsid_matrix", "appsid_trade_1st", "appsid_trade_2nd",
                        "tu_crowd_tag", "tu_crowd_channel"]
        self.file_init_string = ""
        super(BesNewtradeAppsidProfileDict, self).__init__(col_name_list)
        self.data_dict_base = {"appsid": "aaa", "tu": "bbb", "appsid_matrix": "小迈",
                "appsid_trade_1st": "工具", "appsid_trade_2nd": "计步",
                "tu_crowd_tag": "新", "tu_crowd_channel": "快手"}
        self.file_path = "./data/bes_newtrade_appsid_profile_dict.txt"

class BesNewtradeUseridProfileDict(CommonDictFile):
    """BesNewtradeUseridProfileDict"""
    def __init__(self):
        col_name_list =["new_trade_userid", "point", "entity", "is_new_trade"]
        self.file_init_string = ""
        super(BesNewtradeUseridProfileDict, self).__init__(col_name_list)
        self.data_dict_base = {"new_trade_userid": "1", "point": "百万医疗", "entity": "金融", "is_new_trade": 1}
        self.file_path = "./data/bes_newtrade_userid_profile_dict.txt"

class BesWinqSupportProfitDict(CommonDictFile):
    """bes_winq_support_profit_dict"""
    def __init__(self):
        col_name_list =["dim", "media_key", "user_id", "mining_type", "boost_winq_profit_info"]
        self.file_init_string = ""
        super(BesWinqSupportProfitDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim": 1, "media_key": "1288_tu", "user_id": 11111,
            "mining_type": 109, "boost_winq_profit_info":"[]"}
        self.file_path = "./data/bes_winq_support_profit_dict.txt"

class BesWinqOnlineProfitDict(CommonDictFile):
    """bes_winq_online_profit_dict"""
    def __init__(self):
        col_name_list =["dim", "media_key", "user_id", "mining_type", "boost_online_profit_info"]
        self.file_init_string = ""
        super(BesWinqOnlineProfitDict, self).__init__(col_name_list)
        self.data_dict_base = {"dim": 1, "media_key": "1288_tu", "user_id": 11111,
            "mining_type": 109, "boost_online_profit_info":"[]"}
        self.file_path = "./data/bes_winq_online_profit_dict.txt"

class BesTargetEcpmAdjustDict(CommonDictFile):
    """BesTargetEcpmAdjustDict"""
    def __init__(self):
        col_name_list =["cmatch", "appsid", "tu", "maxbid", "target_ecpm", "ee_fc_ratio_min"]
        self.file_init_string = ""
        super(BesTargetEcpmAdjustDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": "700", "appsid": "esfa23s", "tu": "qewrtgfasdfw111", "maxbid": 10000,
            "target_ecpm": 1000000, "ee_fc_ratio_min": 0.5}
        self.file_path = "./data/bes_target_ecpm_adjust_dict.txt"

class BesEntityUseridWhiteList(CommonDictFile):
    """BesEntityUseridWhiteList"""
    def __init__(self):
        col_name_list =["entity_id", "user_id"]
        self.file_init_string = ""
        super(BesEntityUseridWhiteList, self).__init__(col_name_list)
        self.data_dict_base = {"entity_id": 3319402, "user_id": 443145623}
        self.file_path = "./data/bes_entity_userid_whitelist.txt"

class BesUseridTuCtrqFilterDict(CommonDictFile):
    """BesUseridTuCtrqFilterDict"""
    def __init__(self):
        col_name_list =["user_id", "cmatch", "app_sid", "tu", "ctrq_thr"]
        self.file_init_string = ""
        super(BesUseridTuCtrqFilterDict, self).__init__(col_name_list)
        self.data_dict_base = {"user_id": 1, "cmatch": 0, "app_sid": "*", "tu": "*", "ctrq_thr": 100}
        self.file_path = "./data/bes_userid_tu_ctrq_filter_dict.txt"

class EffectiveInteractionCtrqWhitelist(CommonDictFile):
    """EffectiveInteractionCtrqWhitelist"""
    def __init__(self):
        col_name_list = ["entity_id", "userid", "appsid", "tu", "miningtype"]
        self.file_init_string = ""
        super(EffectiveInteractionCtrqWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"entity_id": 20001, "userid": 2000012, "appsid": "erefvda", "tu": "oppo101d", \
                "miningtype": 122}
        self.file_path = "./data/effective_interaction_ctrq_whitelist.txt"

class EffectiveInteractionMockCvrqWhitelist(CommonDictFile):
    """EffectiveInteractionMockCvrqWhitelist"""
    def __init__(self):
        col_name_list = ["entity_id", "userid", "appsid", "tu", "miningtype"]
        self.file_init_string = ""
        super(EffectiveInteractionMockCvrqWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"entity_id": 20001, "userid": 2000012, "appsid": "erefvda", "tu": "oppo101d", \
                "miningtype": 122}
        self.file_path = "./data/effective_interaction_mockcvrq_whitelist.txt"

class BesEnforceElasticTuBlackDict(CommonDictFile):
    """BesEnforceElasticTuBlackDict"""
    def __init__(self):
        col_name_list =["appsid_tu"]
        self.file_init_string = ""
        super(BesEnforceElasticTuBlackDict, self).__init__(col_name_list)
        self.data_dict_base = {"appsid_tu": "appsid_tu001"}
        self.file_path = "./data/bes_enforce_elastic_tu_blacklist.txt"

class AdjustBidWithBuk(CommonDictFile):
    """AdjustBidWithBuk"""
    def __init__(self):
        col_name_list =["cmatch", "appsid", "tu", "userid", "mode", "roiq_buks"]
        self.file_init_string = ""
        super(AdjustBidWithBuk, self).__init__(col_name_list)
        self.file_path = "./data/adjust_bid_with_buk.txt"

class MediaTagDict(CommonDictFile):
    """MediaTagDict"""
    def __init__(self):
        col_name_list =["trochi_index", "cmatch", "media", "tu_type", "crowd_tag", "tag"]
        self.file_init_string = ""
        super(MediaTagDict, self).__init__(col_name_list)
        self.file_path = "./data/media_tag_dict.txt"
class TradeTagDict(CommonDictFile):
    """TradeTagDict"""
    def __init__(self):
        col_name_list =["dim", "key1", "key2", "tag"]
        self.file_init_string = ""
        super(TradeTagDict, self).__init__(col_name_list)
        self.file_path = "./data/trade_tag_dict.txt"
class TradeTagMtCompLevel(CommonDictFile):
    """TradeTagMtCompLevel"""
    def __init__(self):
        col_name_list =["media_tag", "user_tag", "meta"]
        self.file_init_string = ""
        super(TradeTagMtCompLevel, self).__init__(col_name_list)
        self.file_path = "./data/trade_tag_mt_comp_level.txt"

class EffectiveInteractionTimeSeriesDict(CommonDictFile):
    """EffectiveInteractionTimeSeriesDict"""
    def __init__(self):
        col_name_list = ["id_tag", "ad_id", "flow", "miningtype", "q_tag", "q_thr", "pv_limit", "time_series"]
        self.file_init_string = ""
        super(EffectiveInteractionTimeSeriesDict, self).__init__(col_name_list)
        self.data_dict_base = {"id_tag": 2, "ad_id": 123, "flow": "12344", "miningtype": 0, \
                "q_tag": 1, "q_thr": 12345, "pv_limit": 10, "time_series": "20#30#40"}
        self.file_path = "./data/effective_interaction_time_series_dict.txt"

class EffectiveClickDefenceTimeSeriesDict(CommonDictFile):
    """EffectiveClickDefenceTimeSeriesDict"""
    def __init__(self):
        col_name_list = ["id_tag", "ad_id", "flow", "miningtype", "q_tag", "q_thr", "pv_limit", \
             "time_series", "effective_type"]
        self.file_init_string = ""
        super(EffectiveClickDefenceTimeSeriesDict, self).__init__(col_name_list)
        self.data_dict_base = {"id_tag": 2, "ad_id": 123, "flow": "12344", "miningtype": 0, \
                "q_tag": 1, "q_thr": 12345, "pv_limit": 10, "time_series": "20#30#40_30", "effective_type": 11}
        self.file_path = "./data/effective_click_defence_time_series_dict.txt"

class EffectiveInteractionShowsSeriesDict(CommonDictFile):
    """EffectiveInteractionShowsSeriesDict"""
    def __init__(self):
        col_name_list = ["id_tag", "ad_id", "flow", "miningtype", "q_tag", "q_thr", "pv_limit", "time_series"]
        self.file_init_string = ""
        super(EffectiveInteractionShowsSeriesDict, self).__init__(col_name_list)
        self.data_dict_base = {"id_tag": 2, "ad_id": 123, "flow": "12344", "miningtype": 0, \
                "q_tag": 1, "q_thr": 12345, "pv_limit": 10, "time_series": "20#30#40"}
        self.file_path = "./data/effective_interaction_shows_series_dict.txt"

class BesEfiDeviceXboxTuDict(CommonDictFile):
    """BesEfiDeviceXboxTuDict"""
    def __init__(self):
        col_name_list = ["tu"]
        self.file_init_string = ""
        super(BesEfiDeviceXboxTuDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu": "12344"}
        self.file_path = "./data/bes_efi_device_xbox_tu_dict.txt"

class BesWinqLimitTuDict(CommonDictFile):
    """bes_winq_limit_tu_dict"""
    def __init__(self):
        col_name_list =["bes_tu_type", "cmatch", "tu"]
        self.file_init_string = ""
        super(BesWinqLimitTuDict, self).__init__(col_name_list)
        self.data_dict_base = {"bes_tu_type": 1, "cmatch": 672, "tu": "1288_tu"}
        self.file_path = "./data/bes_winq_limit_tu_dict.txt"
class ConvenientMiningType(CommonDictFile):
    """ConvenientMiningType"""
    def __init__(self):
        col_name_list = ["dim", "userid", "mining_type", "mining_type_new"]
        self.file_init_string = ""
        super(ConvenientMiningType, self).__init__(col_name_list)
        self.file_path = "./data/convenient_mining_type.txt"

class TriggerSignalMap(CommonDictFile):
    """TriggerSignalMap"""
    def __init__(self):
        col_name_list = ["signal_type", "signal", "mining_type"]
        self.file_init_string = ""
        super(TriggerSignalMap, self).__init__(col_name_list)
        self.file_path = "./data/trigger_signal_map.txt"

class DeviceAdjustRatio(CommonDictFile):
    """DeviceAdjustRatio"""
    def __init__(self):
        col_name_list = ["dim", "flow", "crowd_tag", "tag", "buy_meta", "sell_meta"]
        self.file_init_string = ""
        super(DeviceAdjustRatio, self).__init__(col_name_list)
        self.file_path = "./data/device_adjust_ratio.txt"

class BesWinqOnlineProfitAdjustDict(CommonDictFile):
    """bes_winq_online_profit_adjust_dict"""
    def __init__(self):
        col_name_list =["tu", "sprice_ratio", "up_adjust_ratio", "down_adjust_ratio"]
        self.file_init_string = ""
        super(BesWinqOnlineProfitAdjustDict, self).__init__(col_name_list)
        self.data_dict_base = {"tu": "1288_tu", "sprice_ratio": 1.0, "up_adjust_ratio": 1.0,
            "down_adjust_ratio": 1.0}
        self.file_path = "./data/bes_winq_online_profit_adjust_dict.txt"

class BesWinqSupportUseridWhitelist(CommonDictFile):
    """bes_winq_support_userid_whitelist"""
    def __init__(self):
        col_name_list =["userid"]
        self.file_init_string = ""
        super(BesWinqSupportUseridWhitelist, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 111}
        self.file_path = "./data/bes_winq_support_userid_whitelist.txt"

class PidCidMap(CommonDictFile):
    """PidCidMap"""
    def __init__(self):
        col_name_list = ["pid", "cid", "new_id"]
        self.file_init_string = ""
        super(PidCidMap, self).__init__(col_name_list)
        self.file_path = "./data/pid_cid_map.txt"

class MediaSecondCpmCali(CommonDictFile):
    """MediaSecondCpmCali"""
    def __init__(self):
        col_name_list = ["srcid", "appsid", "ratio", "delta"]
        self.file_init_string = ""
        super(MediaSecondCpmCali, self).__init__(col_name_list)
        self.file_path = "./data/media_second_cpm_cali.txt"

class BesMvpTadcpm(CommonDictFile):
    """BesMvpTadcpm"""
    def __init__(self):
        col_name_list = ["cmatch", "media", "userid", "mining_type",
                "roiq_thr", "cpm_thr", "tadcpm", "max_adcpm_ratio", "allocate_ratio"]
        self.file_init_string = ""
        super(BesMvpTadcpm, self).__init__(col_name_list)
        self.file_path = "./data/bes_mvp_tadcpm.txt"

class WinLossBoost(CommonDictFile):
    """WinLossBoost"""
    def __init__(self):
        col_name_list = ["cmatch", "media", "pcid", "userid", "mode",
                "loss_bucket", "win_bucket", "max_adcpm_ratio"]
        self.file_init_string = ""
        super(WinLossBoost, self).__init__(col_name_list)
        self.file_path = "./data/win_loss_boost.txt"

class BesIAARemainBagBidDict(CommonDictFile):
    """BesIAARemainBagBidDict"""
    def __init__(self):
        col_name_list = ["userid", "unitid", "cmatch", "remain_cpa", "weight"]
        self.file_init_string = ""
        super(BesIAARemainBagBidDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid": 123, "unitid": 1234, "cmatch": 713, \
                "remain_cpa": 2000, "weight": 0.4}
        self.file_path = "./data/bes_iaa_remain_bag_bid_dict.txt"

class EshowFreqBidUseridWhitelist(CommonDictFile):
    """eshow_freq_bid_userid_whitelist"""
    def __init__(self):
        col_name_list =["user_id"]
        self.file_init_string = ""
        super(EshowFreqBidUseridWhitelist, self).__init__(col_name_list)
        self.file_path = "./data/eshow_freq_bid_userid_whitelist.txt"

class FcQueryMap(CommonDictFile):
    """fc_query_map"""
    def __init__(self):
        col_name_list =["query", "new_query"]
        self.file_init_string = ""
        super(FcQueryMap, self).__init__(col_name_list)
        self.file_path = "./data/fc_query_map.txt"

class BesWinqGuaidianDict(CommonDictFile):
    """bes_winq_guaidian_dict"""
    def __init__(self):
        col_name_list =["cmatch", "tu", "c", "extra_max_ratio"]
        self.file_init_string = ""
        super(BesWinqGuaidianDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 700, "tu": "*", "c": 1.0, "extra_max_ratio":5.0}
        self.file_path = "./data/bes_winq_guaidian_dict.txt"

class BesWinqAdcpmBucketAdjustDict(CommonDictFile):
    """bes_winq_adcpm_bucket_adjust_dict"""
    def __init__(self):
        col_name_list =["cmatch", "tu", "boost_adcpm_profit_info"]
        self.file_init_string = ""
        super(BesWinqAdcpmBucketAdjustDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 710, "tu": "1288_tu", "boost_adcpm_profit_info":"[]"}
        self.file_path = "./data/bes_winq_adcpm_bucket_adjust_dict.txt"

class BesCompetWinserverDict(CommonDictFile):
    """bes_compet_winserver_dict"""
    def __init__(self):
        col_name_list =["cmatch", "app_sid", "tu", "compet_dsp", "user_id", "compet_winserver_info"]
        self.file_init_string = ""
        super(BesCompetWinserverDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 710, "app_sid": "*", "tu": "1288_tu", "compet_dsp": 10, \
            "user_id": 0, "compet_winserver_info": "[]"}
        self.file_path = "./data/bes_compet_winserver_dict.txt"

class AppsidCrowdFcDict(CommonDictFile):
    """AppsidCrowdFcDict"""
    def __init__(self):
        col_name_list =["cmatch", "app_sid", "tu", "crowd_tag", "adcpm_thr", "tadcpm", "max_ratio"]
        self.file_init_string = ""
        super(AppsidCrowdFcDict, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/appsid_crowd_fc_dict.txt"

class FcSupportLabelExit(CommonDictFile):
    """FcSupportLabelExit"""
    def __init__(self):
        col_name_list =["userid_key", "media", "labels"]
        self.file_init_string = ""
        super(FcSupportLabelExit, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/fc_support_label_exit.txt"

class NewTradeFcDict(CommonDictFile):
    """NewTradeFcDict"""
    def __init__(self):
        col_name_list =["userid", "mining_type", "cmatch", "media", "buks"]
        self.file_init_string = ""
        super(NewTradeFcDict, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/new_trade_fc_dict.txt"

class MediaMtCompLevelCtr(CommonDictFile):
    """MediaMtCompLevelCtr"""
    def __init__(self):
        col_name_list =["dim_key", "src_id", "media", "mt_comp_pair"]
        self.file_init_string = ""
        super(MediaMtCompLevelCtr, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/media_mt_comp_level_ctr.txt"

class BaseMincpmDict(CommonDictFile):
    """BaseMincpmDict"""
    def __init__(self):
        col_name_list =["dim", "cmatch", "media", "mincpm"]
        self.file_init_string = ""
        super(BaseMincpmDict, self).__init__(col_name_list)
        self.file_path = "./data/base_mincpm_dict.txt"

class IaaCrowdAdjustDict(CommonDictFile):
    """iaa_crowd_adjust_dict"""
    def __init__(self):
        col_name_list =["cmatch", "media_key", "adv_key", "iaa_crowd_adjust_info"]
        self.file_init_string = ""
        super(IaaCrowdAdjustDict, self).__init__(col_name_list)
        self.data_dict_base = {"cmatch": 710, "media_key": "*", "adv_key": 0, "iaa_crowd_adjust_info": "[]"}
        self.file_path = "./data/iaa_crowd_adjust_dict.txt"

class MtCompAcbUseridControlDict(CommonDictFile):
    """MtCompAcbUseridControlDict"""
    def __init__(self):
        col_name_list =["userid", "media", "acb_thr"]
        self.file_init_string = ""
        super(MtCompAcbUseridControlDict, self).__init__(col_name_list)
        self.file_path = "./data/mt_comp_acb_userid_control_dict.txt"

class MtCompAdcpmRatioLimit(CommonDictFile):
    """MtCompAdcpmRatioLimit"""
    def __init__(self):
        col_name_list =["media", "userid", "mt_comp_level", "min_ratio", "max_ratio"]
        self.file_init_string = ""
        super(MtCompAdcpmRatioLimit, self).__init__(col_name_list)
        self.file_path = "./data/mt_comp_adcpm_ratio_limit.txt"

class BesHuaweiOaidCustomerWhitelistDict(CommonDictFile):
    """BesHuaweiOaidCustomerWhitelistDict"""
    def __init__(self):
        col_name_list =["id", "id_type"]
        self.file_init_string = ""
        super(BesHuaweiOaidCustomerWhitelistDict, self).__init__(col_name_list)
        self.data_dict_base = {"id": 1, "id_type": "0"}
        self.file_path = "./data/bes_huawei_oaid_customer_whitelist_dict.txt"

class BesPvAndEshowAdjustDict(CommonDictFile):
    """bes_pv_and_eshow_adjust_dict"""
    def __init__(self):
        col_name_list =["cmatch", "bes_tu_type", "app_sid", "tu", "adv_eshow_limit", 
            "adv_pv_cnt_limit", "pv_and_eshow_adjust"]
        self.file_init_string = ""
        super(BesPvAndEshowAdjustDict, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/bes_pv_and_eshow_adjust_dict.txt"

class ExpandAsnParams(CommonDictFile):
    """ExpandAsnParams"""
    def __init__(self):
        col_name_list =["cmatch", "media", "expand_quota", "expand_filter_list"]
        self.file_init_string = ""
        super(ExpandAsnParams, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/expand_asn_params.txt"

class ExpandAsnApproveDict(CommonDictFile):
    """ExpandAsnApproveDict"""
    def __init__(self):
        col_name_list =["media", "userid", "mining_type"]
        self.file_init_string = ""
        super(ExpandAsnApproveDict, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/expand_asn_approve_dict.txt"
        
class BesTchargeSpaceSupportDict(CommonDictFile):
    """ BesTchargeSpaceSupportDict """
    def __init__(self):
        col_name_list = ["userid", "cmatch", "appsid", "tu", "ratio", "delta"]
        self.file_init_string = ""
        super(BesTchargeSpaceSupportDict, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/bes_tcharge_space_support_dict.txt"

class BesOcpcFeedbackShutDownDict(CommonDictFile):
    """BesOcpcFeedbackShutDownDict"""
    def __init__(self):
        col_name_list =["userid", "unitid", "cmatch", "media", "reach_adjust", "price_adjust"]
        self.file_init_string = ""
        super(BesOcpcFeedbackShutDownDict, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/bes_ocpc_feedback_shutdown_dict.txt"

class OneClickInheritCoeWhiteList(CommonDictFile):
    """OneClickInheritCoeWhiteList"""
    def __init__(self):
        col_name_list =["userid", "planid", "unitid"]
        self.file_init_string = ""
        super(OneClickInheritCoeWhiteList, self).__init__(col_name_list)
        self.data_dict_base = {}
        self.file_path = "./data/one_click_inherit_coe_whitelist.txt"
        
class RealtimeMtCompDict(CommonDictFile):
    """RealtimeMtCompDict"""
    def __init__(self):
        col_name_list =["expid", "appsid", "tu", "target_ctr", 
                "local_eshow", "local_click", "local_timestamp", "local_bid", "default_bid", "return_mode"]
        self.file_init_string = ""
        super(RealtimeMtCompDict, self).__init__(col_name_list)
        self.file_path = "./data/realtime_mt_comp_dict.txt"

class RealtimeMtCompParams(CommonDictFile):
    """RealtimeMtCompParams"""
    def __init__(self):
        col_name_list =["media", "func_params", "weight_params", "ratio_max", "ratio_min"]
        self.file_init_string = ""
        super(RealtimeMtCompParams, self).__init__(col_name_list)
        self.file_path = "./data/realtime_mt_comp_params.txt"
        
class DeviceArriveBoost(CommonDictFile):
    """DeviceArriveBoost"""
    def __init__(self):
        col_name_list =["userid", "cmatch", "media", "mode", "buks"]
        self.file_init_string = ""
        super(DeviceArriveBoost, self).__init__(col_name_list)
        self.file_path = "./data/device_arrive_boost.txt"

class IaaAppsidDict(CommonDictFile):
    """iaa_appsid_dict"""
    def __init__(self):
        col_name_list =["app_sid"]
        self.file_init_string = ""
        super(IaaAppsidDict, self).__init__(col_name_list)
        self.data_dict_base = {"app_sid":"*"}
        self.file_path = "./data/iaa_appsid_dict.txt"

class IaaUseridDict(CommonDictFile):
    """iaa_appsid_dict"""
    def __init__(self):
        col_name_list =["userid"]
        self.file_init_string = ""
        super(IaaUseridDict, self).__init__(col_name_list)
        self.data_dict_base = {"userid":0}
        self.file_path = "./data/iaa_userid_dict.txt"
