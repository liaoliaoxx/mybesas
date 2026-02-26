#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: lichaoxiang
@copyright: Baidu Inc
@date: 2023.09.04
"""
from lib.feedasmodule.feedas_import import *
import time

class TestProfitPromotion(FeedAsCase):
    """
    TestProfitPromotion
    """
    OWNER = "lichaoxiang"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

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
    
    
    def test_1(self):
        """
        1. 利润提升测试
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
            "DYNC_enable_profit_promotion_simu": "1",
            "DYNC_enable_profit_promotion_asp_log": "1",
            "DYNC_bes_add_boost_log": "1",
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
        self.t.feedas.ModifyConfByCfmod("global_params", "r_ratio_thr", "0.95")

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=bes_extra_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_tu_userid_q_bucket].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]."\
                "plugin_desc[plugin_name=bes_profit_promotion].alive", 1)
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

        ### 不同客户R值
        bes_profit_promotion_dict = BesProfitPromotionDict()
        bes_profit_promotion_dict.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"1288tu", "userid":11111111, \
            "gap_cpm_limit":1000000.0, "r_ratio": 0.82})
        bes_profit_promotion_dict.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"1288tu", "userid":21111111, \
            "gap_cpm_limit":1000000.0, "r_ratio": 0.81})
        bes_profit_promotion_dict.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"1288tu", "userid":31111111, \
            "gap_cpm_limit":1000000.0, "r_ratio": 0.80})
        bes_profit_promotion_dict.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"1288tu", "userid":41111111, \
            "gap_cpm_limit":1000000.0, "r_ratio": 0.78})
        bes_profit_promotion_dict.append(**{"cmatch":700, "app_sid":"1288_appsid", "tu":"1288tu", "userid":51111111, \
            "gap_cpm_limit":1000000.0, "r_ratio": 0.76})
        self.t.feedas.setReloadFile(BesProfitPromotionDict, bes_profit_promotion_dict)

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

        ###### 广告队列top2
        exp_str = "advlist adv_top1[511] ad_cpm1[590400] adv_top2[211] ad_cpm2[120000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv_top1[511] hit bes_profit_promotion_dict, corresponse gap_cpm_limit[1000000.00] "\
                "r1_ratio[0.76]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv_top2[211] hit bes_profit_promotion_dict, corresponse gap_cpm_limit[1000000.00] "\
                "r2_ratio[0.81]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "after calc r_ratio_thr[0.95] top_gap_cpm[470400.00] top_gap_ratio[0.94]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "before substitute adv_top2[211] multarget_score[6000.00], top1[511] "\
                "multarget_score[24000.00] is_profit_rank_first[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "after substitute adv_top2[211] multarget_score[24000.50] is_profit_select_first[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[211] im_ad_print set is_profit_select_first[1], ad_cpm_ratio[1.2000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

