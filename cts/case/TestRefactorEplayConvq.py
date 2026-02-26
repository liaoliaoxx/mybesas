# -*- coding: gbk -*-
"""
@author: gaoyinglei
@copyright: Baidu Inc
@date: 2022.12.22
"""
from lib.feedasmodule.feedas_import import *
import time

class TestOpenScreenDefaultTitle(FeedAsCase):
    """
     test open screen default title
    """
    OWNER = "gaoyinglei"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        # 本文件公用配置
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)

        confdict = {
            "DYNC_style_plugin_manager_upgrade":"1",
            "DYNC_refactor_eplay_convq": "1"
        }

        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_srcids", '1288')

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        str = "gid_conf[gid=1].stra_desc[name=data_prepare]"
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status_before_predictor].alive", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
                str + ".plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                str + ".plugin_desc[plugin_name=recv_predictor_async_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")

        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", \
                6)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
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
                '1288')
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]" \
                ".plugin_desc[plugin_name=default_show_control].alive", \
                1)

        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=eplay_convq].enabled", 0)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models", \
            "new_predict_phases[phase_name=unified_predict_phase].models[model_name=ceplayq_eplay_convq].enabled", 1)


        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key": "fenrun_1288", "value_list":[' \
                    '{"key":"wi","value":"1288_wi"},' \
                    '{"key":"fn","value":"1288_fn"},' \
                    '{"key":"ctk","value":"1288_ctk"},' \
                    '{"key":"tu","value":"1288_tu"},' \
                    '{"key":"adclass", "value":"1288_adclass"},' \
                    '{"key":"tm","value":"1288_tm"},' \
                    '{"key":"acid","value":"1288_acid"},' \
                    '{"key":"sdk_v","value":"1288_sdkv"},' \
                    '{"key":"ssp","value":"1288_ssp"},' \
                    '{"key":"td","value":"1288_td"},' \
                    '{"key":"ch","value":"1288_ch"},' \
                    '{"key":"nttp","value":"1288_nttp"},' \
                    '{"key":"app_sid","value":"1288_app_sid"}]} ]}'

        confdict = {
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":10,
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

    def test_pv_skip_eplay_convq(self):
        """test pv skip eplay_convq"""
        
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_srcids", "1251")
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_srcids", '1251')

        feedproxydata = FeedAsFeedProxyStubData()
        update = [
                {"idea_id":111, "bid":900, "ad_type":188, "plan_id": 1, "unit_id": 1,
                    "mt_id": 16518, "bid_type": 0},
                {"idea_id":222, "bid":900, "ad_type":188, "plan_id": 2, "unit_id": 2,
                    "mt_id": 3177, "bid_type": 3, "ocpc_level": 2}
        ]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        # pv跳过请求eplay_convq
        exp_str = "src_id[1288] not in eplay_convq_srcids[1251], skip eplay_convq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 非ocpc二阶广告不配置播放归因
        exp_str = "idea_id[111] is not ocpc_second_level"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # pv跳过配置播放归因
        exp_str = "src_id[1288] not in use_eplay_gain_srcids[1251]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_convq_srcids", '1288')
        self.t.feedas.ModifyConfByCfmod("src_info", \
            "src_infos[src_id=1288].src_params.eplay_convq_black_app_sid_list", "1288_app_sid")
        self.t.feedas.restart()
        self.t.tester.sendReq('')

        # 命中app_sid黑名单，pv跳过播放归因
        exp_str = "app_sid[1288_app_sid] in eplay_convq_black_app_sid_list[1288_app_sid], skip eplay_convq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_ad_skip_eplay_convq(self):
        """
        test_ad_skip_eplay_convq
        """
        confdict = {
                "DYNC_enable_eplay_cpm_ratio_dict":"1",
                "DYNC_eplay_add_transtype":"1",
                "DYNC_get_enetity_id_from_proxy": "1",
                "DYNC_eplay_convq_transfer_bucket": "1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "play_conv_transtype_blacklist", "45")
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_transtype_whitelist", '14')
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=calc_score]." \
                "plugin_desc[plugin_name=calc_eplay_score].alive", 1)
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        results_ceplayq = [
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.222, "pv": 1, "is_pv_conf": False}, 
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 1, "pv": 1, "is_pv_conf": False}
                ]
            }
        ]
        self.t.new_predictor_stub.setceplayqEplayconvqData(results_ceplayq)

        bes_eplay_top_user_whitelist_dict = BesEplayTopUserWhiteListDict()
        bes_eplay_top_user_whitelist_dict.append(**{"entityid": 3, "userid": 3, "unitid": 3})
        self.t.feedas.setReloadFile(BesEplayTopUserWhiteListDict, bes_eplay_top_user_whitelist_dict)

        eplay_blacklist_dict = EplayBlacklistDict()
        eplay_blacklist_dict.append(**{"dim": 4, "id": 3})
        self.t.feedas.setReloadFile(EplayBlacklistDict, eplay_blacklist_dict)

        bes_eplay_blacklist_dict = BesEplayBlackListDict()
        bes_eplay_blacklist_dict.append(**{"dim": 1, "id": 5, "cmatch": 700, "trans_type": 90})
        self.t.feedas.setReloadFile(BesEplayBlackListDict, bes_eplay_blacklist_dict)

        feedproxydata = FeedAsFeedProxyStubData()
        update = [
                {"idea_id":111, "bid":900, "ad_type":188, "plan_id": 1, "unit_id": 1,
                    "mt_id": 16518, "bid_type": 0},
                {"idea_id":222, "bid":900, "ad_type":188, "plan_id": 2, "unit_id": 2,
                    "mt_id": 3177, "bid_type": 3, "ocpc_level": 2},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 3, "unit_id": 3,
                    "mt_id": 16518, "bid_type": 3, "trans_type": 14, "ocpc_level": 2,
                    "entity_id": 3, "user_id": 3, "ocpc_level": 2, "trans_form": 1},
                {"idea_id":444, "bid":900, "ad_type":188, "plan_id": 4, "unit_id": 4,
                    "mt_id": 16518, "bid_type": 3, "trans_type": 45, "ocpc_level": 2, 
                    "trans_form": 1},
                {"idea_id":555, "bid":900, "ad_type":188, "plan_id": 5, "unit_id": 5,
                    "mt_id": 16518, "bid_type": 3, "trans_type": 90, "ocpc_level": 2, 
                    "trans_form": 1},
                {"idea_id":666, "bid":900, "ad_type":188, "plan_id": 6, "unit_id": 6,
                    "mt_id": 16518, "bid_type": 3, "trans_type": 14, "ocpc_level": 2, 
                    "trans_form": 1},
                {"idea_id":777, "bid":900, "ad_type":188, "plan_id": 7, "unit_id": 7,
                    "mt_id": 16518, "bid_type": 3, "ocpc_level": 2, "trans_type": 14, 
                    "entity_id": 7, "user_id": 7, "trans_form": 1} 
        ]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        # trans_type黑白名单
        exp_str = "trans_type[14] white_ftype_list[] black_ftype_list[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans_type[45] white_ftype_list[4] black_ftype_list[]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans_type[90] white_ftype_list[] black_ftype_list[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        # ad请求与不请求鹅play_convq
        exp_str = "idea_id[111] not ocpc, skip eplay_convq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "idea_id[222] mt[3177] not in config, skip eplay_convq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "idea_id[333] mt_id[16518] need eplay_convq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "idea_id[444] trans_type[45] ftype[1] not in white config, skip eplay_convq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "idea_id[555] trans_type[90] ftype[1] in black config, skip eplay_convq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user_id[6] unit_id[6] ratio is 0, skip eplay_convq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trans_type[14] entity_id[7] user_id[7] unit_id[7] not in whilelist, skip eplay_convq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # eplay_convq分桶调整
        exp_str = "eplay_convq[222000] eplay_convq_thr[100000] eplay_convq_w[0.7000] max_eplay_convq[90000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # com_ratio
        exp_str = "ideaid[333] eplay_cpm_ratio[0.800000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # ad跳过配置有效播放归因
        exp_str = "trans_form[0] not in use_eplay_gain_transforms[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "userid[3] unit_id[3] hit eplay blacklist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "trans_type[45] in play_conv_transtype_blacklist[45]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "hit bes_eplay_blacklist user_id[5] unit_id[5] entity_id[0] cmatch[700] trans_type[90]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_transform_ad_skip_eplay_convq(self):
        """
        test_transform_ad_skip_eplay_convq
        """
        confdict = {
                "DYNC_mt_mulit_size_info":"1",
                "DYNC_add_mt_whitelist_new":"1",
                "DYNC_enable_bes_adjust_mt_info":"1",
                "DYNC_eplay_add_transtype":"1",
                "DYNC_bes_mt_transform_type_flag":"1",
                "DYNC_enable_video_to_big_pic":"1",
                "DYNC_disable_video_trans_to_pic_req_eplay_convq":"1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=calc_score]." \
                "plugin_desc[plugin_name=calc_eplay_score].alive", 1)

        feedproxydata = FeedAsFeedProxyStubData()
        update = [
                {"idea_id":111, "bid":900, "ad_type":188, "plan_id": 1, "unit_id": 1,
                    "mt_id": 16518, "bid_type": 3, "trans_type": 14, "ocpc_level": 2},
                {"idea_id":222, "bid":900, "ad_type":188, "plan_id": 2, "unit_id": 2,
                    "mt_id": 16525, "bid_type": 3, "trans_type": 14, "ocpc_level": 2},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 3, "unit_id": 3,
                    "mt_id": 16532, "bid_type": 3, "trans_type": 14, "ocpc_level": 2}
        ]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        mt_group = "[{'mt':'16513','size_group':[{'width':'1280','height':'720'}]},\
                    {'mt':'16515','size_group':[{'width':'1280','height':'720'}]}]"
        confdict = {
            "general_trans_data": "{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"mt_group\", \"value\":\"%s\"},"
                "{\"key\":\"fenrun_1288\", \"value_list\":["
                    "{\"key\": \"tu\", \"value\": \"1288_tu\"},"
                    "{\"key\": \"app_sid\", \"value\": \"1288_appsid\"}]},"
                "{\"key\":\"pic_width\",\"value\":\"1080\"},"
                "{\"key\":\"pic_height\", \"value\":\"1920\"}]}" % (mt_group)
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.restart()
        self.t.tester.sendReq('')

        exp_str = "video_to_big for bes_mt_transform_type[192]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "idea_id[111] mt_id[16518] bes_mt_transform_type[192], skip eplay_convq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "idea_id[222] mt_id[16525] bes_mt_transform_type[192], skip eplay_convq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "idea_id[333] mt_id[16532] need eplay_convq"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_eplay_whitelist(self):
        """
        test_eplay_whitelist 
        """
        confdict = {
                "DYNC_enable_eplay_cpm_ratio_dict":"1",
                "DYNC_eplay_add_transtype":"1",
                "DYNC_get_enetity_id_from_proxy": "1",
                "DYNC_eplay_convq_transfer_bucket": "1",
                "DYNC_enable_bes_eplay_white_list": "1"
            }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "use_eplay_gain_transforms", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "play_conv_transtype_blacklist", "45")
        self.t.feedas.ModifyConfByCfmod("global_params", "eplay_transtype_whitelist", '14')
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=1].stra_desc[name=calc_score]." \
                "plugin_desc[plugin_name=calc_eplay_score].alive", 1)
        self.t.feedas.ModifyConfByCfmod("style_plugin", "style_stage_desc[stage_name=pv_prepare]."
                "style_strategy_desc[strategy_name=truncate]."
                "style_plugin_desc[plugin_name=multiadvlist_pv_truncate].alive", 0)

        results_ceplayq = [
            {"instance_error_no": 0, "instance_results": 
                [
                    {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.222, "pv": 1, "is_pv_conf": False}, 
                    {"q_error_no": 0, "q_name": "ceplayq", "q": 1, "pv": 1, "is_pv_conf": False}
                ]
            }
        ]
        self.t.new_predictor_stub.setceplayqEplayconvqData(results_ceplayq)

        bes_eplay_top_user_whitelist_dict = BesEplayTopUserWhiteListDict()
        bes_eplay_top_user_whitelist_dict.append(**{"entityid": 3, "userid": 3, "unitid": 3})
        self.t.feedas.setReloadFile(BesEplayTopUserWhiteListDict, bes_eplay_top_user_whitelist_dict)

        eplay_blacklist_dict = EplayBlacklistDict()
        eplay_blacklist_dict.append(**{"dim": 4, "id": 3})
        self.t.feedas.setReloadFile(EplayBlacklistDict, eplay_blacklist_dict)

        bes_eplay_blacklist_dict = BesEplayBlackListDict()
        bes_eplay_blacklist_dict.append(**{"dim": 1, "id": 5, "cmatch": 700, "trans_type": 90})
        self.t.feedas.setReloadFile(BesEplayBlackListDict, bes_eplay_blacklist_dict)

        bes_eplay_whitelist_dict = BesEplayWhiteListDict()
        bes_eplay_whitelist_dict.append(**{"dim": 1, "id": 5, "cmatch": 700, "trans_type": 90})
        self.t.feedas.setReloadFile(BesEplayWhiteListDict, bes_eplay_whitelist_dict)

        feedproxydata = FeedAsFeedProxyStubData()
        update = [
                {"idea_id":111, "bid":900, "ad_type":188, "plan_id": 1, "unit_id": 1,
                    "mt_id": 16518, "bid_type": 0},
                {"idea_id":222, "bid":900, "ad_type":188, "plan_id": 2, "unit_id": 2,
                    "mt_id": 3177, "bid_type": 3, "ocpc_level": 2},
                {"idea_id":333, "bid":900, "ad_type":188, "plan_id": 3, "unit_id": 3,
                    "mt_id": 16518, "bid_type": 3, "trans_type": 14, "ocpc_level": 2,
                    "entity_id": 3, "user_id": 3, "ocpc_level": 2, "trans_form": 1},
                {"idea_id":444, "bid":900, "ad_type":188, "plan_id": 4, "unit_id": 4,
                    "mt_id": 16518, "bid_type": 3, "trans_type": 45, "ocpc_level": 2, 
                    "trans_form": 1},
                {"idea_id":555, "bid":900, "ad_type":188, "plan_id": 5, "unit_id": 5,
                    "mt_id": 16518, "bid_type": 3, "trans_type": 90, "ocpc_level": 2, 
                    "trans_form": 1},
                {"idea_id":666, "bid":900, "ad_type":188, "plan_id": 6, "unit_id": 6,
                    "mt_id": 16518, "bid_type": 3, "trans_type": 14, "ocpc_level": 2, 
                    "trans_form": 1},
                {"idea_id":777, "bid":900, "ad_type":188, "plan_id": 7, "unit_id": 7,
                    "mt_id": 16518, "bid_type": 3, "ocpc_level": 2, "trans_type": 14, 
                    "entity_id": 7, "user_id": 7, "trans_form": 1} 
        ]
        feedproxydata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedproxydata)

        self.t.feedas.restart()
        self.t.tester.sendReq('')
        exp_str = "hit bes_eplay_white_list user_id[5] unit_id[5] entity_id[0] cmatch[700] trans_type[90]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hit bes_eplay_white_list, skip black_list part"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))



