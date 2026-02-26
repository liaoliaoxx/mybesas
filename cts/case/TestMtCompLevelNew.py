#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: lichaoxiang
@copyright: Baidu Inc
@date: 2023.03.09
"""
from lib.feedasmodule.feedas_import import *
import time

class TestMtCompLevelNew(FeedAsCase):
    """
    TestMtCompLevelNew
    """
    OWNER = "lichaoxiang"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = ['test_5']

    def setUp(self):
        """公用配置等可在这里写"""
        self.t.feedas.setGflag("bda_test")
        confdict = {
            "DYNC_component_mt": "1",
            "DYNC_calc_ad_cpm": "1",
            "DYNC_ad_cpm_layer_fix": "1",
            "DYNC_get_pic_size_from_feedbs_res": "1",
            "DYNC_set_as_product_type":"1",
            "DYNC_bes_target_tag_log": "1",  ##宏阳开关
            "DYNC_bes_media_info":"1",  ##使用media_name字段开关
            "DYNC_auto_media_update_feedas":"1",  ##本插件开关
            "DYNC_auto_media_feedas_rta": "1",  ##rta 本插件开关
            "DYNC_enable_novel_bid_layer":"1", ## 小说分层
            "DYNC_bes_gsp_update": "1", ## 虚拟底价开关
            "DYNC_novel_bid_layer_new": "1",
            "DYNC_proctect_ad_cpm_by_mincpm":"1",
            "DYNC_proctect_ad_cpm_by_mincpm_fix": "1",
            "DYNC_bes_proctect_ad_cpm":"1",
            "DYNC_bes_mingtou_adjust_ratio":"1",
            "DYNC_adjust_ad_cpm_cmatch_user_id":"1",
            "DYNC_simulation_pblog": "1",
            "DYNC_auto_media_update_feedas_v4": "1", ## 新开关-再营销-召回
            "DYNC_auto_media_update_feedas_v5": "1", ## 新开关-再营销-打点
            "DYNC_bes_remark_adcpm_update_v1": "1", ## 新开关-再营销-固定报价
            "DYNC_bes_remark_adcpm_update_v2": "1", ## 新开关-再营销-固定报价
            "DYNC_bes_remark_drop_monitor_url": "1", ## 新开关-再营销-去除als监控
            "DYNC_bes_remark_add_deeplink_url": "1", ## 新开关-再营销-增加deeplink_url
            "DYNC_parse_bes_boost_info": "1", ##解析as透传的bes_boost_info
            "DYNC_bes_boost_cpmdelta_fix": "1", ##解析as透传的bes_boost_info-修正delta_cpm
            "DYNC_bes_boost_support_update": "1", ##解析as透传的bes_boost_info-新增字段
            "DYNC_bes_bs_assistq_xbox": "1", ##解析as透传的bes_boost_info-新增字段
            "DYNC_bes_coldboot_cc_update": "1", ## 打开CC交互开关
            "DYNC_bes_boost_support_split": "1", ## 访问CC获取boost信息
            "DYNC_bes_boost_support": "1", ## 弱扶持-其他-boost
            "DYNC_bes_deviceid_pv_support_new": "1", ## 弱扶持-其他-刷次扶持
            "DYNC_add_bes_boost_log": "1",
            "DYNC_bes_support_v2": "1",
            "DYNC_bes_support_under_cpm": "1",
            "DYNC_bes_under_cpm_simu_log": "1",
            "DYNC_bes_coldboot_move":"1",
            "DYNC_bes_support_quit_total":"1",
            "DYNC_bes_support_quit_total_fix":"1",
            "DYNC_bes_support_tu_blacklist": "1", ## 扶持tu退场
            "DYNC_bes_support_order_change": "1", ## 调整扶持优先级
            "DYNC_bes_support_cpm_decay_new": "1", ## 过底价扶持cpm
            "DYNC_bes_support_v2": "1",
            "DYNC_bes_support_under_cpm": "1",
            "DYNC_bes_coldboot_ads_quit": "1",
            "DYNC_general_add_k_field": "1",
            "DYNC_bes_third_adx_calc_cpm_by_bid": "1",
            "DYNC_bes_third_adx_update_fix": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # 基础流量配置
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288_tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
            "search_id":1,
            "src_num":1,
            "src_id_0":1288,
            "req_num_0":4,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "general_trans_data":general_trans_data,
            "shown_info":"",
            "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].gid", 43)
        self.t.feedas.ModifyConfByCfmod("src_info", "src_infos[src_id=1288].product_type", "5")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1288)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
                                        "show_src_exp_conf[src_id=1288].exper[exper_id=0].truncate_num", 6)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_bes_adv_support_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status].alive", 1)
        ### 助攻配置
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=process_assistq_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=bagging_q_with_assistq].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=process_assistq_before_predictor]"
                ".plugin_params.assistq_industry_interest_thresholds[1].interest_id", 50002)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=process_assistq_before_predictor]"
                ".plugin_params.assistq_industry_interest_thresholds[2].interest_id", 50002)

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."\
                "models[model_name=bes_assistq].predict_condition", "default_no_condition")
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq].assistq_type", 0)
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."\
                "models[model_name=bes_assistq].predict_condition_ad", "assistq_condition_adv")

        # bes_assistq1
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq1].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."\
                "models[model_name=bes_assistq1].predict_condition", "default_no_condition")
        self.t.feedas.InsertConfByCfmod("new_predictor_models",\
                "new_predict_phases[phase_name=unified_predict_phase].models[model_name=bes_assistq1].assistq_type", 1)
        self.t.feedas.InsertConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_assistq1].predict_condition_ad",
                "assistq_condition_adv")

        # 获取兴趣 兴趣门槛
        confdict = {
                "DYNC_set_bda_nodiaff_dtime": "1",
                "DYNC_use_goldengate_interest": "1",
                "DYNC_enable_filter_interest_source": "0",
                "DYNC_enable_print_new_interests_num": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "interest_id_max_num", "6")

        ### roiq配置
        confdict = {
                "DYNC_adv_add_ori_bid": "1",
                "DYNC_add_bes_field":"1",
                "DYNC_bes_media_info":"1",
                "DYNC_enable_feedbesroihq": "1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_deeproiq].enabled", 1)
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "ocpx_process_post_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "interact_with_predictor].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "send_predictor_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name=" \
                "recv_predictor_async_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_new].plugin_params.minbid", 10)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid]."\
                "plugin_params.ocpc_bid_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid]."\
                "plugin_params.calibration_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid]."\
                "plugin_params.ann_ocpc_bid_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=ocpc_bid]."\
                "plugin_params.enable_ocpc_virtual_mt_smart_bid", 0)

        # transfer_ratio打平线上配置
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.cpm_ue_thresh", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.transfer_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.wctr", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.multarget_ctr_ctrq_sort_t", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.multarget_clkq_ctrq_sort_t", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.wclkq", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio].plugin_params.clkq_sort_t", 1.0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=set_ocpc_to_ocpm_mul_src].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=bes_boost_set_status_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=bes_boost_exit].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=bes_boost_cpm_support].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=mt_comp_set_status].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_boost_transfer].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_boost_bid_support].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=filter]." \
                "plugin_desc[plugin_name=thr_filter].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=filter]." \
                "plugin_desc[plugin_name=deeproiq_filter].alive", 1)

        ###
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gsp_bes].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gfp_bes].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_mvp_cost_money].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_mvp_save_money].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_all_support].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_price_limits].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=calc_mincpm_price].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=adv_position_change_retro]."\
                "plugin_desc[plugin_name=process_position].alive", 0)

        ### src_id策略
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=prepare]" \
                ".plugin_desc[plugin_name=transfer_ratio].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1288].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "src_id_conf[src_id=1288].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_mincpm_price].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin", \
                "src_id_conf[src_id=1288].stra_desc[name=truncate]." \
                "plugin_desc[plugin_name=default_show_control].alive", 1)

        self.t.feedas.ModifyConfByCfmod("global_params", "usercenter_srcids", "1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_coldboot_minbid", "2")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_coldboot_mincpm", "1.0")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_coldboot_quit_conv_thr", "20")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_support_type_need_tu_quit", "63")

        ### customer_center
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=send_customercenter_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=recv_customercenter_async].alive", 1)

        ### 助攻q相关配置
        self.t.feedas.ModifyConfByCfmod("global_params", "assistq_num", "3")

        # 报价系数字典
        bes_adjust_ratio_dict = BesAdjustRatioSupportDict()
        bes_adjust_ratio_dict.append(**{"cmatch": 700, "key_1":0, "key_2":"1288_tu", "ad_lib_src":65535,
            "ad_cpm_ratio": 0.6, "adv_sort_ratio": 1.0, "adv_price_ratio": 0.8})
        self.t.feedas.setReloadFile(BesAdjustRatioSupportDict, bes_adjust_ratio_dict)

        assistq_partition_dict = AssistQPartitionDict()
        assistq_partition_dict.append(**{"assistq_type": "0", "model_id": "123", "partition": "0", "is_used": "1"})
        self.t.feedas.setReloadFile(AssistQPartitionDict, assistq_partition_dict)

        ### boost->g_switchs
        confdict = {
                "DYNC_enable_bes_support_modify": "1",
                "DYNC_bes_boost_change_cc": "1",
                "DYNC_bes_boost_explore_roiq_thr": "1",
                "DYNC_bes_boost_explore_switch": "1",
                "DYNC_bes_boost_explore_switch_2": "1",
                "DYNC_bes_boost_explore_switch_2_fix": "1",
                "DYNC_bes_boost_explore_switch_2_nobudget": "1",
                "DYNC_bes_backfill_flag_update": "1",
                "DYNC_bes_mvp_update": "1",
                "DYNC_bes_mvp_update_v5": "1",
                "DYNC_bes_mvp_update_v5_v1": "1",
                "DYNC_bes_mvp_update_v5_v2": "1",
                "DYNC_bes_mvp_update_v6": "1",
                "DYNC_bes_boost_tu_blacklist": "1",
                "DYNC_bes_boost_strong_move": "1",
                "DYNC_bes_boost_coldboot_move": "1",
                "DYNC_bes_boost_trade_move": "1",
                "DYNC_bes_boost_device_pv_move": "1",
                "DYNC_bes_boost_assitq_move": "1",
                "DYNC_bes_mvp_backfill_move": "1",
                "DYNC_bes_mvp_filled_move": "1",
                "DYNC_bes_mvp_update_v7": "1",
                "DYNC_bes_mvp_update_v8": "1",
                "DYNC_bes_mvp_update_cpc_fix": "1",
                "DYNC_bes_change_gfp": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        ### boost->global_params
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_support_need_customercenter", "8")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_strong_support_remark_mining_type_list", "77")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_pv_limit", "5")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_remark_adcpm_ratio", 10.0)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_boost_type_bit_list", "0,2,3,4,6,8")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_support_pass_thr_filter", 255)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_support_pass_deeproiq_filter", 255)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_support_pass_dup_filter", 255)
    
    def test_2(self):
        """
        1. mt_comp_level_new_dict测试
        测试如下：
        a. 深度广告1不满足deeproiq阈值逻辑,走roiq兜底逻辑,命中高中低任意一档
        b. 深度广告2满足deeproiq阈值,命中高档逻辑
        c. 深度广告3满足deeproiq阈值,不满足高档逻辑,命中中档
        d. 深度广告4满足deeproiq阈值,不满足高/中档逻辑,命中低档
        e. 深度广告5满足deeproiq阈值,不满足高/中/低档逻辑,浅层roiq也不满足,不赋值端智能
        f. 浅层广告6满足roiq阈值,命中高档逻辑
        g. 浅层广告7满足roiq阈值,不满足高档逻辑,命中中档
        h. 浅层广告8满足roiq阈值,不满足高/中档逻辑,命中低档
        i. 浅层广告9满足roiq阈值,不满足高/中/低档逻辑,不赋值端智能
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
                "search_id":1,
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top1_move":"1",
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v2":"1",
            "DYNC_fix_freq_control_new":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_add_mt_comp_level_kfield":"1",
            "DYNC_mt_comp_level_simu_log":"1",
            "DYNC_add_mt_comp_level_asp_log":"1",
            "DYNC_mvp_add_boost_type_k_field":"1",
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_bes_mt_comp_level_new":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, \
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":20000, \
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":30000, \
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":27, "deep_ocpc_bid":10000, \
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{ \
                    "bes_boost_info": {"bes_boost_id": 128416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 154016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{ \
                        "bes_boost_info": {"bes_boost_id": 179616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":811, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id":811,
                "winfo_id": 811, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":911, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id":911,
                "winfo_id": 911, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### 助攻q相关配置
        # set bes_assistq0 // 返回个数需要与请求数匹配 不然cts不会正确返回
        results = [
                {"instance_error_no": 0, "instance_results": \
                        [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.20000, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results": \
                        [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.20000, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results": \
                        [{"q_error_no": 0, "q_name": "bes_assistq", "q": 0.20000, "pv": 1, "is_pv_conf": False}]},
                ]
        self.t.new_predictor_stub.setBesAssistqData(results)
        # set bes_assistq1
        results = [
                {"instance_error_no": 0, "instance_results": \
                        [{"q_error_no": 0, "q_name": "bes_assistq1", "q": 0.020000, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results": \
                        [{"q_error_no": 0, "q_name": "bes_assistq1", "q": 0.020000, "pv": 1, "is_pv_conf": False}]},
                {"instance_error_no": 0, "instance_results": \
                        [{"q_error_no": 0, "q_name": "bes_assistq1", "q": 0.020000, "pv": 1, "is_pv_conf": False}]},
                ]
        self.t.new_predictor_stub.setBesAssistq1Data(results)
        # 助攻词表
        assistq_params_dict = AssistQParamsDict()
        assistq_params_dict.append(
                **{"dim": 3, "key_id": "21111111", "assistq_type": 0,
                    "model_id": 123, "industry_id":1,
                    "strategy_type": 8, "his_val": 20000,
                    "bucket_item": "[\t1000\t3.0\t5000\t2.0\t10000\t1.0\t]",
                    "assistq_right_slope": 1.0, "assistq_left_slope": 1.0,
                    "assistq_bid_ratio_max": 3.0, "assistq_bid_ratio_min": 1.0,
                    "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 10000,
                    "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
                    "ctrq_w": 0.2, "roiq_w": 0.2, "deeproiq_w": 0, "payq_w": 0,
                    "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
                    "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
                    "assistq_filter_threshold": 20000, "src_ids": "1288",
                    })
        assistq_params_dict.append(
                **{"dim": 3, "key_id": "31111111", "assistq_type": 0,
                    "model_id": 123, "industry_id":1,
                    "strategy_type": 8, "his_val": 500000,
                    "bucket_item": "[\t1000\t3.0\t5000\t2.0\t10000\t1.0\t]",
                    "assistq_right_slope": 1.0, "assistq_left_slope": 1.0,
                    "assistq_bid_ratio_max": 3.0, "assistq_bid_ratio_min": 1.0,
                    "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 10000,
                    "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
                    "ctrq_w": 0.2, "roiq_w": 0.2, "deeproiq_w": 0, "payq_w": 0,
                    "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
                    "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
                    "assistq_filter_threshold": 500000, "src_ids": "1288",
                    })
        assistq_params_dict.append(
                **{"dim": 3, "key_id": "41111111", "assistq_type": 0,
                    "model_id": 123, "industry_id":1,
                    "strategy_type": 2, "his_val": 500000,
                    "bucket_item": "[\t1000\t3.0\t5000\t2.0\t10000\t1.0\t]",
                    "assistq_right_slope": 1.0, "assistq_left_slope": 1.0,
                    "assistq_bid_ratio_max": 3.0, "assistq_bid_ratio_min": 1.0,
                    "assistq_bid_ratio_ctrq_threshold": 0, "assistq_bid_ratio_roiq_threshold": 10000,
                    "assistq_bid_ratio_deeproiq_threshold": 0, "assistq_bid_ratio_payq_threshold": 0,
                    "ctrq_w": 0, "roiq_w": 0, "deeproiq_w": 0.02, "payq_w": 0,
                    "assistq_bagging_ctrq_threshold": 0, "assistq_bagging_roiq_threshold": 0,
                    "assistq_bagging_deeproiq_threshold": 0, "assistq_bagging_payq_threshold": 0,
                    "assistq_filter_threshold": 500000, "src_ids": "1288",
                    })
        self.t.feedas.setReloadFile(AssistQParamsDict, assistq_params_dict)

        ### 补余boost标记
        bes_mvp_allocate_dict = BesMvpAllocateDict()
        ### 助攻筛选+补余，补余被退场
        bes_mvp_allocate_dict.append(**{"adv_dim": 4, "adv_key": "21111111", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 128, \
                "deeproiq_thr": 1000, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t500000\t20\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t500000\t20000\t]", \
                "roiq_thr": 5000, "roiq_bucket_bid": "[\t1000\t10\t]", \
                "roiq_bucket_cpm": "[\t10000\t1000\t]", \
                "ctrq_thr": 20000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]", "ad_cpm_top_thr_ratio": 1.0})
        bes_mvp_allocate_dict.append(**{"adv_dim": 14, "adv_key": "21111111", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 256, \
                "deeproiq_thr": 1000, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t500000\t20\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t500000\t20000\t]", \
                "roiq_thr": 5000, "roiq_bucket_bid": "[\t1000\t10\t]", \
                "roiq_bucket_cpm": "[\t10000\t1000\t]", \
                "ctrq_thr": 20000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]", "ad_cpm_top_thr_ratio": 1.0})
        bes_mvp_allocate_dict.append(**{"adv_dim": 24, "adv_key": "21111111", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 512, \
                "deeproiq_thr": 1000, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t500000\t20\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t500000\t20000\t]", \
                "roiq_thr": 5000, "roiq_bucket_bid": "[\t1000\t10\t]", \
                "roiq_bucket_cpm": "[\t10000\t1000\t]", \
                "ctrq_thr": 20000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]", "ad_cpm_top_thr_ratio": 2.0})
        ### 助攻筛选
        bes_mvp_allocate_dict.append(**{"adv_dim": 1, "adv_key": "311_1", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 128, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 100000, "assistq_bucket_bid": "[\t200000\t10\t500000\t20\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t500000\t20000\t]", \
                "roiq_thr": 10000, "roiq_bucket_bid": "[\t1000\t10\t]", \
                "roiq_bucket_cpm": "[\t10000\t1000\t]", \
                "ctrq_thr": 10000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]", "ad_cpm_top_thr_ratio": 1.0})
        bes_mvp_allocate_dict.append(**{"adv_dim": 11, "adv_key": "311_1", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 256, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 100000, "assistq_bucket_bid": "[\t200000\t1\t500000\t2\t]", \
                "assistq_bucket_cpm": "[\t200000\t1000\t500000\t2000\t]", \
                "roiq_thr": 10000, "roiq_bucket_bid": "[\t1000\t10\t]", \
                "roiq_bucket_cpm": "[\t10000\t1000\t]", \
                "ctrq_thr": 10000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]", "ad_cpm_top_thr_ratio": 1.0})
        bes_mvp_allocate_dict.append(**{"adv_dim": 21, "adv_key": "311_1", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 512, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 100000, "assistq_bucket_bid": "[\t200000\t1\t500000\t2\t]", \
                "assistq_bucket_cpm": "[\t200000\t1000\t500000\t2000\t]", \
                "roiq_thr": 10000, "roiq_bucket_bid": "[\t1000\t10\t]", \
                "roiq_bucket_cpm": "[\t10000\t1000\t]", \
                "ctrq_thr": 10000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]", "ad_cpm_top_thr_ratio": 1.5})
        ### deeproiq筛选
        bes_mvp_allocate_dict.append(**{"adv_dim": 2, "adv_key": "41111111_1", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 128, \
                "deeproiq_thr": 1000, "deeproiq_bucket_bid": "[\t1000\t10\t10000\t15\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t10000\t10000\t20000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 1000, "roiq_bucket_bid": "[\t2000\t10\t]", \
                "roiq_bucket_cpm": "[\t2000\t10000\t5000\t20000\t]", \
                "ctrq_thr": 10000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]", "ad_cpm_top_thr_ratio": 1.0})
        bes_mvp_allocate_dict.append(**{"adv_dim": 12, "adv_key": "41111111_1", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 256, \
                "deeproiq_thr": 1000, "deeproiq_bucket_bid": "[\t1000\t1\t10000\t3\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t10000\t2000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 1000, "roiq_bucket_bid": "[\t2000\t10\t]", \
                "roiq_bucket_cpm": "[\t2000\t10000\t5000\t20000\t]", \
                "ctrq_thr": 10000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]", "ad_cpm_top_thr_ratio": 1.0})
        bes_mvp_allocate_dict.append(**{"adv_dim": 22, "adv_key": "41111111_1", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 256, \
                "deeproiq_thr": 1000, "deeproiq_bucket_bid": "[\t1000\t1\t10000\t3\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t10000\t2000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 1000, "roiq_bucket_bid": "[\t2000\t10\t]", \
                "roiq_bucket_cpm": "[\t2000\t10000\t5000\t20000\t]", \
                "ctrq_thr": 10000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]", "ad_cpm_top_thr_ratio": 1.2})
        ### roiq筛选
        bes_mvp_allocate_dict.append(**{"adv_dim": 3, "adv_key": "511", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 128, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 1000, "roiq_bucket_bid": "[\t2000\t10\t5000\t65\t]", \
                "roiq_bucket_cpm": "[\t2000\t10000\t5000\t20000\t]", \
                "ctrq_thr": 10000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]", "ad_cpm_top_thr_ratio": 1.0})
        bes_mvp_allocate_dict.append(**{"adv_dim": 13, "adv_key": "511", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 256, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 1000, "roiq_bucket_bid": "[\t2000\t1\t5000\t4\t]", \
                "roiq_bucket_cpm": "[\t2000\t1000\t5000\t2000\t]", \
                "ctrq_thr": 10000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]", "ad_cpm_top_thr_ratio": 1.0})
        bes_mvp_allocate_dict.append(**{"adv_dim": 23, "adv_key": "511", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 512, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 1000, "roiq_bucket_bid": "[\t2000\t1\t5000\t4\t]", \
                "roiq_bucket_cpm": "[\t2000\t1000\t5000\t2000\t]", \
                "ctrq_thr": 10000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]", "ad_cpm_top_thr_ratio": 2.0})
        ### ctrq筛选
        bes_mvp_allocate_dict.append(**{"adv_dim": 4, "adv_key": "61111111", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 128, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 10000, "roiq_bucket_bid": "[\t2000\t10\t5000\t20\t]", \
                "roiq_bucket_cpm": "[\t2000\t10000\t5000\t20000\t]", \
                "ctrq_thr": 5000, "ctrq_bucket_bid": "[\t20000\t2\t]", \
                "ctrq_bucket_cpm": "[\t20000\t2000\t]", "ad_cpm_top_thr_ratio": 1.0})
        bes_mvp_allocate_dict.append(**{"adv_dim": 14, "adv_key": "61111111", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 256, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 10000, "roiq_bucket_bid": "[\t2000\t10\t5000\t20\t]", \
                "roiq_bucket_cpm": "[\t2000\t10000\t5000\t20000\t]", \
                "ctrq_thr": 5000, "ctrq_bucket_bid": "[\t20000\t1\t]", \
                "ctrq_bucket_cpm": "[\t20000\t1000\t]", "ad_cpm_top_thr_ratio": 1.0})
        bes_mvp_allocate_dict.append(**{"adv_dim": 24, "adv_key": "61111111", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 512, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 10000, "roiq_bucket_bid": "[\t2000\t10\t5000\t20\t]", \
                "roiq_bucket_cpm": "[\t2000\t10000\t5000\t20000\t]", \
                "ctrq_thr": 5000, "ctrq_bucket_bid": "[\t20000\t1\t]", \
                "ctrq_bucket_cpm": "[\t20000\t1000\t]", "ad_cpm_top_thr_ratio": 1.8})
        ### 补余被退场
        bes_mvp_allocate_dict.append(**{"adv_dim": 4, "adv_key": "71111111", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 128, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 10000, "roiq_bucket_bid": "[\t2000\t10\t5000\t20\t]", \
                "roiq_bucket_cpm": "[\t2000\t10000\t5000\t20000\t]", \
                "ctrq_thr": 20000, "ctrq_bucket_bid": "[\t30000\t1\t]", \
                "ctrq_bucket_cpm": "[\t20000\t1000\t]", "ad_cpm_top_thr_ratio": 1.0})
        self.t.feedas.setReloadFile(BesMvpAllocateDict, bes_mvp_allocate_dict)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### ocpm广告标记词表
        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id": 0, "unit_id": 511})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        ### ocpm圈媒体
        bes_ocpc_to_ocpm_media_dict = BesOcpcToOcpmMediaDict()
        bes_ocpc_to_ocpm_media_dict.append(**{"cmatch": 666, "app_sid": '123', "tu": '456'})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMediaDict, bes_ocpc_to_ocpm_media_dict)

        ### 端智能黑白名单
        mt_comp_blacklist_dict = MtCompBlacklistDict()
        mt_comp_blacklist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompBlacklistDict, mt_comp_blacklist_dict)

        mt_comp_whitelist_dict = MtCompWhitelistDict()
        mt_comp_whitelist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompWhitelistDict, mt_comp_whitelist_dict)

        mt_comp_level_new_dict = MtCompLevelNewDict()
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "11111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":20000, "roiq_thr":200, "pv_limit":10, "obid_thr":1000, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 3, \
                "deeproiq_thr":100, "roiq_thr":100, "pv_limit":10, "obid_thr":100, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.8})
        mt_comp_level_new_dict.append(**{"dim": 1, "mt_comp_info": "21111111_0_1288tu", "comp_level": 2, \
                "deeproiq_thr":100, "roiq_thr":10, "pv_limit":10, "obid_thr":100, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.9})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":100, "roiq_thr":20, "pv_limit":10, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 3, "mt_comp_info": "31111111_1", "comp_level": 3, \
                "deeproiq_thr":50000, "roiq_thr":80000, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":200, "roiq_thr":200, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.3})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":200, "roiq_thr":100, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 0.8, \
                "adv_price_ratio": 0.4})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "41111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":30000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":50000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":800, "roiq_thr":100, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "51111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":300, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "61111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":300, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "71111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":10000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":50, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "81111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":10000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":50000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":30, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "91111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":10000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":50000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":30000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, mt_comp_level_new_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.19})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### 报价上下界词表
        bes_mvp_tu_adcpm_thr_dict = BesMvpTuAdcpmThrDict()
        bes_mvp_tu_adcpm_thr_dict.append(**{"tu":"1288_tu", "ad_cpm_thr":"10000000", "low_ad_cpm_thr":"400000"})
        self.t.feedas.setReloadFile(BesMvpTuAdcpmThrDict, bes_mvp_tu_adcpm_thr_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### deeproiq
        results_deeproiq = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.07, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.09, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        ###### 端智能词表
        #### adv1 深度广告, 走roiq兜底逻辑
        exp_str = "hit mid_level: adv[11111111], minging_type[0], tu[1288tu] "\
                "get deeproiq_thr[20000] roiq_thr[200], pv_limit[10], "\
                "obid_thr[1000], adcpm_ratio[1.50], price_ratio[1.20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[11111111] roiq judge, roiq[2000] is upper then roiq_thr[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "level_new_dict mid->adv[11111111] deeproiq[10000] roiq[2000] ocpc_bid[1500] "\
                "after adjust mt_comp_level[2] adcpm_ratio[1.50] price_ratio[1.20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #### adv2 深度广告, 走deeproiq高档逻辑
        exp_str = "hit high_level: adv[21111111], minging_type[0], tu[1288tu] "\
                "get deeproiq_thr[100] roiq_thr[100], pv_limit[10], "\
                "obid_thr[100], adcpm_ratio[1.10], price_ratio[0.80]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[21111111] ocpc_deep deep_roiq[20000] is upper then deeproiq_thr[100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "level_new_dict high->adv[21111111] deeproiq[20000] roiq[4000] ocpc_bid[1500] "\
                "after adjust mt_comp_level[3] adcpm_ratio[1.10] price_ratio[0.80]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        #### adv3 深度广告 走deeproiq中档逻辑
        exp_str = "hit high_level: adv[31111111], minging_type[1], tu[1288tu] "\
                "get deeproiq_thr[50000] roiq_thr[80000], pv_limit[8], "\
                "obid_thr[100], adcpm_ratio[1.50], price_ratio[1.20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[31111111] not hit high_level"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hit mid_level: adv[31111111], minging_type[1], tu[1288tu] "\
                "get deeproiq_thr[200] roiq_thr[200], pv_limit[8], "\
                "obid_thr[100], adcpm_ratio[1.30], price_ratio[0.30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[31111111] ocpc_deep deep_roiq[30000] is upper then deeproiq_thr[200]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "level_new_dict mid->adv[31111111] deeproiq[30000] roiq[2000] ocpc_bid[1500] "\
                "after adjust mt_comp_level[2] adcpm_ratio[1.30] price_ratio[0.30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        #### adv4 深度广告 走deeproiq低档逻辑
        exp_str = "hit high_level: adv[41111111], minging_type[1], tu[1288tu] "\
                "get deeproiq_thr[80000] roiq_thr[30000], pv_limit[8], "\
                "obid_thr[20], adcpm_ratio[1.40], price_ratio[1.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[41111111] not hit high_level"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hit mid_level: adv[41111111], minging_type[1], tu[1288tu] "\
                "get deeproiq_thr[80000] roiq_thr[50000], pv_limit[8], "\
                "obid_thr[20], adcpm_ratio[1.40], price_ratio[1.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[41111111] not hit mid_level"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "hit low_level: adv[41111111], minging_type[1], tu[1288tu] "\
                "get deeproiq_thr[800] roiq_thr[100], pv_limit[8], "\
                "obid_thr[20], adcpm_ratio[1.40], price_ratio[1.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[41111111] ocpc_deep deep_roiq[40000] is upper then deeproiq_thr[800]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "level_new_dict low->adv[41111111] deeproiq[40000] roiq[4000] ocpc_bid[1500] "\
                "after adjust mt_comp_level[1] adcpm_ratio[1.40] price_ratio[1.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #### adv6 浅层广告 走roiq高档逻辑
        exp_str = "level_new_dict high->adv[61111111] deeproiq[60000] roiq[2000] ocpc_bid[1500] "\
                "after adjust mt_comp_level[3] adcpm_ratio[1.23] price_ratio[1.21]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #### adv7 浅层广告 走roiq中档逻辑
        exp_str = "level_new_dict mid->adv[71111111] deeproiq[70000] roiq[2000] ocpc_bid[1500] "\
                "after adjust mt_comp_level[2] adcpm_ratio[1.20] price_ratio[0.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #### adv8 浅层广告 走roiq低档逻辑
        exp_str = "level_new_dict low->adv[81111111] deeproiq[80000] roiq[2000] ocpc_bid[1500] "\
                "after adjust mt_comp_level[1] adcpm_ratio[1.10] price_ratio[0.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ### k_field
        exp_str = "adv idea_id[211] add mt_comp_level[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv idea_id[511] add mt_comp_level[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        ### simulation
        exp_str = "mt_comp_level_simu: pv_mt_comp_whitelist[0], pv_mt_comp_blacklist[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[211], reach_adjust_coe_boost[1.00] mt_comp_level[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[111], reach_adjust_coe_boost[1.00] mt_comp_level[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_3(self):
        """
        1. 端智能黑名单升级到cmatch维度
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
                "search_id":1,
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top1_move":"1",
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v2":"1",
            "DYNC_fix_freq_control_new":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_add_mt_comp_level_kfield":"1",
            "DYNC_mt_comp_level_simu_log":"1",
            "DYNC_add_mt_comp_level_asp_log":"1",
            "DYNC_mvp_add_boost_type_k_field":"1",
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_bes_mt_comp_level_new":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
            "DYNC_enable_mt_comp_blacklist_new":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, \
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":20000, \
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":30000, \
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":27, "deep_ocpc_bid":10000, \
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{ \
                    "bes_boost_info": {"bes_boost_id": 128416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 154016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{ \
                        "bes_boost_info": {"bes_boost_id": 179616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":811, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id":811,
                "winfo_id": 811, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":911, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id":911,
                "winfo_id": 911, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### ocpm广告标记词表
        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id": 0, "unit_id": 511})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        ### ocpm圈媒体
        bes_ocpc_to_ocpm_media_dict = BesOcpcToOcpmMediaDict()
        bes_ocpc_to_ocpm_media_dict.append(**{"cmatch": 666, "app_sid": '123', "tu": '456'})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMediaDict, bes_ocpc_to_ocpm_media_dict)

        ### 端智能黑白名单
        mt_comp_blacklist_dict = MtCompBlacklistDict()
        mt_comp_blacklist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompBlacklistDict, mt_comp_blacklist_dict)

        ### 端智能黑名单新
        mt_comp_blacklist_new_dict = MtCompBlacklistNewDict()
        mt_comp_blacklist_new_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288tu", "p_id": -1, "c_id": -1})
        self.t.feedas.setReloadFile(MtCompBlacklistNewDict, mt_comp_blacklist_new_dict)

        mt_comp_whitelist_dict = MtCompWhitelistDict()
        mt_comp_whitelist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompWhitelistDict, mt_comp_whitelist_dict)

        mt_comp_level_new_dict = MtCompLevelNewDict()
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "11111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":20000, "roiq_thr":200, "pv_limit":10, "obid_thr":1000, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 3, \
                "deeproiq_thr":100, "roiq_thr":100, "pv_limit":10, "obid_thr":100, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.8})
        mt_comp_level_new_dict.append(**{"dim": 1, "mt_comp_info": "21111111_0_1288tu", "comp_level": 2, \
                "deeproiq_thr":100, "roiq_thr":10, "pv_limit":10, "obid_thr":100, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.9})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":100, "roiq_thr":20, "pv_limit":10, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 3, "mt_comp_info": "31111111_1", "comp_level": 3, \
                "deeproiq_thr":50000, "roiq_thr":80000, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":200, "roiq_thr":200, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.3})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":200, "roiq_thr":100, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 0.8, \
                "adv_price_ratio": 0.4})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "41111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":30000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":50000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":800, "roiq_thr":100, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "51111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":300, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "61111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":300, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "71111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":10000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":50, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "81111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":10000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":50000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":30, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "91111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":10000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":50000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":30000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, mt_comp_level_new_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.19})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### 报价上下界词表
        bes_mvp_tu_adcpm_thr_dict = BesMvpTuAdcpmThrDict()
        bes_mvp_tu_adcpm_thr_dict.append(**{"tu":"1288_tu", "ad_cpm_thr":"10000000", "low_ad_cpm_thr":"400000"})
        self.t.feedas.setReloadFile(BesMvpTuAdcpmThrDict, bes_mvp_tu_adcpm_thr_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### deeproiq
        results_deeproiq = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.07, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.09, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        ###### 黑名单词表
        exp_str = "appsid[1288_appsid] tu[1288tu] p_id[0] c_id[0] hit dict, pv_mt_comp_blacklist[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ### simulation
        exp_str = "mt_comp_level_simu: pv_mt_comp_whitelist[0], pv_mt_comp_blacklist[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_4(self):
        """
        1. 反向端智能
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
                "search_id":1,
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top1_move":"1",
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v2":"1",
            "DYNC_fix_freq_control_new":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_add_mt_comp_level_kfield":"1",
            "DYNC_mt_comp_level_simu_log":"1",
            "DYNC_add_mt_comp_level_asp_log":"1",
            "DYNC_mvp_add_boost_type_k_field":"1",
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_bes_mt_comp_level_new":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
            "DYNC_enable_mt_comp_blacklist_new":"1",
            "DYNC_add_mt_comp_revert_level":"1",
            "DYNC_effective_interaction_append_simu_log":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, \
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":20000, \
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":30000, \
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":27, "deep_ocpc_bid":10000, \
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{ \
                    "bes_boost_info": {"bes_boost_id": 128416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 154016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{ \
                        "bes_boost_info": {"bes_boost_id": 179616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":811, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id":811,
                "winfo_id": 811, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":911, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id":911,
                "winfo_id": 911, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### ocpm广告标记词表
        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id": 0, "unit_id": 511})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        ### ocpm圈媒体
        bes_ocpc_to_ocpm_media_dict = BesOcpcToOcpmMediaDict()
        bes_ocpc_to_ocpm_media_dict.append(**{"cmatch": 666, "app_sid": '123', "tu": '456'})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMediaDict, bes_ocpc_to_ocpm_media_dict)

        ### 端智能黑名单新
        mt_comp_blacklist_new_dict = MtCompBlacklistNewDict()
        mt_comp_blacklist_new_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288tu", "p_id": 10, "c_id": -1})
        self.t.feedas.setReloadFile(MtCompBlacklistNewDict, mt_comp_blacklist_new_dict)

        mt_comp_whitelist_dict = MtCompWhitelistDict()
        mt_comp_whitelist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompWhitelistDict, mt_comp_whitelist_dict)

        mt_comp_level_new_dict = MtCompLevelNewDict()
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "11111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":20000, "roiq_thr":200, "pv_limit":2, "obid_thr":10, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 3, \
                "deeproiq_thr":100, "roiq_thr":100, "pv_limit":10, "obid_thr":100, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.8})
        mt_comp_level_new_dict.append(**{"dim": 1, "mt_comp_info": "21111111_0_1288tu", "comp_level": 2, \
                "deeproiq_thr":100, "roiq_thr":10, "pv_limit":10, "obid_thr":100, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.9})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":100, "roiq_thr":20, "pv_limit":10, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 3, "mt_comp_info": "31111111_1", "comp_level": 3, \
                "deeproiq_thr":50000, "roiq_thr":80000, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":200, "roiq_thr":200, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.3})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":200, "roiq_thr":100, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 0.8, \
                "adv_price_ratio": 0.4})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "41111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":30000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":50000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":800, "roiq_thr":100, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "51111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":300, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "61111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":300, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "71111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":10000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":80000, "roiq_thr":5000, "pv_limit":2, "obid_thr":10, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "81111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":10000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":50000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":30, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "91111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":10000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":50000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":30000, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, mt_comp_level_new_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.19})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### 报价上下界词表
        bes_mvp_tu_adcpm_thr_dict = BesMvpTuAdcpmThrDict()
        bes_mvp_tu_adcpm_thr_dict.append(**{"tu":"1288_tu", "ad_cpm_thr":"10000000", "low_ad_cpm_thr":"400000"})
        self.t.feedas.setReloadFile(BesMvpTuAdcpmThrDict, bes_mvp_tu_adcpm_thr_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### deeproiq
        results_deeproiq = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.07, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.09, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        #### adv1 深层广告 走roiq反端智能档逻辑
        exp_str = "adv[11111111] ocpc_deep deep_roiq[10000] is lower then deeproiq_thr[20000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "level_new_dict revert->adv[11111111] deeproiq[10000] roiq[2000] ocpc_bid[1500] "\
                "after adjust mt_comp_level[1003] adcpm_ratio[1.50] price_ratio[1.20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        #### adv7 浅层广告 走roiq反端智能档逻辑
        exp_str = "adv[71111111] roiq judge, roiq[2000] is lower then roiq_thr[5000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "level_new_dict revert->adv[71111111] deeproiq[70000] roiq[2000] ocpc_bid[1500] "\
                "after adjust mt_comp_level[1003] adcpm_ratio[1.10] price_ratio[0.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ### simulation
        exp_str = "mt_comp_level_simu: pv_mt_comp_whitelist[0], pv_mt_comp_blacklist[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[111], reach_adjust_coe_boost[1.00] mt_comp_level[1003]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "simu_log->adv[911], mock_cvrq[0], effective_q_whitelist[0_0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_5(self):
        """
        1. 端智能 + bidding tac统一框架
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"refresh_state", "value":"2" },' \
                             '{"key":"ori_fc_ratio","value":"0.60"},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
                "search_id":1,
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top1_move":"1",
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v2":"1",
            "DYNC_fix_freq_control_new":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_add_mt_comp_level_kfield":"1",
            "DYNC_mt_comp_level_simu_log":"1",
            "DYNC_add_mt_comp_level_asp_log":"1",
            "DYNC_mvp_add_boost_type_k_field":"1",
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_bes_mt_comp_level_new":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
            "DYNC_enable_mt_comp_blacklist_new":"1",
            "DYNC_add_mt_comp_revert_level":"1",
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
            "DYNC_bes_compet_boost_abcs": "1",
            "DYNC_bes_compet_boost_biaoji": "1",
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_enable_bes_deviceid_pv_group": "1",
            "DYNC_enable_redis_cluster": "1",
            "DYNC_enable_unified_division": "1",
            "DYNC_rec_reason_us_freq_data": "1",
            "DYNC_enable_call_to_action_tag_asp": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)
        
        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, \
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":20000, \
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":30000, \
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":27, "deep_ocpc_bid":10000, \
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{ \
                    "bes_boost_info": {"bes_boost_id": 128416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 154016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{ \
                        "bes_boost_info": {"bes_boost_id": 179616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":811, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id":811,
                "winfo_id": 811, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":911, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id":911,
                "winfo_id": 911, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### ocpm广告标记词表
        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id": 0, "unit_id": 511})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        ### ocpm圈媒体
        bes_ocpc_to_ocpm_media_dict = BesOcpcToOcpmMediaDict()
        bes_ocpc_to_ocpm_media_dict.append(**{"cmatch": 666, "app_sid": '123', "tu": '456'})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMediaDict, bes_ocpc_to_ocpm_media_dict)

        ### 端智能黑名单新
        mt_comp_blacklist_new_dict = MtCompBlacklistNewDict()
        mt_comp_blacklist_new_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288tu", "p_id": 10, "c_id": -1})
        self.t.feedas.setReloadFile(MtCompBlacklistNewDict, mt_comp_blacklist_new_dict)

        mt_comp_whitelist_dict = MtCompWhitelistDict()
        mt_comp_whitelist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompWhitelistDict, mt_comp_whitelist_dict)

        mt_comp_level_new_dict = MtCompLevelNewDict()
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "11111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":0, "roiq_thr":5, "pv_limit":1, "obid_thr":10, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 3, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":1, "obid_thr":100, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.8})
        mt_comp_level_new_dict.append(**{"dim": 1, "mt_comp_info": "21111111_0_1288tu", "comp_level": 2, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":3, "obid_thr":100, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.9})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":100, "roiq_thr":2, "pv_limit":5, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 3, "mt_comp_info": "31111111_1", "comp_level": 3, \
                "deeproiq_thr":50000, "roiq_thr":8, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":200, "roiq_thr":2, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.3})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":200, "roiq_thr":1, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 0.8, \
                "adv_price_ratio": 0.4})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "41111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":800, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "51111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "61111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "71111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":2, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":4, "obid_thr":10, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "81111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "91111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, mt_comp_level_new_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.19})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### 报价上下界词表
        bes_mvp_tu_adcpm_thr_dict = BesMvpTuAdcpmThrDict()
        bes_mvp_tu_adcpm_thr_dict.append(**{"tu":"1288_tu", "ad_cpm_thr":"10000000", "low_ad_cpm_thr":"400000"})
        self.t.feedas.setReloadFile(BesMvpTuAdcpmThrDict, bes_mvp_tu_adcpm_thr_dict)

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":11111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":21111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":31111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":41111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":51111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":61111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":71111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":81111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":91111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288tu',
            "bes_compet_shuaci_bucket":"[\t0\t1\t4\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### tu_userid_division_dict词表
        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":11111111, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)
        
        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":11111111, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### deeproiq
        results_deeproiq = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.07, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.09, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        ###### 端智能词表
        #### adv1 深度广告, 走反向端智能逻辑
        exp_str = "hit revert_level: adv[11111111], minging_type[0], tu[1288tu] "\
                "get deeproiq_thr[0] roiq_thr[5], pv_limit[1], "\
                "obid_thr[10], adcpm_ratio[1.50], price_ratio[1.20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "unified_division framework set mt_comp_ad_cpm_ratio[1.50] mt_comp_price_ratio[1.20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "level_new_dict revert->adv[11111111] deeproiq[10000] roiq[2000] ocpc_bid[1500] "\
                "after adjust mt_comp_level[1003] adcpm_ratio[1.50] price_ratio[1.20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        #### adv2 深度广告, 走deeproiq高档逻辑
        exp_str = "deviceid_pv[3] is higher than pv_limit[1] or "\
                "ocpc_bid[1500] is lower than obid_thr[100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[21111111] ocpc_deep deep_roiq[20000] is upper then deeproiq_thr[100]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "level_new_dict mid->adv[21111111] deeproiq[20000] roiq[4000] ocpc_bid[1500] "\
                "after adjust mt_comp_level[2] adcpm_ratio[1.20] price_ratio[0.90]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        #### adv4 深度广告 走deeproiq低档逻辑
        exp_str = "hit high_level: adv[41111111], minging_type[1], tu[1288tu] "\
                "get deeproiq_thr[80000] roiq_thr[3], pv_limit[8], "\
                "obid_thr[20], adcpm_ratio[1.40], price_ratio[1.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[41111111] roiq bucket judge, roiq_bucket[3] is upper then roiq_thr[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "unified_division framework set mt_comp_ad_cpm_ratio[1.40] mt_comp_price_ratio[1.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        #### adv6 浅层广告 走roiq高档逻辑
        exp_str = "unified_division framework set mt_comp_ad_cpm_ratio[1.23] mt_comp_price_ratio[1.21]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "level_new_dict high->adv[61111111] deeproiq[60000] roiq[2000] ocpc_bid[1500] "\
                "after adjust mt_comp_level[3] adcpm_ratio[1.23] price_ratio[1.21]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #### adv7 浅层广告
        exp_str = "deviceid_pv[3] is lower than pv_limit[4] or "\
                "ocpc_bid[1500] is lower than obid_thr[10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[71111111] not hit revert_level"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #### adv8 浅层广告 走roiq低档逻辑
        exp_str = "hit high_level: adv[81111111], minging_type[1], tu[1288tu] "\
                "get deeproiq_thr[80000] roiq_thr[1], pv_limit[8], "\
                "obid_thr[20], adcpm_ratio[1.23], price_ratio[1.21]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "level_new_dict high->adv[81111111] deeproiq[80000] roiq[2000] ocpc_bid[1500] "\
                "after adjust mt_comp_level[3] adcpm_ratio[1.23] price_ratio[1.21]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #### adv1 资源分配框架
        exp_str = "hit tu_userid_division_dict adv[11111111] tu[1288tu] shuaci_level[2], roiq_bucket[2] "\
                "explore_ratio[2.50], mt_comp_ad_cpm_ratio[1.50] ee_ratio[1.67]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        #### adv3 资源分配框架
        exp_str = "hit tu_userid_division_dict adv[31111111] tu[1288tu] shuaci_level[2], roiq_bucket[3] "\
                "explore_ratio[2.50], mt_comp_ad_cpm_ratio[1.30] ee_ratio[1.92]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_6(self):
        """
        1. 端智能 ctrq cali 
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"refresh_state", "value":"2" },' \
                             '{"key":"ori_fc_ratio","value":"0.60"},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
                "search_id":1,
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top1_move":"1",
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v2":"1",
            "DYNC_fix_freq_control_new":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_add_mt_comp_level_kfield":"1",
            "DYNC_mt_comp_level_simu_log":"1",
            "DYNC_add_mt_comp_level_asp_log":"1",
            "DYNC_mvp_add_boost_type_k_field":"1",
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_bes_mt_comp_level_new":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
            "DYNC_enable_mt_comp_blacklist_new":"1",
            "DYNC_add_mt_comp_revert_level":"1",
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
            "DYNC_bes_compet_boost_abcs": "1",
            "DYNC_bes_compet_boost_biaoji": "1",
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_enable_bes_deviceid_pv_group": "1",
            "DYNC_enable_redis_cluster": "1",
            "DYNC_enable_unified_division": "1",
            "DYNC_rec_reason_us_freq_data": "1",
            "DYNC_enable_call_to_action_tag_asp": "1",
            "DYNC_bes_mt_comp_tu_level_qcali" : "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)
        
        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, \
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":20000, \
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":30000, \
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":27, "deep_ocpc_bid":10000, \
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{ \
                    "bes_boost_info": {"bes_boost_id": 128416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 154016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{ \
                        "bes_boost_info": {"bes_boost_id": 179616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":811, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id":811,
                "winfo_id": 811, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":911, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id":911,
                "winfo_id": 911, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### ocpm广告标记词表
        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id": 0, "unit_id": 511})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        ### ocpm圈媒体
        bes_ocpc_to_ocpm_media_dict = BesOcpcToOcpmMediaDict()
        bes_ocpc_to_ocpm_media_dict.append(**{"cmatch": 666, "app_sid": '123', "tu": '456'})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMediaDict, bes_ocpc_to_ocpm_media_dict)

        ### 端智能黑名单新
        mt_comp_blacklist_new_dict = MtCompBlacklistNewDict()
        mt_comp_blacklist_new_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288tu", "p_id": 10, "c_id": -1})
        self.t.feedas.setReloadFile(MtCompBlacklistNewDict, mt_comp_blacklist_new_dict)

        mt_comp_whitelist_dict = MtCompWhitelistDict()
        mt_comp_whitelist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompWhitelistDict, mt_comp_whitelist_dict)

        mt_comp_level_new_dict = MtCompLevelNewDict()
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "11111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":0, "roiq_thr":5, "pv_limit":1, "obid_thr":10, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 3, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":1, "obid_thr":100, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.8})
        mt_comp_level_new_dict.append(**{"dim": 1, "mt_comp_info": "21111111_0_1288tu", "comp_level": 2, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":3, "obid_thr":100, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.9})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":100, "roiq_thr":2, "pv_limit":5, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 3, "mt_comp_info": "31111111_1", "comp_level": 3, \
                "deeproiq_thr":50000, "roiq_thr":8, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":200, "roiq_thr":2, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.3})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":200, "roiq_thr":1, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 0.8, \
                "adv_price_ratio": 0.4})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "41111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":800, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "51111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "61111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "71111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":2, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":4, "obid_thr":10, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "81111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "91111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, mt_comp_level_new_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.19})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### 报价上下界词表
        bes_mvp_tu_adcpm_thr_dict = BesMvpTuAdcpmThrDict()
        bes_mvp_tu_adcpm_thr_dict.append(**{"tu":"1288_tu", "ad_cpm_thr":"10000000", "low_ad_cpm_thr":"400000"})
        self.t.feedas.setReloadFile(BesMvpTuAdcpmThrDict, bes_mvp_tu_adcpm_thr_dict)

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":11111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":21111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":31111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":41111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":51111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":61111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":71111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":81111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":91111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288tu',
            "bes_compet_shuaci_bucket":"[\t0\t1\t4\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### tu_userid_division_dict词表
        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":11111111, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)
        
        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":11111111, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

        ### tu_level_qcli词表
        mt_comp_tu_level_qcali_dict = MtCompTuLevelQcaliDIct()
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 2, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 3, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.5\t]"
                    })    
        self.t.feedas.setReloadFile(MtCompTuLevelQcaliDIct, mt_comp_tu_level_qcali_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### deeproiq
        results_deeproiq = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.07, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.09, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str_list = ["Dict MtCompTuLevelQcaliDIct cannot find comp_level[1003], tu[1288tu], x[0.010000]",
                        "Dict MtCompTuLevelQcaliDIct comp_level[2], tu[1288tu], bin_idx[0], x[0.010000], x range found, a[0.100000], b[0.200000], cali_x[0.201000]",
                        "Dict MtCompTuLevelQcaliDIct comp_level[3], tu[1288tu], bin_idx[0], x[0.010000], x range found, a[0.100000], b[0.500000], cali_x[0.501000]",
                        "before calibration adv[211], tu_id[1288tu], user_id[21111111], unit_id[211], fctrq[0.010000], ctrq[10000], comp_level[2]",
                        "after calibration adv[211], tu_id[1288tu], user_id[21111111], unit_id[211], fctrq[0.201000], truncate_fctrq[0.201000], ctrq[201000], comp_level[2]"]
        for exp_str in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_7(self):
        """
        1. 端智能 ctrq cali 在线化
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"refresh_state", "value":"2" },' \
                             '{"key":"ori_fc_ratio","value":"0.60"},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
                "search_id":1,
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top1_move":"1",
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v2":"1",
            "DYNC_fix_freq_control_new":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_add_mt_comp_level_kfield":"1",
            "DYNC_mt_comp_level_simu_log":"1",
            "DYNC_add_mt_comp_level_asp_log":"1",
            "DYNC_mvp_add_boost_type_k_field":"1",
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_bes_mt_comp_level_new":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
            "DYNC_enable_mt_comp_blacklist_new":"1",
            "DYNC_add_mt_comp_revert_level":"1",
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
            "DYNC_bes_compet_boost_abcs": "1",
            "DYNC_bes_compet_boost_biaoji": "1",
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_enable_bes_deviceid_pv_group": "1",
            "DYNC_enable_redis_cluster": "1",
            "DYNC_enable_unified_division": "1",
            "DYNC_rec_reason_us_freq_data": "1",
            "DYNC_enable_call_to_action_tag_asp": "1",
            "DYNC_bes_mt_comp_tu_level_qcali": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware_fix_pricesortq": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=process_xbox_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        
        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, \
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":20000, \
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":30000, \
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":27, "deep_ocpc_bid":10000, \
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{ \
                    "bes_boost_info": {"bes_boost_id": 128416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 154016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{ \
                        "bes_boost_info": {"bes_boost_id": 179616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":811, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id":811,
                "winfo_id": 811, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":911, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id":911,
                "winfo_id": 911, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### ocpm广告标记词表
        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id": 0, "unit_id": 511})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        ### ocpm圈媒体
        bes_ocpc_to_ocpm_media_dict = BesOcpcToOcpmMediaDict()
        bes_ocpc_to_ocpm_media_dict.append(**{"cmatch": 666, "app_sid": '123', "tu": '456'})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMediaDict, bes_ocpc_to_ocpm_media_dict)

        ### 端智能黑名单新
        mt_comp_blacklist_new_dict = MtCompBlacklistNewDict()
        mt_comp_blacklist_new_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288tu", "p_id": 10, "c_id": -1})
        self.t.feedas.setReloadFile(MtCompBlacklistNewDict, mt_comp_blacklist_new_dict)

        mt_comp_whitelist_dict = MtCompWhitelistDict()
        mt_comp_whitelist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompWhitelistDict, mt_comp_whitelist_dict)

        mt_comp_level_new_dict = MtCompLevelNewDict()
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "11111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":0, "roiq_thr":5, "pv_limit":1, "obid_thr":10, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 3, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":1, "obid_thr":100, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.8})
        mt_comp_level_new_dict.append(**{"dim": 1, "mt_comp_info": "21111111_0_1288tu", "comp_level": 2, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":3, "obid_thr":100, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.9})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":100, "roiq_thr":2, "pv_limit":5, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 3, "mt_comp_info": "31111111_1", "comp_level": 3, \
                "deeproiq_thr":50000, "roiq_thr":8, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":200, "roiq_thr":2, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.3})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":200, "roiq_thr":1, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 0.8, \
                "adv_price_ratio": 0.4})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "41111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":800, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "51111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "61111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "71111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":2, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":4, "obid_thr":10, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "81111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "91111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, mt_comp_level_new_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.19})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### 报价上下界词表
        bes_mvp_tu_adcpm_thr_dict = BesMvpTuAdcpmThrDict()
        bes_mvp_tu_adcpm_thr_dict.append(**{"tu":"1288_tu", "ad_cpm_thr":"10000000", "low_ad_cpm_thr":"400000"})
        self.t.feedas.setReloadFile(BesMvpTuAdcpmThrDict, bes_mvp_tu_adcpm_thr_dict)

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":11111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":21111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":31111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":41111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":51111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":61111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":71111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":81111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":91111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288tu',
            "bes_compet_shuaci_bucket":"[\t0\t1\t4\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### tu_userid_division_dict词表
        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":11111111, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)
        
        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":11111111, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

        ### tu_level_qcli词表
        mt_comp_tu_level_qcali_dict = MtCompTuLevelQcaliDIct()
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 2, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 3, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.5\t]"
                    })    
        self.t.feedas.setReloadFile(MtCompTuLevelQcaliDIct, mt_comp_tu_level_qcali_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### deeproiq
        results_deeproiq = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.07, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.09, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)

        bes_cache_aware_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"1"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"2"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"3"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ] + [
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"20"
                }
            }      
        ] * 250
        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesCompLevelAwareXbox_MapperData(len(bes_cache_aware_xbox_data), bes_cache_aware_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str_list = ["appsid[1288_appsid] tu[1288tu] p_id[0] c_id[0] not hit dict",
                        "add SLOT_COMPLELVEL slotid is [1900], schema is [1], feasign is [4902172125712279858]",
                        "add slot SLOT_UNITID_COMPLELVEL slotid is [1901], feasign is [10668464568868812213]",
                        "register_request table_name:bes-comp-level-aware-xbox",
                        "BesCompLevelAware fill request key query[4902172125712279858]",
                        "BesCompLevelAware fill request key pair[10668464568868812213]",
                        "BesCompLevelAware parse response key query[4902172125712279858]",
                        "comp_level_aware_fea_info key[4902172125712279858] extract xbox result find val[100]",
                        "adv [111], comp_level [1], wight_sum [0.151367]",
                        "ori_digit is [-4.595120], comp_level_weight is [0.195312]"]
        for exp_str in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_8(self):
        """
        1. 端智能 ctrq 降档
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"refresh_state", "value":"2" },' \
                             '{"key":"ori_fc_ratio","value":"0.60"},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
                "search_id":1,
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top1_move":"1",
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v2":"1",
            "DYNC_fix_freq_control_new":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_add_mt_comp_level_kfield":"1",
            "DYNC_mt_comp_level_simu_log":"1",
            "DYNC_add_mt_comp_level_asp_log":"1",
            "DYNC_mvp_add_boost_type_k_field":"1",
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_bes_mt_comp_level_new":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
            "DYNC_enable_mt_comp_blacklist_new":"1",
            "DYNC_add_mt_comp_revert_level":"1",
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
            "DYNC_bes_compet_boost_abcs": "1",
            "DYNC_bes_compet_boost_biaoji": "1",
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_enable_bes_deviceid_pv_group": "1",
            "DYNC_enable_redis_cluster": "1",
            "DYNC_enable_unified_division": "1",
            "DYNC_rec_reason_us_freq_data": "1",
            "DYNC_enable_call_to_action_tag_asp": "1",
            "DYNC_bes_mt_comp_tu_level_qcali": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware_fix_pricesortq": "1",
            "DYNC_enable_bes_comp_level_aware_down_level" : "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=process_xbox_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        
        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, \
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":20000, \
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":30000, \
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":27, "deep_ocpc_bid":10000, \
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{ \
                    "bes_boost_info": {"bes_boost_id": 128416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 154016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{ \
                        "bes_boost_info": {"bes_boost_id": 179616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":811, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id":811,
                "winfo_id": 811, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":911, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id":911,
                "winfo_id": 911, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### ocpm广告标记词表
        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id": 0, "unit_id": 511})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        ### ocpm圈媒体
        bes_ocpc_to_ocpm_media_dict = BesOcpcToOcpmMediaDict()
        bes_ocpc_to_ocpm_media_dict.append(**{"cmatch": 666, "app_sid": '123', "tu": '456'})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMediaDict, bes_ocpc_to_ocpm_media_dict)

        ### 端智能黑名单新
        mt_comp_blacklist_new_dict = MtCompBlacklistNewDict()
        mt_comp_blacklist_new_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288tu", "p_id": 10, "c_id": -1})
        self.t.feedas.setReloadFile(MtCompBlacklistNewDict, mt_comp_blacklist_new_dict)

        mt_comp_whitelist_dict = MtCompWhitelistDict()
        mt_comp_whitelist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompWhitelistDict, mt_comp_whitelist_dict)

        mt_comp_level_new_dict = MtCompLevelNewDict()
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "11111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":0, "roiq_thr":5, "pv_limit":1, "obid_thr":10, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 3, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":1, "obid_thr":100, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.8})
        mt_comp_level_new_dict.append(**{"dim": 1, "mt_comp_info": "21111111_0_1288tu", "comp_level": 2, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":3, "obid_thr":100, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.9})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":100, "roiq_thr":2, "pv_limit":5, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 3, "mt_comp_info": "31111111_1", "comp_level": 3, \
                "deeproiq_thr":50000, "roiq_thr":8, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":200, "roiq_thr":2, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.3})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":200, "roiq_thr":1, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 0.8, \
                "adv_price_ratio": 0.4})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "41111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":800, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "51111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "61111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "71111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":2, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":4, "obid_thr":10, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "81111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "91111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, mt_comp_level_new_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.19})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### 报价上下界词表
        bes_mvp_tu_adcpm_thr_dict = BesMvpTuAdcpmThrDict()
        bes_mvp_tu_adcpm_thr_dict.append(**{"tu":"1288_tu", "ad_cpm_thr":"10000000", "low_ad_cpm_thr":"400000"})
        self.t.feedas.setReloadFile(BesMvpTuAdcpmThrDict, bes_mvp_tu_adcpm_thr_dict)

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":11111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":21111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":31111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":41111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":51111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":61111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":71111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":81111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":91111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288tu',
            "bes_compet_shuaci_bucket":"[\t0\t1\t4\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### tu_userid_division_dict词表
        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":11111111, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)
        
        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":11111111, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

        ### tu_level_qcli词表
        mt_comp_tu_level_qcali_dict = MtCompTuLevelQcaliDIct()
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 2, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 3, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.5\t]"
                    })    
        self.t.feedas.setReloadFile(MtCompTuLevelQcaliDIct, mt_comp_tu_level_qcali_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### deeproiq
        results_deeproiq = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.07, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.09, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)

        bes_cache_aware_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"1"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"2"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"3"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ] + [
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"20"
                }
            }      
        ] * 250
        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesCompLevelAwareXbox_MapperData(len(bes_cache_aware_xbox_data), bes_cache_aware_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str_list = ["success_count[7], total_count[10]",
                        "success_count[9], total_count[10]",
                        "complevelaware_success_rate[0.700000] less than threshold[0.800000]",
                        "complevelaware_success_rate[0.900000] over than threshold[0.800000]"]
        for exp_str in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_acb(self):
        """
        1. 端智能 acb control
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"refresh_state", "value":"2" },' \
                             '{"key":"ori_fc_ratio","value":"0.60"},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
                "search_id":1,
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top1_move":"1",
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v2":"1",
            "DYNC_fix_freq_control_new":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_add_mt_comp_level_kfield":"1",
            "DYNC_mt_comp_level_simu_log":"1",
            "DYNC_add_mt_comp_level_asp_log":"1",
            "DYNC_mvp_add_boost_type_k_field":"1",
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_bes_mt_comp_level_new":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
            "DYNC_enable_mt_comp_blacklist_new":"1",
            "DYNC_add_mt_comp_revert_level":"1",
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
            "DYNC_bes_compet_boost_abcs": "1",
            "DYNC_bes_compet_boost_biaoji": "1",
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_enable_bes_deviceid_pv_group": "1",
            "DYNC_enable_redis_cluster": "1",
            "DYNC_enable_unified_division": "1",
            "DYNC_rec_reason_us_freq_data": "1",
            "DYNC_enable_call_to_action_tag_asp": "1",
            "DYNC_bes_mt_comp_tu_level_qcali": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware_fix_pricesortq": "1",
            "DYNC_enable_bes_comp_level_aware_down_level": "1",
            "DYNC_mt_comp_acb_control":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=calc_score]." \
                "plugin_desc[plugin_name=mt_comp_exit].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=process_xbox_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        
        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, \
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":20000, \
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":30000, \
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":27, "deep_ocpc_bid":10000, \
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{ \
                    "bes_boost_info": {"bes_boost_id": 128416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 154016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{ \
                        "bes_boost_info": {"bes_boost_id": 179616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":811, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id":811,
                "winfo_id": 811, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":911, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id":911,
                "winfo_id": 911, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### ocpm广告标记词表
        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id": 0, "unit_id": 511})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        ### ocpm圈媒体
        bes_ocpc_to_ocpm_media_dict = BesOcpcToOcpmMediaDict()
        bes_ocpc_to_ocpm_media_dict.append(**{"cmatch": 666, "app_sid": '123', "tu": '456'})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMediaDict, bes_ocpc_to_ocpm_media_dict)

        ### 端智能黑名单新
        mt_comp_blacklist_new_dict = MtCompBlacklistNewDict()
        mt_comp_blacklist_new_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288tu", "p_id": 10, "c_id": -1})
        self.t.feedas.setReloadFile(MtCompBlacklistNewDict, mt_comp_blacklist_new_dict)

        mt_comp_whitelist_dict = MtCompWhitelistDict()
        mt_comp_whitelist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompWhitelistDict, mt_comp_whitelist_dict)

        mt_comp_level_new_dict = MtCompLevelNewDict()
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "11111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":0, "roiq_thr":5, "pv_limit":1, "obid_thr":10, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 3, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":1, "obid_thr":100, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.8})
        mt_comp_level_new_dict.append(**{"dim": 1, "mt_comp_info": "21111111_0_1288tu", "comp_level": 2, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":3, "obid_thr":100, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.9})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":100, "roiq_thr":2, "pv_limit":5, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 3, "mt_comp_info": "31111111_1", "comp_level": 3, \
                "deeproiq_thr":50000, "roiq_thr":8, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":200, "roiq_thr":2, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.3})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":200, "roiq_thr":1, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 0.8, \
                "adv_price_ratio": 0.4})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "41111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":800, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "51111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "61111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "71111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":2, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":4, "obid_thr":10, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "81111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "91111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, mt_comp_level_new_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.19})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### 报价上下界词表
        bes_mvp_tu_adcpm_thr_dict = BesMvpTuAdcpmThrDict()
        bes_mvp_tu_adcpm_thr_dict.append(**{"tu":"1288_tu", "ad_cpm_thr":"10000000", "low_ad_cpm_thr":"400000"})
        self.t.feedas.setReloadFile(BesMvpTuAdcpmThrDict, bes_mvp_tu_adcpm_thr_dict)

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":11111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":21111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":31111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":41111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":51111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":61111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":71111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":81111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":91111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288tu',
            "bes_compet_shuaci_bucket":"[\t0\t1\t4\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### tu_userid_division_dict词表
        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":11111111, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)
        
        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":11111111, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

        ### tu_level_qcli词表
        mt_comp_tu_level_qcali_dict = MtCompTuLevelQcaliDIct()
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 2, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 3, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.5\t]"
                    })    
        self.t.feedas.setReloadFile(MtCompTuLevelQcaliDIct, mt_comp_tu_level_qcali_dict)

        ### acb控制词表
        mt_comp_acb_control_dict = MtCompAcbControlDict()
        mt_comp_acb_control_dict.append(**{"tu":"1288tu", "acb_thr":"1000"})
        self.t.feedas.setReloadFile(MtCompAcbControlDict, mt_comp_acb_control_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### deeproiq
        results_deeproiq = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.07, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.09, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)

        bes_cache_aware_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"1"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"2"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"3"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ] + [
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"20"
                }
            }      
        ] * 250
        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesCompLevelAwareXbox_MapperData(len(bes_cache_aware_xbox_data), bes_cache_aware_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str_list = ["success_count[7], total_count[10]",
                        "success_count[9], total_count[10]",
                        "complevelaware_success_rate[0.700000] less than threshold[0.800000]",
                        "complevelaware_success_rate[0.900000] over than threshold[0.800000]"]
        for exp_str in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str_list = ["mt_comp_ori_ctrq[10000] recored original ctrq[10000]",
                        "tu[1288tu] hit mt_comp_acb_control_dict, find acp thr[1000]",
                        "before adv[211] bid[6] mt_comp_level[2] ctrq[200999] orig_ctrq[9999] ",
                        "bes_orig_ctrq[10000] mt_comp_orig_ctrq[10000]",
                        "adv[211] bid[6] is lower than acb_thr[1000], mt_comp_level set[0] ctrq[10000] ",
                        "orig_ctrq[10000] bes_orig_ctrq[10000] roll back mt_comp_orig_ctrq[10000]",
                        "before cali orig_ctrq is [10000], bes_orig_ctrq is [10000] "
                        "ctrq is [10000] mt_comp_level_str[0]",
                        "pricesort_q is [1000], ctrq is [10000]",
                        "for sort ratio: pricesort_q[1000], pricesort_q_before[1000], adv_sort_ratio[1.0]"]
        for exp_str in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_level(self):
        """
        1. 端智能 acb分level设定acb阈值
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"refresh_state", "value":"2" },' \
                             '{"key":"ori_fc_ratio","value":"0.60"},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
                "search_id":1,
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top1_move":"1",
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v2":"1",
            "DYNC_fix_freq_control_new":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_add_mt_comp_level_kfield":"1",
            "DYNC_mt_comp_level_simu_log":"1",
            "DYNC_add_mt_comp_level_asp_log":"1",
            "DYNC_mvp_add_boost_type_k_field":"1",
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_bes_mt_comp_level_new":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
            "DYNC_enable_mt_comp_blacklist_new":"1",
            "DYNC_add_mt_comp_revert_level":"1",
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
            "DYNC_bes_compet_boost_abcs": "1",
            "DYNC_bes_compet_boost_biaoji": "1",
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_enable_bes_deviceid_pv_group": "1",
            "DYNC_enable_redis_cluster": "1",
            "DYNC_enable_unified_division": "1",
            "DYNC_rec_reason_us_freq_data": "1",
            "DYNC_enable_call_to_action_tag_asp": "1",
            "DYNC_bes_mt_comp_tu_level_qcali": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware_fix_pricesortq": "1",
            "DYNC_enable_bes_comp_level_aware_down_level": "1",
            "DYNC_mt_comp_acb_control":"1",
            "DYNC_enable_acb_level_control":"1",
            "DYNC_mt_comp_tu_level_qcali_move":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=calc_score]." \
                "plugin_desc[plugin_name=mt_comp_exit].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=process_xbox_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        
        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, \
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":20000, \
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":30000, \
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":27, "deep_ocpc_bid":10000, \
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{ \
                    "bes_boost_info": {"bes_boost_id": 128416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 154016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{ \
                        "bes_boost_info": {"bes_boost_id": 179616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":811, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id":811,
                "winfo_id": 811, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":911, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id":911,
                "winfo_id": 911, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### ocpm广告标记词表
        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id": 0, "unit_id": 511})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        ### ocpm圈媒体
        bes_ocpc_to_ocpm_media_dict = BesOcpcToOcpmMediaDict()
        bes_ocpc_to_ocpm_media_dict.append(**{"cmatch": 666, "app_sid": '123', "tu": '456'})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMediaDict, bes_ocpc_to_ocpm_media_dict)

        ### 端智能黑名单新
        mt_comp_blacklist_new_dict = MtCompBlacklistNewDict()
        mt_comp_blacklist_new_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288tu", "p_id": 10, "c_id": -1})
        self.t.feedas.setReloadFile(MtCompBlacklistNewDict, mt_comp_blacklist_new_dict)

        mt_comp_whitelist_dict = MtCompWhitelistDict()
        mt_comp_whitelist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompWhitelistDict, mt_comp_whitelist_dict)

        mt_comp_level_new_dict = MtCompLevelNewDict()
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "11111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":0, "roiq_thr":5, "pv_limit":1, "obid_thr":10, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 3, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":1, "obid_thr":100, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.8})
        mt_comp_level_new_dict.append(**{"dim": 1, "mt_comp_info": "21111111_0_1288tu", "comp_level": 2, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":3, "obid_thr":100, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.9})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":100, "roiq_thr":2, "pv_limit":5, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 3, "mt_comp_info": "31111111_1", "comp_level": 3, \
                "deeproiq_thr":50000, "roiq_thr":8, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":200, "roiq_thr":2, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.3})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":200, "roiq_thr":1, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 0.8, \
                "adv_price_ratio": 0.4})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "41111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":800, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "51111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "61111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "71111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":2, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":4, "obid_thr":10, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "81111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "91111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, mt_comp_level_new_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.19})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### 报价上下界词表
        bes_mvp_tu_adcpm_thr_dict = BesMvpTuAdcpmThrDict()
        bes_mvp_tu_adcpm_thr_dict.append(**{"tu":"1288_tu", "ad_cpm_thr":"10000000", "low_ad_cpm_thr":"400000"})
        self.t.feedas.setReloadFile(BesMvpTuAdcpmThrDict, bes_mvp_tu_adcpm_thr_dict)

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":11111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":21111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":31111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":41111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":51111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":61111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":71111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":81111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":91111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288tu',
            "bes_compet_shuaci_bucket":"[\t0\t1\t4\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### tu_userid_division_dict词表
        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":11111111, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)
        
        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":11111111, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

        ### tu_level_qcli词表
        mt_comp_tu_level_qcali_dict = MtCompTuLevelQcaliDIct()
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 2, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 3, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.5\t]"
                    })    
        self.t.feedas.setReloadFile(MtCompTuLevelQcaliDIct, mt_comp_tu_level_qcali_dict)

        ### acb控制词表
        mt_comp_acb_control_dict = MtCompAcbControlDict()
        mt_comp_acb_control_dict.append(**{"tu":"1288tu", "acb_thr":"1000"})
        self.t.feedas.setReloadFile(MtCompAcbControlDict, mt_comp_acb_control_dict)

        ### acb分level控制词表
        mt_comp_acb_level_dict = MtCompAcbLevelDict()
        mt_comp_acb_level_dict.append(**{"tu":"1288tu", "acb_level_bucket":"[\t2\t1\t5\t2\t300\t3\t]"})
        self.t.feedas.setReloadFile(MtCompAcbLevelDict, mt_comp_acb_level_dict)

        ### tu_level_qcli词表
        mt_comp_tu_level_qcali_dict = MtCompTuLevelQcaliDIct()
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 2, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 3, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.5\t]"
                    })    
        self.t.feedas.setReloadFile(MtCompTuLevelQcaliDIct, mt_comp_tu_level_qcali_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### deeproiq
        results_deeproiq = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.07, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.09, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)

        bes_cache_aware_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"1"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"2"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"3"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ] + [
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"20"
                }
            }      
        ] * 250
        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesCompLevelAwareXbox_MapperData(len(bes_cache_aware_xbox_data), bes_cache_aware_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "hit mt_comp_acb_level_dict tu[1288tu]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trace acb_level_bucket_list acb_res[2] comp_level[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[411] find acb_level_bucket, bid[6] acb_res[2] comp_level[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "trace acb_level_bucket_list acb_res[5] comp_level[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[411] origin_comp_level[3] compare_level[2] final mt_comp_level[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[411] bid[6] mt_comp_level set[2] ctrq[10000] orig_ctrq[10000] "\
                "bes_orig_ctrq[10000] roll back mt_comp_orig_ctrq[10000] mt_comp_exit_status[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before cali orig_ctrq is [10000], bes_orig_ctrq is [10000] ctrq "\
                "is [10000] mt_comp_level_str[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "ori_digit is [-4.595120], comp_level_weight is [0.000000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before calibration adv[411], tu_id[1288tu], user_id[41111111], unit_id[411], fctrq[0.009999],"\
                " ctrq[9999], comp_level[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "Dict MtCompTuLevelQcaliDIct comp_level[2], tu[1288tu], bin_idx[0], x[0.009999], "\
                "x range found, a[0.100000], b[0.200000], cali_x[0.201000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after calibration adv[411], tu_id[1288tu], user_id[41111111], unit_id[411], fctrq[0.201000],"\
                " truncate_fctrq[0.201000], ctrq[200999], comp_level[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_9(self):
        """
        1. 端智能 ctrq cali 在线化 二期
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"refresh_state", "value":"2" },' \
                             '{"key":"ori_fc_ratio","value":"0.60"},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
                "search_id":1,
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top1_move":"1",
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v2":"1",
            "DYNC_fix_freq_control_new":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_add_mt_comp_level_kfield":"1",
            "DYNC_mt_comp_level_simu_log":"1",
            "DYNC_add_mt_comp_level_asp_log":"1",
            "DYNC_mvp_add_boost_type_k_field":"1",
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_bes_mt_comp_level_new":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
            "DYNC_enable_mt_comp_blacklist_new":"1",
            "DYNC_add_mt_comp_revert_level":"1",
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
            "DYNC_bes_compet_boost_abcs": "1",
            "DYNC_bes_compet_boost_biaoji": "1",
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_enable_bes_deviceid_pv_group": "1",
            "DYNC_enable_redis_cluster": "1",
            "DYNC_enable_unified_division": "1",
            "DYNC_rec_reason_us_freq_data": "1",
            "DYNC_enable_call_to_action_tag_asp": "1",
            "DYNC_bes_mt_comp_tu_level_qcali": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware_fix_pricesortq": "1",
            "DYNC_enable_comp_level_aware_v2": "1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=process_xbox_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        
        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, \
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":20000, \
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":30000, \
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":27, "deep_ocpc_bid":10000, \
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{ \
                    "bes_boost_info": {"bes_boost_id": 128416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 154016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{ \
                        "bes_boost_info": {"bes_boost_id": 179616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":811, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id":811,
                "winfo_id": 811, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":911, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id":911,
                "winfo_id": 911, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### ocpm广告标记词表
        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id": 0, "unit_id": 511})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        ### ocpm圈媒体
        bes_ocpc_to_ocpm_media_dict = BesOcpcToOcpmMediaDict()
        bes_ocpc_to_ocpm_media_dict.append(**{"cmatch": 666, "app_sid": '123', "tu": '456'})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMediaDict, bes_ocpc_to_ocpm_media_dict)

        ### 端智能黑名单新
        mt_comp_blacklist_new_dict = MtCompBlacklistNewDict()
        mt_comp_blacklist_new_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288tu", "p_id": 10, "c_id": -1})
        self.t.feedas.setReloadFile(MtCompBlacklistNewDict, mt_comp_blacklist_new_dict)

        mt_comp_whitelist_dict = MtCompWhitelistDict()
        mt_comp_whitelist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompWhitelistDict, mt_comp_whitelist_dict)

        mt_comp_level_new_dict = MtCompLevelNewDict()
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "11111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":0, "roiq_thr":5, "pv_limit":1, "obid_thr":10, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 3, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":1, "obid_thr":100, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.8})
        mt_comp_level_new_dict.append(**{"dim": 1, "mt_comp_info": "21111111_0_1288tu", "comp_level": 2, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":3, "obid_thr":100, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.9})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":100, "roiq_thr":2, "pv_limit":5, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 3, "mt_comp_info": "31111111_1", "comp_level": 3, \
                "deeproiq_thr":50000, "roiq_thr":8, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":200, "roiq_thr":2, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.3})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":200, "roiq_thr":1, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 0.8, \
                "adv_price_ratio": 0.4})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "41111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":800, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "51111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "61111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "71111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":2, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":4, "obid_thr":10, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "81111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "91111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, mt_comp_level_new_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.19})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### 报价上下界词表
        bes_mvp_tu_adcpm_thr_dict = BesMvpTuAdcpmThrDict()
        bes_mvp_tu_adcpm_thr_dict.append(**{"tu":"1288_tu", "ad_cpm_thr":"10000000", "low_ad_cpm_thr":"400000"})
        self.t.feedas.setReloadFile(BesMvpTuAdcpmThrDict, bes_mvp_tu_adcpm_thr_dict)

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":11111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":21111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":31111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":41111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":51111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":61111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":71111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":81111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":91111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288tu',
            "bes_compet_shuaci_bucket":"[\t0\t1\t4\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### tu_userid_division_dict词表
        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":11111111, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)
        
        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":11111111, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

        ### tu_level_qcli词表
        mt_comp_tu_level_qcali_dict = MtCompTuLevelQcaliDIct()
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 2, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 3, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.5\t]"
                    })    
        self.t.feedas.setReloadFile(MtCompTuLevelQcaliDIct, mt_comp_tu_level_qcali_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### deeproiq
        results_deeproiq = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.07, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.09, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)

        bes_cache_aware_xbox_data = [
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"1"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"2"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"3"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
{
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"1"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"2"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"3"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
        {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"30"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"40"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"50"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"60"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"70"
                }
            }
        ] 
        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesCompLevelAwareXbox_MapperData(len(bes_cache_aware_xbox_data), bes_cache_aware_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str_list = ["slot[1911] key1[13768528161478134186] key2[1633361017401573376] feasign[11134011253131356206]",
                        "slot[1915] key1[13768528161478134186] key2[1500025424144302080] key3[1633361017401573376]",
                        "BesCompLevelAware parse response key query[11134011253131356206]",
                        "comp_level_aware_fea_info key[11134011253131356206] extract xbox key not found!",
                        "comp_level_aware_fea_info key[4445089433865852671] extract xbox result find val[1]",
                        "adv [111], comp_level [1], wight_sum [0.027344]",
                        "adv [111], comp_level [3], wight_sum [0.273438]"]
        for exp_str in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_acb1(self):
        """
        parse realtime mt comp bid
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"refresh_state", "value":"2" },' \
                             '{"key":"ori_fc_ratio","value":"0.60"},' \
                             '{"key":"realtime_mt_comp_bid","value":"1000"},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
                "search_id":1,
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top1_move":"1",
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v2":"1",
            "DYNC_fix_freq_control_new":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_add_mt_comp_level_kfield":"1",
            "DYNC_mt_comp_level_simu_log":"1",
            "DYNC_add_mt_comp_level_asp_log":"1",
            "DYNC_mvp_add_boost_type_k_field":"1",
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_bes_mt_comp_level_new":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
            "DYNC_enable_mt_comp_blacklist_new":"1",
            "DYNC_add_mt_comp_revert_level":"1",
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
            "DYNC_bes_compet_boost_abcs": "1",
            "DYNC_bes_compet_boost_biaoji": "1",
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_enable_bes_deviceid_pv_group": "1",
            "DYNC_enable_redis_cluster": "1",
            "DYNC_enable_unified_division": "1",
            "DYNC_rec_reason_us_freq_data": "1",
            "DYNC_enable_call_to_action_tag_asp": "1",
            "DYNC_bes_mt_comp_tu_level_qcali": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware_fix_pricesortq": "1",
            "DYNC_enable_bes_comp_level_aware_down_level": "1",
            "DYNC_mt_comp_acb_control":"1",
            "DYNC_enable_realtime_mt_comp_bid":"1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_multi_src", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_multiadvlist_strategy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=calc_score]." \
                "plugin_desc[plugin_name=mt_comp_exit].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=process_xbox_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        
        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, \
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":20000, \
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":30000, \
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":27, "deep_ocpc_bid":10000, \
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{ \
                    "bes_boost_info": {"bes_boost_id": 128416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 154016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{ \
                        "bes_boost_info": {"bes_boost_id": 179616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":811, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id":811,
                "winfo_id": 811, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":911, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id":911,
                "winfo_id": 911, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### ocpm广告标记词表
        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id": 0, "unit_id": 511})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        ### ocpm圈媒体
        bes_ocpc_to_ocpm_media_dict = BesOcpcToOcpmMediaDict()
        bes_ocpc_to_ocpm_media_dict.append(**{"cmatch": 666, "app_sid": '123', "tu": '456'})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMediaDict, bes_ocpc_to_ocpm_media_dict)

        ### 端智能黑名单新
        mt_comp_blacklist_new_dict = MtCompBlacklistNewDict()
        mt_comp_blacklist_new_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288tu", "p_id": 10, "c_id": -1})
        self.t.feedas.setReloadFile(MtCompBlacklistNewDict, mt_comp_blacklist_new_dict)

        mt_comp_whitelist_dict = MtCompWhitelistDict()
        mt_comp_whitelist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompWhitelistDict, mt_comp_whitelist_dict)

        mt_comp_level_new_dict = MtCompLevelNewDict()
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "11111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":0, "roiq_thr":5, "pv_limit":1, "obid_thr":10, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 3, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":1, "obid_thr":100, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.8})
        mt_comp_level_new_dict.append(**{"dim": 1, "mt_comp_info": "21111111_0_1288tu", "comp_level": 2, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":3, "obid_thr":100, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.9})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":100, "roiq_thr":2, "pv_limit":5, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 3, "mt_comp_info": "31111111_1", "comp_level": 3, \
                "deeproiq_thr":50000, "roiq_thr":8, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":200, "roiq_thr":2, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.3})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":200, "roiq_thr":1, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 0.8, \
                "adv_price_ratio": 0.4})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "41111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":800, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "51111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "61111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "71111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":2, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":4, "obid_thr":10, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "81111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "91111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, mt_comp_level_new_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.19})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### 报价上下界词表
        bes_mvp_tu_adcpm_thr_dict = BesMvpTuAdcpmThrDict()
        bes_mvp_tu_adcpm_thr_dict.append(**{"tu":"1288_tu", "ad_cpm_thr":"10000000", "low_ad_cpm_thr":"400000"})
        self.t.feedas.setReloadFile(BesMvpTuAdcpmThrDict, bes_mvp_tu_adcpm_thr_dict)

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":11111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":21111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":31111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":41111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":51111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":61111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":71111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":81111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":91111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288tu',
            "bes_compet_shuaci_bucket":"[\t0\t1\t4\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### tu_userid_division_dict词表
        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":11111111, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)
        
        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":11111111, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

        ### tu_level_qcli词表
        mt_comp_tu_level_qcali_dict = MtCompTuLevelQcaliDIct()
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 2, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 3, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.5\t]"
                    })    
        self.t.feedas.setReloadFile(MtCompTuLevelQcaliDIct, mt_comp_tu_level_qcali_dict)

        ### acb控制词表
        mt_comp_acb_control_dict = MtCompAcbControlDict()
        mt_comp_acb_control_dict.append(**{"tu":"1288tu", "acb_thr":"1000"})
        self.t.feedas.setReloadFile(MtCompAcbControlDict, mt_comp_acb_control_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### deeproiq
        results_deeproiq = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.07, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.09, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)

        bes_cache_aware_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"1"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"2"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"3"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ] + [
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"20"
                }
            }      
        ] * 250
        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesCompLevelAwareXbox_MapperData(len(bes_cache_aware_xbox_data), bes_cache_aware_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str_list = ["parse realtime_mt_comp_bid on",
                        "parse realtime_mt_comp_bid is [1000]"]
        for exp_str in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str_list = ["success_count[7], total_count[10]",
                        "success_count[9], total_count[10]",
                        "complevelaware_success_rate[0.700000] less than threshold[0.800000]",
                        "complevelaware_success_rate[0.900000] over than threshold[0.800000]"]
        for exp_str in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str_list = ["mt_comp_ori_ctrq[10000] recored original ctrq[10000]",
                        "tu[1288tu] set acp thr[1000] from aspreq_data realtime_mt_comp_bid",
                        "before adv[211] bid[6] mt_comp_level[2] ctrq[200999] orig_ctrq[9999] ",
                        "bes_orig_ctrq[10000] mt_comp_orig_ctrq[10000]",
                        "adv[211] bid[6] is lower than acb_thr[1000], mt_comp_level set[0] ctrq[10000] ",
                        "orig_ctrq[10000] bes_orig_ctrq[10000] roll back mt_comp_orig_ctrq[10000]",
                        "before cali orig_ctrq is [10000], bes_orig_ctrq is [10000] "
                        "ctrq is [10000] mt_comp_level_str[0]",
                        "pricesort_q is [1000], ctrq is [10000]",
                        "for sort ratio: pricesort_q[1000], pricesort_q_before[1000], adv_sort_ratio[1.0]"]
        for exp_str in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
    
    def test_revert_boost_type(self):
        """
        1. 端智能 + bidding tac统一框架
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"refresh_state", "value":"2" },' \
                             '{"key":"ori_fc_ratio","value":"0.60"},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
                "search_id":1,
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top1_move":"1",
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v2":"1",
            "DYNC_fix_freq_control_new":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_add_mt_comp_level_kfield":"1",
            "DYNC_mt_comp_level_simu_log":"1",
            "DYNC_add_mt_comp_level_asp_log":"1",
            "DYNC_mvp_add_boost_type_k_field":"1",
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_bes_mt_comp_level_new":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
            "DYNC_enable_mt_comp_blacklist_new":"1",
            "DYNC_add_mt_comp_revert_level":"1",
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
            "DYNC_bes_compet_boost_abcs": "1",
            "DYNC_bes_compet_boost_biaoji": "1",
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_enable_bes_deviceid_pv_group": "1",
            "DYNC_enable_redis_cluster": "1",
            "DYNC_enable_unified_division": "1",
            "DYNC_rec_reason_us_freq_data": "1",
            "DYNC_enable_call_to_action_tag_asp": "1",
            "DYNC_enable_boost_type_bit": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_multi_src", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_multiadvlist_strategy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)
        
        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, \
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":20000, \
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":30000, \
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":27, "deep_ocpc_bid":10000, \
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{ \
                    "bes_boost_info": {"bes_boost_id": 128416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 154016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{ \
                        "bes_boost_info": {"bes_boost_id": 179616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":811, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id":811,
                "winfo_id": 811, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":911, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id":911,
                "winfo_id": 911, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### ocpm广告标记词表
        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id": 0, "unit_id": 511})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        ### ocpm圈媒体
        bes_ocpc_to_ocpm_media_dict = BesOcpcToOcpmMediaDict()
        bes_ocpc_to_ocpm_media_dict.append(**{"cmatch": 666, "app_sid": '123', "tu": '456'})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMediaDict, bes_ocpc_to_ocpm_media_dict)

        ### 端智能黑名单新
        mt_comp_blacklist_new_dict = MtCompBlacklistNewDict()
        mt_comp_blacklist_new_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288tu", "p_id": 10, "c_id": -1})
        self.t.feedas.setReloadFile(MtCompBlacklistNewDict, mt_comp_blacklist_new_dict)

        mt_comp_whitelist_dict = MtCompWhitelistDict()
        mt_comp_whitelist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompWhitelistDict, mt_comp_whitelist_dict)

        mt_comp_level_new_dict = MtCompLevelNewDict()
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "11111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":0, "roiq_thr":5, "pv_limit":1, "obid_thr":10, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 3, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":1, "obid_thr":100, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.8})
        mt_comp_level_new_dict.append(**{"dim": 1, "mt_comp_info": "21111111_0_1288tu", "comp_level": 2, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":3, "obid_thr":100, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.9})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":100, "roiq_thr":2, "pv_limit":5, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 3, "mt_comp_info": "31111111_1", "comp_level": 3, \
                "deeproiq_thr":50000, "roiq_thr":8, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":200, "roiq_thr":2, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.3})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":200, "roiq_thr":1, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 0.8, \
                "adv_price_ratio": 0.4})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "41111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":800, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "51111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "61111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "71111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":2, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":4, "obid_thr":10, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "81111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "91111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, mt_comp_level_new_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.19})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### 报价上下界词表
        bes_mvp_tu_adcpm_thr_dict = BesMvpTuAdcpmThrDict()
        bes_mvp_tu_adcpm_thr_dict.append(**{"tu":"1288_tu", "ad_cpm_thr":"10000000", "low_ad_cpm_thr":"400000"})
        self.t.feedas.setReloadFile(BesMvpTuAdcpmThrDict, bes_mvp_tu_adcpm_thr_dict)

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":11111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":21111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":31111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":41111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":51111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":61111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":71111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":81111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":91111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288tu',
            "bes_compet_shuaci_bucket":"[\t0\t1\t4\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### tu_userid_division_dict词表
        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":11111111, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)
        
        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":11111111, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### deeproiq
        results_deeproiq = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.07, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.09, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        ###### 端智能词表
        #### adv1 深度广告, 走反向端智能逻辑
        exp_str = "hit revert_level: adv[11111111], minging_type[0], tu[1288tu] "\
                "get deeproiq_thr[0] roiq_thr[5], pv_limit[1], "\
                "obid_thr[10], adcpm_ratio[1.50], price_ratio[1.20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "revert_mt_comp was bes_support_type_new[24] bes_boost_type[24] "\
                "before update"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "revert_mt_comp was bes_support_type_new[524312] bes_boost_type[524312] "\
                "after update"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


    def test_boost_type(self):
        """
        1. 端智能 + bidding tac统一框架
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"refresh_state", "value":"2" },' \
                             '{"key":"ori_fc_ratio","value":"0.60"},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
                "search_id":1,
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top1_move":"1",
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v2":"1",
            "DYNC_fix_freq_control_new":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_add_mt_comp_level_kfield":"1",
            "DYNC_mt_comp_level_simu_log":"1",
            "DYNC_add_mt_comp_level_asp_log":"1",
            "DYNC_mvp_add_boost_type_k_field":"1",
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_bes_mt_comp_level_new":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
            "DYNC_enable_mt_comp_blacklist_new":"1",
            "DYNC_add_mt_comp_revert_level":"1",
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
            "DYNC_bes_compet_boost_abcs": "1",
            "DYNC_bes_compet_boost_biaoji": "1",
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_enable_bes_deviceid_pv_group": "1",
            "DYNC_enable_redis_cluster": "1",
            "DYNC_enable_unified_division": "1",
            "DYNC_rec_reason_us_freq_data": "1",
            "DYNC_enable_call_to_action_tag_asp": "1",
            "DYNC_enable_boost_type_bit": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_multi_src", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_multiadvlist_strategy", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)
        
        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, \
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":20000, \
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":30000, \
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":27, "deep_ocpc_bid":10000, \
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{ \
                    "bes_boost_info": {"bes_boost_id": 128416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 154016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{ \
                        "bes_boost_info": {"bes_boost_id": 179616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":811, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id":811,
                "winfo_id": 811, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":911, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id":911,
                "winfo_id": 911, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### ocpm广告标记词表
        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id": 0, "unit_id": 511})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        ### ocpm圈媒体
        bes_ocpc_to_ocpm_media_dict = BesOcpcToOcpmMediaDict()
        bes_ocpc_to_ocpm_media_dict.append(**{"cmatch": 666, "app_sid": '123', "tu": '456'})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMediaDict, bes_ocpc_to_ocpm_media_dict)

        ### 端智能黑名单新
        mt_comp_blacklist_new_dict = MtCompBlacklistNewDict()
        mt_comp_blacklist_new_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288tu", "p_id": 10, "c_id": -1})
        self.t.feedas.setReloadFile(MtCompBlacklistNewDict, mt_comp_blacklist_new_dict)

        mt_comp_whitelist_dict = MtCompWhitelistDict()
        mt_comp_whitelist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompWhitelistDict, mt_comp_whitelist_dict)

        mt_comp_level_new_dict = MtCompLevelNewDict()
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "11111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":0, "roiq_thr":5, "pv_limit":1, "obid_thr":10, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 3, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":1, "obid_thr":100, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.8})
        mt_comp_level_new_dict.append(**{"dim": 1, "mt_comp_info": "21111111_0_1288tu", "comp_level": 2, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":3, "obid_thr":100, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.9})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":100, "roiq_thr":2, "pv_limit":5, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 3, "mt_comp_info": "31111111_1", "comp_level": 3, \
                "deeproiq_thr":50000, "roiq_thr":8, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":200, "roiq_thr":2, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.3})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":200, "roiq_thr":1, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 0.8, \
                "adv_price_ratio": 0.4})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "41111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":800, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "51111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "61111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "71111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":2, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":4, "obid_thr":10, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "81111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "91111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, mt_comp_level_new_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.19})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### 报价上下界词表
        bes_mvp_tu_adcpm_thr_dict = BesMvpTuAdcpmThrDict()
        bes_mvp_tu_adcpm_thr_dict.append(**{"tu":"1288_tu", "ad_cpm_thr":"10000000", "low_ad_cpm_thr":"400000"})
        self.t.feedas.setReloadFile(BesMvpTuAdcpmThrDict, bes_mvp_tu_adcpm_thr_dict)

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":11111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":21111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":31111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":41111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":51111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":61111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":71111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":81111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":91111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288tu',
            "bes_compet_shuaci_bucket":"[\t0\t1\t4\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### tu_userid_division_dict词表
        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":11111111, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)
        
        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":11111111, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### deeproiq
        results_deeproiq = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.07, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.09, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        ###### 端智能词表  
        exp_str = "hit high_level: adv[41111111], minging_type[1], tu[1288tu] "\
                "get deeproiq_thr[80000] roiq_thr[3], pv_limit[8], "\
                "obid_thr[20], adcpm_ratio[1.40], price_ratio[1.60]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_comp_high was bes_support_type_new[64] bes_boost_type[64] "\
                "before update"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "mt_comp_high was bes_support_type_new[524352] bes_boost_type[524352] "\
                "after update"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_exit_boost_type1(self):
        """
        1. 端智能 acb分level设定acb阈值
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"refresh_state", "value":"2" },' \
                             '{"key":"ori_fc_ratio","value":"0.60"},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
                "search_id":1,
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top1_move":"1",
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v2":"1",
            "DYNC_fix_freq_control_new":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_add_mt_comp_level_kfield":"1",
            "DYNC_mt_comp_level_simu_log":"1",
            "DYNC_add_mt_comp_level_asp_log":"1",
            "DYNC_mvp_add_boost_type_k_field":"1",
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_bes_mt_comp_level_new":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
            "DYNC_enable_mt_comp_blacklist_new":"1",
            "DYNC_add_mt_comp_revert_level":"1",
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
            "DYNC_bes_compet_boost_abcs": "1",
            "DYNC_bes_compet_boost_biaoji": "1",
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_enable_bes_deviceid_pv_group": "1",
            "DYNC_enable_redis_cluster": "1",
            "DYNC_enable_unified_division": "1",
            "DYNC_rec_reason_us_freq_data": "1",
            "DYNC_enable_call_to_action_tag_asp": "1",
            "DYNC_bes_mt_comp_tu_level_qcali": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware_fix_pricesortq": "1",
            "DYNC_enable_bes_comp_level_aware_down_level": "1",
            "DYNC_mt_comp_acb_control":"1",
            "DYNC_enable_acb_level_control":"1",
            "DYNC_mt_comp_tu_level_qcali_move":"1",
            "DYNC_enable_boost_type_bit": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=calc_score]." \
                "plugin_desc[plugin_name=mt_comp_exit].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=process_xbox_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        
        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, \
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":20000, \
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":30000, \
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":27, "deep_ocpc_bid":10000, \
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{ \
                    "bes_boost_info": {"bes_boost_id": 128416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 154016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{ \
                        "bes_boost_info": {"bes_boost_id": 179616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":811, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id":811,
                "winfo_id": 811, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":911, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id":911,
                "winfo_id": 911, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### ocpm广告标记词表
        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id": 0, "unit_id": 511})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        ### ocpm圈媒体
        bes_ocpc_to_ocpm_media_dict = BesOcpcToOcpmMediaDict()
        bes_ocpc_to_ocpm_media_dict.append(**{"cmatch": 666, "app_sid": '123', "tu": '456'})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMediaDict, bes_ocpc_to_ocpm_media_dict)

        ### 端智能黑名单新
        mt_comp_blacklist_new_dict = MtCompBlacklistNewDict()
        mt_comp_blacklist_new_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288tu", "p_id": 10, "c_id": -1})
        self.t.feedas.setReloadFile(MtCompBlacklistNewDict, mt_comp_blacklist_new_dict)

        mt_comp_whitelist_dict = MtCompWhitelistDict()
        mt_comp_whitelist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompWhitelistDict, mt_comp_whitelist_dict)

        mt_comp_level_new_dict = MtCompLevelNewDict()
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "11111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":0, "roiq_thr":5, "pv_limit":1, "obid_thr":10, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 3, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":1, "obid_thr":100, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.8})
        mt_comp_level_new_dict.append(**{"dim": 1, "mt_comp_info": "21111111_0_1288tu", "comp_level": 2, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":3, "obid_thr":100, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.9})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":100, "roiq_thr":2, "pv_limit":5, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 3, "mt_comp_info": "31111111_1", "comp_level": 3, \
                "deeproiq_thr":50000, "roiq_thr":8, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":200, "roiq_thr":2, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.3})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":200, "roiq_thr":1, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 0.8, \
                "adv_price_ratio": 0.4})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "41111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":800, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "51111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "61111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "71111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":2, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":4, "obid_thr":10, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "81111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "91111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, mt_comp_level_new_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.19})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### 报价上下界词表
        bes_mvp_tu_adcpm_thr_dict = BesMvpTuAdcpmThrDict()
        bes_mvp_tu_adcpm_thr_dict.append(**{"tu":"1288_tu", "ad_cpm_thr":"10000000", "low_ad_cpm_thr":"400000"})
        self.t.feedas.setReloadFile(BesMvpTuAdcpmThrDict, bes_mvp_tu_adcpm_thr_dict)

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":11111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":21111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":31111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":41111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":51111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":61111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":71111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":81111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":91111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288tu',
            "bes_compet_shuaci_bucket":"[\t0\t1\t4\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### tu_userid_division_dict词表
        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":11111111, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)
        
        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":11111111, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

        ### tu_level_qcli词表
        mt_comp_tu_level_qcali_dict = MtCompTuLevelQcaliDIct()
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 2, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 3, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.5\t]"
                    })    
        self.t.feedas.setReloadFile(MtCompTuLevelQcaliDIct, mt_comp_tu_level_qcali_dict)

        ### acb控制词表
        mt_comp_acb_control_dict = MtCompAcbControlDict()
        mt_comp_acb_control_dict.append(**{"tu":"1288tu", "acb_thr":"1000"})
        self.t.feedas.setReloadFile(MtCompAcbControlDict, mt_comp_acb_control_dict)

        ### acb分level控制词表
        mt_comp_acb_level_dict = MtCompAcbLevelDict()
        mt_comp_acb_level_dict.append(**{"tu":"1288tu", "acb_level_bucket":"[\t2\t1\t5\t2\t300\t3\t]"})
        self.t.feedas.setReloadFile(MtCompAcbLevelDict, mt_comp_acb_level_dict)

        ### tu_level_qcli词表
        mt_comp_tu_level_qcali_dict = MtCompTuLevelQcaliDIct()
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 2, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 3, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.5\t]"
                    })    
        self.t.feedas.setReloadFile(MtCompTuLevelQcaliDIct, mt_comp_tu_level_qcali_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### deeproiq
        results_deeproiq = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.07, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.09, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)

        bes_cache_aware_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"1"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"2"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"3"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ] + [
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"20"
                }
            }      
        ] * 250
        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesCompLevelAwareXbox_MapperData(len(bes_cache_aware_xbox_data), bes_cache_aware_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()
        
        exp_str = "mt_comp was bes_support_type_new[524352] bes_boost_type[524352] "\
        "before update"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "mt_comp was bes_support_type_new[64] bes_boost_type[64] "\
        "after update"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[411] origin_comp_level[3] compare_level[2] final mt_comp_level[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        

    def test_exit_boost_type2(self):
        """
        1. 端智能 acb control
        """
        ### 流量配置
        # 带价格标签
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             '{"key":"refresh_state", "value":"2" },' \
                             '{"key":"ori_fc_ratio","value":"0.60"},' \
                             '{"key":"fc_mt_whitelist_new","value_list":[' \
                             '{"key":"mt_id_1", "value":"3177"},' \
                             '{"key":"mt_id_2", "value":"3177"}]},'\
                             '{"key":"fenrun_1288","value_list":[' \
                             '{"key":"wi","value":"1288_wi"},' \
                             '{"key":"fn","value":"1288_fn"},' \
                             '{"key":"ctk","value":"1288_ctk"},' \
                             '{"key":"tu","value":"1288tu"},' \
                             '{"key":"tm","value":"1288_tm"},' \
                             '{"key":"acid","value":"1288_acid"},' \
                             '{"key":"sdk_v","value":"1288_sdkv"},' \
                             '{"key":"ssp","value":"1288_ssp"},' \
                             '{"key":"td","value":"1288_td"},' \
                             '{"key":"ch","value":"1288_ch"},' \
                             '{"key":"nttp","value":"1288_nttp"},' \
                             '{"key":"app_sid","value":"1288_appsid"}]}]}'
        confdict = {
                "search_id":1,
                "src_num":1,
                "src_id_0":1288,
                "req_num_0":6,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {
            "DYNC_bes_mvp_top1_move":"1",
            "DYNC_bes_ocpc_to_ocpm_v1":"1",
            "DYNC_bes_ocpc_to_ocpm_v2":"1",
            "DYNC_fix_freq_control_new":"1",
            "DYNC_ocpc_into_k_log":"1",
            "DYNC_enable_mt_comp_level_into_afdbes":"1",
            "DYNC_add_mt_comp_level_kfield":"1",
            "DYNC_mt_comp_level_simu_log":"1",
            "DYNC_add_mt_comp_level_asp_log":"1",
            "DYNC_mvp_add_boost_type_k_field":"1",
            "DYNC_bes_mvp_top_support_simu_log":"1",
            "DYNC_bes_mt_comp_level_new":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
            "DYNC_enable_mt_comp_blacklist_new":"1",
            "DYNC_add_mt_comp_revert_level":"1",
            "DYNC_bes_compet_boost": "1",
            "DYNC_bes_compet_boost_v2": "1",
            "DYNC_bes_compet_boost_abcs": "1",
            "DYNC_bes_compet_boost_biaoji": "1",
            "DYNC_bes_compet_boost_shuaci":"1",
            "DYNC_bes_bidding_ee_v1":"1",
            "DYNC_bes_bidding_ee_v2":"1",
            "DYNC_enable_bes_deviceid_pv_group": "1",
            "DYNC_enable_redis_cluster": "1",
            "DYNC_enable_unified_division": "1",
            "DYNC_rec_reason_us_freq_data": "1",
            "DYNC_enable_call_to_action_tag_asp": "1",
            "DYNC_bes_mt_comp_tu_level_qcali": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware": "1",
            "DYNC_enable_bes_ctrq_comp_level_aware_fix_pricesortq": "1",
            "DYNC_enable_bes_comp_level_aware_down_level": "1",
            "DYNC_mt_comp_acb_control":"1",
            "DYNC_enable_boost_type_bit": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        self.t.feedas.setGflag("enable_redis_cluster", "yes")
        self.t.feedas.ModifyConfByCfmod("global_params", "redis_cluster_process_expect_run_time", 2)
        self.t.feedas.InsertConfByCfmod("modules", "[phase[4].@module]")
        self.t.feedas.InsertConfByCfmod("modules", "phase[4].module[-1].identifier", "RedisClusterProcessModule")

        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_trade_id", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_use_meg_user_trade_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_call_to_meg_trade2_asp", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_ocpc_deep_obid_pk", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_trans_info", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_bes_deeproiq_model", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_ocpc_deep_ad_bid_coef_new", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeptrans_update_dict", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deep_coef_add_tu_level", "1")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeptrans_update_dict_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_deep_transtypes", "25,26,28")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_deeproiq_bes_levels", "0,1,2,3,4,5,6")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbes_roiq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_srcids", "1092,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "feedbesroihq_bes_level_list", "0,1,2,3,4,5,6")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=calc_score]." \
                "plugin_desc[plugin_name=mt_comp_exit].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_support_truncate_num", 10)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_min", 0.4)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.ee_fc_ratio_max", 2.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_fc_support].plugin_params.fc_max_adcpm", 1000000000)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=dedup]." \
                "plugin_desc[plugin_name=dedup_proc].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=process_xbox_before_predictor].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare].plugin_desc[plugin_name="\
                "interact_with_xbox].alive", 1)
        
        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":40000, \
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":26, "deep_ocpc_bid":20000, \
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":28, "deep_ocpc_bid":30000, \
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{"trans_id":1, "is_ocpc_deep":True,
                   "deep_trans_type":27, "deep_ocpc_bid":10000, \
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{ \
                    "bes_boost_info": {"bes_boost_id": 128416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 154016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{ \
                        "bes_boost_info": {"bes_boost_id": 179616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":811, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id":811,
                "winfo_id": 811, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":911, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id":911,
                "winfo_id": 911, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 1105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
        ]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        ### gfp一价配置词表
        bes_generalized_first_price_dict = BesGeneralizedFirstPriceDict()
        bes_generalized_first_price_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288_tu", "cpx_price_ratio": 0.9})
        self.t.feedas.setReloadFile(BesGeneralizedFirstPriceDict, bes_generalized_first_price_dict)

        ### ocpm广告标记词表
        bes_ocpc_to_ocpm_mul_src_dict = BesOcpcToOcpmMulSrcDict()
        bes_ocpc_to_ocpm_mul_src_dict.append(**{"src_id": 0, "unit_id": 511})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMulSrcDict, bes_ocpc_to_ocpm_mul_src_dict)

        ### ocpm圈媒体
        bes_ocpc_to_ocpm_media_dict = BesOcpcToOcpmMediaDict()
        bes_ocpc_to_ocpm_media_dict.append(**{"cmatch": 666, "app_sid": '123', "tu": '456'})
        self.t.feedas.setReloadFile(BesOcpcToOcpmMediaDict, bes_ocpc_to_ocpm_media_dict)

        ### 端智能黑名单新
        mt_comp_blacklist_new_dict = MtCompBlacklistNewDict()
        mt_comp_blacklist_new_dict.append(**{"cmatch": 700, "app_sid": "1288_appsid", \
                "tu":"1288tu", "p_id": 10, "c_id": -1})
        self.t.feedas.setReloadFile(MtCompBlacklistNewDict, mt_comp_blacklist_new_dict)

        mt_comp_whitelist_dict = MtCompWhitelistDict()
        mt_comp_whitelist_dict.append(**{"app_sid": "1288_appsid", "tu":"1288_tu", \
                "p_id":10, "c_id":11})
        self.t.feedas.setReloadFile(MtCompWhitelistDict, mt_comp_whitelist_dict)

        mt_comp_level_new_dict = MtCompLevelNewDict()
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "11111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":0, "roiq_thr":5, "pv_limit":1, "obid_thr":10, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 3, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":1, "obid_thr":100, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.8})
        mt_comp_level_new_dict.append(**{"dim": 1, "mt_comp_info": "21111111_0_1288tu", "comp_level": 2, \
                "deeproiq_thr":100, "roiq_thr":1, "pv_limit":3, "obid_thr":100, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.9})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "21111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":100, "roiq_thr":2, "pv_limit":5, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 3, "mt_comp_info": "31111111_1", "comp_level": 3, \
                "deeproiq_thr":50000, "roiq_thr":8, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.5, \
                "adv_price_ratio": 1.2})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":200, "roiq_thr":2, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 1.3, \
                "adv_price_ratio": 0.3})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "31111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":200, "roiq_thr":1, "pv_limit":8, "obid_thr":100, "ad_cpm_ratio": 0.8, \
                "adv_price_ratio": 0.4})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "41111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "41111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":800, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.4, \
                "adv_price_ratio": 1.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "51111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "51111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "61111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "61111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "71111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":2, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "71111111_1288tu", "comp_level": 1003, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":4, "obid_thr":10, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "81111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "81111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 9, "mt_comp_info": "91111111", "comp_level": 3, \
                "deeproiq_thr":80000, "roiq_thr":1, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.23, \
                "adv_price_ratio": 1.21})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 2, \
                "deeproiq_thr":80000, "roiq_thr":5, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.2, \
                "adv_price_ratio": 0.6})
        mt_comp_level_new_dict.append(**{"dim": 2, "mt_comp_info": "91111111_1288tu", "comp_level": 1, \
                "deeproiq_thr":80000, "roiq_thr":3, "pv_limit":8, "obid_thr":20, "ad_cpm_ratio": 1.1, \
                "adv_price_ratio": 0.6})
        self.t.feedas.setReloadFile(MtCompLevelNewDict, mt_comp_level_new_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.19})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### 报价上下界词表
        bes_mvp_tu_adcpm_thr_dict = BesMvpTuAdcpmThrDict()
        bes_mvp_tu_adcpm_thr_dict.append(**{"tu":"1288_tu", "ad_cpm_thr":"10000000", "low_ad_cpm_thr":"400000"})
        self.t.feedas.setReloadFile(BesMvpTuAdcpmThrDict, bes_mvp_tu_adcpm_thr_dict)

        ### roiq分桶
        tu_userid_roiq_bucket_dict = TuUseridRoiqBucketDict()
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":11111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":21111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":31111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":41111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":51111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":61111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":71111111, \
            "tu_userid_roiq_bucket":"[\t100\t1\t2000\t2\t30000\t3\t400000\t4\t1000000\t5\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288tu", "user_id":81111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        tu_userid_roiq_bucket_dict.append(**{"cmatch":700, "appsid_tu":"1288_appsid", "user_id":91111111, \
            "tu_userid_roiq_bucket":"[\t10\t1\t200\t2\t3000\t3\t40000\t4\t500000\t5\t1000000\t6\t]"})
        self.t.feedas.setReloadFile(TuUseridRoiqBucketDict, tu_userid_roiq_bucket_dict)

        ### 刷次映射档位词表
        bes_compet_shuaci_dict = BesCompetShuaciDict()
        bes_compet_shuaci_dict.append(**{"cmatch":700, "app_sid":'1288_appsid', "tu":'1288tu',
            "bes_compet_shuaci_bucket":"[\t0\t1\t4\t2\t30\t3\t]"})
        self.t.feedas.setReloadFile(BesCompetShuaciDict, bes_compet_shuaci_dict)

        ### tu_userid_division_dict词表
        tu_userid_division_dict = TuUseridDivisionDict()
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":11111111, "shuaci_level":2,\
            "roiq_bucket":2, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        tu_userid_division_dict.append(**{"cmatch":700, "tu":"1288tu", "userid":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "explore_ratio": 2.5})
        self.t.feedas.setReloadFile(TuUseridDivisionDict, tu_userid_division_dict)
        
        ### fc_ratio词表
        bes_fc_ratio_dict = BesFcRatioDict()
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":11111111, "shuaci_level":1,\
            "roiq_bucket":2, "compet_effect": 0, "ee_ratio": 1.2})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":21111111, "shuaci_level":-10,\
            "roiq_bucket":3, "compet_effect": 0, "ee_ratio": 1.3})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":31111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 1, "ee_ratio": 1.5})
        bes_fc_ratio_dict.append(**{"cmatch":700, "tu":"1288tu", "user_id":51111111, "shuaci_level":-10,\
            "roiq_bucket":-10, "compet_effect": 0, "ee_ratio": 1.5})
        self.t.feedas.setReloadFile(BesFcRatioDict, bes_fc_ratio_dict)

        ### tu_level_qcli词表
        mt_comp_tu_level_qcali_dict = MtCompTuLevelQcaliDIct()
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 2, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.2\t]"
                    })
        mt_comp_tu_level_qcali_dict.append(**{"tu": '1288tu', 'comp_level': 3, 
                'bucket_item': "[\t0.0\t1.0\t0.1\t0.5\t]"
                    })    
        self.t.feedas.setReloadFile(MtCompTuLevelQcaliDIct, mt_comp_tu_level_qcali_dict)

        ### acb控制词表
        mt_comp_acb_control_dict = MtCompAcbControlDict()
        mt_comp_acb_control_dict.append(**{"tu":"1288tu", "acb_thr":"1000"})
        self.t.feedas.setReloadFile(MtCompAcbControlDict, mt_comp_acb_control_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":40000})
        idea_ctrq_dict.append(**{"idea_id":611, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":711, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":811, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":911, "ctrq":10000})
        self.t.feedas.setReloadFile(idea_ctrq, idea_ctrq_dict)

        ### roiq
        results = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.004, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedbes_roiq", "q": 0.002, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setFeedBesRoiqData(results)

        ### deeproiq
        results_deeproiq = [\
                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.01, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.02, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.03, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.04, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.05, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.06, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.07, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.08, "pv": 1, "is_pv_conf": False}]},

                {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.09, "pv": 1, "is_pv_conf": False}]},]
        self.t.new_predictor_stub.setBesDeeproiqData(results_deeproiq)

        bes_cache_aware_xbox_data = [
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"100"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"200"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"300"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"1"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"2"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"3"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"4"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"5"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"6"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"7"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"8"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"9"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"10"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"11"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"12"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"13"
                }
            },
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"14"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"15"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"16"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"17"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"18"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"19"
                }
            },
            {
                "status":"0",
                "result_status":"0",
                "result":{
                    "weight_lr_person":"20"
                }
            },
        ] + [
            {
                "status":"0",
                "result_status":"1",
                "result":{
                    "weight_lr_person":"20"
                }
            }      
        ] * 250
        mapperdata1 = FeedAsXboxStubData()
        mapperdata1.setBesCompLevelAwareXbox_MapperData(len(bes_cache_aware_xbox_data), bes_cache_aware_xbox_data)
        self.t.xboxstub.setMapper(mapperdata1)

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str_list = ["success_count[7], total_count[10]",
                        "success_count[9], total_count[10]",
                        "complevelaware_success_rate[0.700000] less than threshold[0.800000]",
                        "complevelaware_success_rate[0.900000] over than threshold[0.800000]"]
        for exp_str in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str_list = ["before adv[211] bid[6] mt_comp_level[2] ctrq[200999] orig_ctrq[9999] ",
                        "bes_orig_ctrq[10000] mt_comp_orig_ctrq[10000]",
                        "mt_comp was bes_support_type_new[524352] bes_boost_type[524352] before update",
                        "mt_comp was bes_support_type_new[64] bes_boost_type[64] after update"
                       ]
        for exp_str in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

