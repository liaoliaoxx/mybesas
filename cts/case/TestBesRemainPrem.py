#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yuheng02
@copyright: Baidu Inc
@date: 2023.03.15
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesRemainPrem(FeedAsCase):
    """
    TestBesRemainPrem
    """
    OWNER = "yuheng02"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """�������õȿ�������д"""
        self.t.feedas.setGflag("bda_test")
        confdict = {
            "DYNC_component_mt": "1",
            "DYNC_calc_ad_cpm": "1",
            "DYNC_ad_cpm_layer_fix": "1",
            "DYNC_get_pic_size_from_feedbs_res": "1",
            "DYNC_set_as_product_type":"1",
            "DYNC_bes_target_tag_log": "1",
            "DYNC_bes_media_info":"1",
            "DYNC_auto_media_update_feedas":"1",
            "DYNC_auto_media_feedas_rta": "1",
            "DYNC_enable_novel_bid_layer":"1",
            "DYNC_bes_gsp_update": "1",
            "DYNC_novel_bid_layer_new": "1",
            "DYNC_proctect_ad_cpm_by_mincpm":"1",
            "DYNC_proctect_ad_cpm_by_mincpm_fix": "1",
            "DYNC_bes_proctect_ad_cpm":"1",
            "DYNC_bes_mingtou_adjust_ratio":"1",
            "DYNC_adjust_ad_cpm_cmatch_user_id":"1",
            "DYNC_simulation_pblog": "1",
            "DYNC_auto_media_update_feedas_v4": "1", ## �¿���-��Ӫ��-�ٻ�
            "DYNC_auto_media_update_feedas_v5": "1", ## �¿���-��Ӫ��-���??
            "DYNC_bes_remark_adcpm_update_v1": "1", ## �¿���-��Ӫ��-�̶�����
            "DYNC_bes_remark_adcpm_update_v2": "1", ## �¿���-��Ӫ��-�̶�����
            "DYNC_bes_remark_drop_monitor_url": "1", ## �¿���-��Ӫ��-ȥ��als���??
            "DYNC_bes_remark_add_deeplink_url": "1", ## �¿���-��Ӫ��-����deeplink_url
            "DYNC_parse_bes_boost_info": "1", ##����as͸����bes_boost_info
            "DYNC_bes_boost_cpmdelta_fix": "1", ##����as͸����bes_boost_info-����delta_cpm
            "DYNC_bes_boost_support_update": "1", ##����as͸����bes_boost_info-�����ֶ�
            "DYNC_bes_bs_assistq_xbox": "1", ##����as͸����bes_boost_info-�����ֶ�
            "DYNC_bes_coldboot_cc_update": "1", ## ��CC��������
            "DYNC_bes_boost_support_split": "1", ## ����CC��ȡboost��Ϣ
            "DYNC_bes_boost_support": "1", ## ������-����-boost
            "DYNC_bes_deviceid_pv_support_new": "1", ## ������-����-ˢ�η���
            "DYNC_add_bes_boost_log": "1",
            "DYNC_bes_support_v2": "1",
            "DYNC_bes_support_under_cpm": "1",
            "DYNC_bes_under_cpm_simu_log": "1",
            "DYNC_bes_coldboot_move":"1",
            "DYNC_bes_support_quit_total":"1",
            "DYNC_bes_support_quit_total_fix":"1",
            "DYNC_bes_support_tu_blacklist": "1", ## ����tu�˳�
            "DYNC_bes_support_order_change": "1", ## �����������ȼ�
            "DYNC_bes_support_cpm_decay_new": "1", ## ���׼۷���cpm
            "DYNC_bes_support_v2": "1",
            "DYNC_bes_support_under_cpm": "1",
            "DYNC_bes_coldboot_ads_quit": "1",
            "DYNC_general_add_k_field": "1",
            "DYNC_ocpc_first_level_request_feedroiq":"1",
            "DYNC_ocpc_deep_white_exp":"1",
            "DYNC_trans_id_from_feedbs":"1",
            "DYNC_ocpc_deep_trans_info":"1",
            "DYNC_ocpc_deep_trans_info_to_tianlu":"1",
            "DYNC_gst_predictor":"1",
            "DYNC_enable_seperate_deeproiq_model":"1",
            "DYNC_move_roiq_to_gst_predictor":"1",
            "DYNC_enable_bes_deeproiq_model":"1",
            "DYNC_enable_bes_paydeeproiq_model":"0",
            "DYNC_enable_bes_rawdeeproiq_model":"1",
            "DYNC_enable_ocpc_deep_obid_pk":"1",
            "DYNC_notice_add_tu_appsid_fix": "1",
            "DYNC_adv_add_ori_bid": "1",
            "DYNC_feedbes_roiq": "1",
            "DYNC_ocpc_feedback": "1",
            "DYNC_add_bes_field":"1",
            "DYNC_bes_media_info":"1",
            "DYNC_enable_feedbesroihq": "1",
            "DYNC_enable_repair_video_tag": "1",
            "DYNC_bes_smart_bid_fix": "1",
            "DYNC_enable_user_flowid": "1",
            "DYNC_enable_user_level_intros_transtype_tag": "1",
            "DYNC_enable_feedbesroihq_only_ocpc_level2": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        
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

        confdict = {
                "DYNC_set_bda_nodiaff_dtime": "1",
                "DYNC_use_goldengate_interest": "1",
                "DYNC_enable_filter_interest_source": "0",
                "DYNC_enable_print_new_interests_num": "1"
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("global_params", "interest_id_max_num", "6")

        confdict = {
                "DYNC_adv_add_ori_bid": "1",
                "DYNC_besroiq_monitor": "1",
                "DYNC_add_bes_field":"1",
                "DYNC_bes_media_info":"1",
                "DYNC_enable_feedbesroihq": "1",
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.setGflag("feedbes_roiq")
        
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedbesroiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=feedroiq_deep_general].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_deeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_deeproiq].recv_priority", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_paydeeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_rawdeeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_clickdeeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_clickrawdeeproiq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_remaindeeproiq].enabled", 1)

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
                "plugin_desc[plugin_name=bes_remain_adjust_bid].alive", 1)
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
                "plugin_desc[plugin_name=bes_boost_set_status_new].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=bes_boost_exit].alive", 1)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]." \
                "plugin_desc[plugin_name=bes_boost_cpm_support].alive", 1)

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

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_vcg_price].alive", 0)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=price]." \
                "plugin_desc[plugin_name=calc_gsp_bes].alive", 1)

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
                "gid_conf[gid=43].stra_desc[name=adv_position_change_retro]."\
                "plugin_desc[plugin_name=process_position].alive", 0)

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
        
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_remaindeeproiq_srcids", "1249,1250,1251,1288")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_remaindeeproiq_bes_levels", "0,1,2,3,4,5,6,7")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_remaindeeproiq_ftypes", "4,1")

        ### customer_center
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=send_customercenter_async].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=data_prepare]"\
                ".plugin_desc[plugin_name=recv_customercenter_async].alive", 1)

        self.t.feedas.ModifyConfByCfmod("global_params", "assistq_num", "3")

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
                "DYNC_bes_boost_explore_switch_fix1": "1",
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

    def test_remain_prem(self):
        """
        test_remain_prem
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[100,200,300,400],'ratio':0.55}\"},"\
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
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        bid_layer_cpm_thr = BidLayerCpmThrDict()
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"100", "ad_cpm_thr":"100"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"200", "ad_cpm_thr":"200"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"300", "ad_cpm_thr":"300"})
        bid_layer_cpm_thr.append(**{"tu":"1288_tu", "bid_layer":"400", "ad_cpm_thr":"400"})
        self.t.feedas.setReloadFile(BidLayerCpmThrDict, bid_layer_cpm_thr)
        
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{\
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "trans_id":1, "is_ocpc_deep":True, \
                        "deep_trans_type":27, "deep_ocpc_bid":40000,
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 182016, "bes_boost_type": 8,
                            "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                            "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":811, "bid":30, "ad_type":188, "bid_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id": 811,
                "winfo_id": 811, "match_type": 0, "mining_type": 0},
            {"idea_id":911, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id": 911,
                "winfo_id": 911, "match_type": 0, "mining_type": 0},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        #confdict = {"bes_level":6}
        #self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {"DYNC_enable_bes_remaindeeproiq_framework":"1",
                    "DYNC_bes_mvp_add_remain_suppport":"1",
                    "DYNC_bes_remain_q_filter":"1",
                    "DYNC_bes_remain_prem_func":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)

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
        
        ### mvp remain dict
        bes_mvp_remain_dict = BesMvpAllocateRemainDict()
        bes_mvp_remain_dict.append(**{"adv_dim": 4, "adv_key": "21111111", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 128, \
                "remainq_thr": 100000, "remainq_bucket_bid": "[\t200000\t10\t500000\t20\t]", \
                "remainq_bucket_cpm": "[\t200000\t10000\t500000\t20000\t]"})
        self.t.feedas.setReloadFile(BesMvpAllocateRemainDict, bes_mvp_remain_dict)
        
        # deeproiq filter dict
        deeproiq_filter_dict = DeeproiqFilterDict()
        deeproiq_filter_dict.append(**{"key":3, "cmatch":545, "deep_trans_type":30, "ad_id":21111111, \
                "deeproiq_thr":300000})
        deeproiq_filter_dict.append(**{"key":1, "cmatch":545, "deep_trans_type":88, "ad_id":456789, \
                "deeproiq_thr":10})
        deeproiq_filter_dict.append(**{"key":1, "cmatch":545, "deep_trans_type":0, "ad_id":2345678, \
                "deeproiq_thr":1000000})
        self.t.feedas.setReloadFile(DeeproiqFilterDict, deeproiq_filter_dict)

        bes_mvp_allocate_dict = BesMvpAllocateDict()
        bes_mvp_allocate_dict.append(**{"adv_dim": 4, "adv_key": "21111111", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 128, \
                "deeproiq_thr": 1000, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t500000\t20\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t500000\t20000\t]", \
                "roiq_thr": 5000, "roiq_bucket_bid": "[\t1000\t10\t]", \
                "roiq_bucket_cpm": "[\t10000\t1000\t]", \
                "ctrq_thr": 20000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]"})
        bes_mvp_allocate_dict.append(**{"adv_dim": 14, "adv_key": "21111111", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 256, \
                "deeproiq_thr": 1000, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t500000\t20\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t500000\t20000\t]", \
                "roiq_thr": 5000, "roiq_bucket_bid": "[\t1000\t10\t]", \
                "roiq_bucket_cpm": "[\t10000\t1000\t]", \
                "ctrq_thr": 20000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]"})
        bes_mvp_allocate_dict.append(**{"adv_dim": 1, "adv_key": "311_1", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 128, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 100000, "assistq_bucket_bid": "[\t200000\t10\t500000\t20\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t500000\t20000\t]", \
                "roiq_thr": 10000, "roiq_bucket_bid": "[\t1000\t10\t]", \
                "roiq_bucket_cpm": "[\t10000\t1000\t]", \
                "ctrq_thr": 10000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]"})
        bes_mvp_allocate_dict.append(**{"adv_dim": 11, "adv_key": "311_1", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 256, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 100000, "assistq_bucket_bid": "[\t200000\t1\t500000\t2\t]", \
                "assistq_bucket_cpm": "[\t200000\t1000\t500000\t2000\t]", \
                "roiq_thr": 10000, "roiq_bucket_bid": "[\t1000\t10\t]", \
                "roiq_bucket_cpm": "[\t10000\t1000\t]", \
                "ctrq_thr": 10000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]"})
        bes_mvp_allocate_dict.append(**{"adv_dim": 2, "adv_key": "41111111_1", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 128, \
                "deeproiq_thr": 1000, "deeproiq_bucket_bid": "[\t1000\t10\t10000\t15\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t10000\t10000\t20000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 1000, "roiq_bucket_bid": "[\t2000\t10\t]", \
                "roiq_bucket_cpm": "[\t2000\t10000\t5000\t20000\t]", \
                "ctrq_thr": 10000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]"})
        bes_mvp_allocate_dict.append(**{"adv_dim": 12, "adv_key": "41111111_1", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 256, \
                "deeproiq_thr": 1000, "deeproiq_bucket_bid": "[\t1000\t1\t10000\t3\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t10000\t2000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 1000, "roiq_bucket_bid": "[\t2000\t10\t]", \
                "roiq_bucket_cpm": "[\t2000\t10000\t5000\t20000\t]", \
                "ctrq_thr": 10000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]"})
        bes_mvp_allocate_dict.append(**{"adv_dim": 3, "adv_key": "511", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 128, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 1000, "roiq_bucket_bid": "[\t2000\t10\t5000\t40\t]", \
                "roiq_bucket_cpm": "[\t2000\t10000\t5000\t20000\t]", \
                "ctrq_thr": 10000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]"})
        bes_mvp_allocate_dict.append(**{"adv_dim": 13, "adv_key": "511", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 256, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 1000, "roiq_bucket_bid": "[\t2000\t1\t5000\t4\t]", \
                "roiq_bucket_cpm": "[\t2000\t1000\t5000\t2000\t]", \
                "ctrq_thr": 10000, "ctrq_bucket_bid": "[\t20000\t10\t]", \
                "ctrq_bucket_cpm": "[\t20000\t10\t]"})
        bes_mvp_allocate_dict.append(**{"adv_dim": 4, "adv_key": "61111111", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 128, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 10000, "roiq_bucket_bid": "[\t2000\t10\t5000\t20\t]", \
                "roiq_bucket_cpm": "[\t2000\t10000\t5000\t20000\t]", \
                "ctrq_thr": 5000, "ctrq_bucket_bid": "[\t20000\t2\t]", \
                "ctrq_bucket_cpm": "[\t20000\t2000\t]"})
        bes_mvp_allocate_dict.append(**{"adv_dim": 14, "adv_key": "61111111", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 256, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 10000, "roiq_bucket_bid": "[\t2000\t10\t5000\t20\t]", \
                "roiq_bucket_cpm": "[\t2000\t10000\t5000\t20000\t]", \
                "ctrq_thr": 5000, "ctrq_bucket_bid": "[\t20000\t1\t]", \
                "ctrq_bucket_cpm": "[\t20000\t1000\t]"})
        bes_mvp_allocate_dict.append(**{"adv_dim": 4, "adv_key": "71111111", "tu": "1288_tu", \
                "bes_boost_id": 0, "bes_boost_type": 128, \
                "deeproiq_thr": 100, "deeproiq_bucket_bid": "[\t1000\t10\t]", \
                "deeproiq_bucket_cpm": "[\t1000\t1000\t]", \
                "assistq_thr": 500000, "assistq_bucket_bid": "[\t200000\t10\t]", \
                "assistq_bucket_cpm": "[\t200000\t10000\t]", \
                "roiq_thr": 10000, "roiq_bucket_bid": "[\t2000\t10\t5000\t20\t]", \
                "roiq_bucket_cpm": "[\t2000\t10000\t5000\t20000\t]", \
                "ctrq_thr": 20000, "ctrq_bucket_bid": "[\t30000\t1\t]", \
                "ctrq_bucket_cpm": "[\t20000\t1000\t]"})
        self.t.feedas.setReloadFile(BesMvpAllocateDict, bes_mvp_allocate_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.2})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ###### ctrq
        idea_ctrq_dict = idea_ctrq()
        idea_ctrq_dict.append(**{"idea_id":111, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":211, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":311, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":411, "ctrq":10000})
        idea_ctrq_dict.append(**{"idea_id":511, "ctrq":10000})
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
        
        results_remain = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_remaindeeproiq", "q": 0.006666, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesRemainDeeproiqData(results_remain)
        
        bes_remaindeeproiq_userid_dict = FeedbesremaindeeproiqUseridDict()
        bes_remaindeeproiq_userid_dict.append(**{"userid": '21111111', "deep_trans_type": "27", \
                "remain_deep_trans_type": "30"})
        self.t.feedas.setReloadFile(FeedbesremaindeeproiqUseridDict, bes_remaindeeproiq_userid_dict)
        
        bes_remain_prem_dict = BesRemainPremDict()
        bes_remain_prem_dict.append(**{"userid":21111111, "cmatch":700, "tu":"*", \
                "remain_trans_type":30, "remain_stack":60000, \
                "right_slope":0.2, "left_slope":0.15, "prem_max": 1.3, "prem_min": 0.8})
        self.t.feedas.setReloadFile(BesRemainPremDict, bes_remain_prem_dict)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        ### remainq model log
        exp_str = "unset bes_remaindeeproiq_model model bit"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "seek FeedbesremaindeeproiqUseridDict success"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[211], user_id[21111111] is hint adv"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user_id [21111111] bes_remaindeeproiq_srcids[1249,1250,1251,1288] "\
                "cur src_id[1288] deep_trans_type[27] remain_deep_trans_type[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bes_remaindeeproiq_model src_id[1288] in [1249,1250,1251,1288]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "remain_deeproiq[0] before setting"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[211] remain_deeproiq[6666]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_remain_adjust_bid] prem skip no remain[0]: user_id[11111111], "\
                "bid_type[3], ocpc_level[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_remain_adjust_bid] adv[211] userid[21111111] tu[1288_tu] adjust bid "\
                "from [6] to [5] with remain_prem_ratio[0.866665] ori_prem_ratio[0.866665] "\
                "from remainq[6666] remain_stack[60000] right_slope[0.200000] "\
                "left_slope[0.150000] prem_max[1.300000] prem_min[0.800000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_remain_adjust_bid] prem skip no_ocpc: user_id[81111111], "\
                "bid_type[1], ocpc_level[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def test_remain_prem2(self):
        """
        test_remain_prem
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[100,200,300,400],'ratio':0.55}\"},"\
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
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{\
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "trans_id":1, "is_ocpc_deep":True, \
                        "deep_trans_type":27, "deep_ocpc_bid":40000,
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 182016, "bes_boost_type": 8,
                            "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                            "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":811, "bid":30, "ad_type":188, "bid_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id": 811,
                "winfo_id": 811, "match_type": 0, "mining_type": 0},
            {"idea_id":911, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id": 911,
                "winfo_id": 911, "match_type": 0, "mining_type": 0},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        #confdict = {"bes_level":6}
        #self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {"DYNC_enable_bes_remaindeeproiq_framework":"1",
                    "DYNC_bes_mvp_add_remain_suppport":"1",
                    "DYNC_bes_remain_q_filter":"1",
                    "DYNC_enable_remainq_visit_deeproiq":"1",
                    "DYNC_bes_remain_prem_func":"1",
                    "DYNC_get_remainq_skip_deep_limit":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)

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
        
        results_remain = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_remaindeeproiq", "q": 0.006666, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesRemainDeeproiqData(results_remain)

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_remaindeeproiq].adv_list_name", "bes_remainq_advlist")
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[311] inserted into bes_remainq_advlist advlist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user_id [31111111] bes_remaindeeproiq_srcids[1249,1250,1251,1288]"\
                    " cur src_id[1288] deep_trans_type[0] remain_deep_trans_type[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
    def test_remain_cpa_trunc(self):
        """
        test_remain_cpa_trunc
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[100,200,300,400],'ratio':0.55}\"},"\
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
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{\
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "trans_id":1, "is_ocpc_deep":True, \
                        "deep_trans_type":27, "deep_ocpc_bid":40000,
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 182016, "bes_boost_type": 8,
                            "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                            "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":811, "bid":30, "ad_type":188, "bid_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id": 811,
                "winfo_id": 811, "match_type": 0, "mining_type": 0},
            {"idea_id":911, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id": 911,
                "winfo_id": 911, "match_type": 0, "mining_type": 0},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        #confdict = {"bes_level":6}
        #self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {"DYNC_enable_bes_remaindeeproiq_framework":"1",
                    "DYNC_bes_mvp_add_remain_suppport":"1",
                    "DYNC_enable_remainq_visit_deeproiq":"1",
                    "DYNC_get_remainq_skip_deep_limit":"1",
                    "DYNC_bes_remain_cpa_limit":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_trunc_bid_by_bidtype].alive", 1)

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
        
        results_remain = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_remaindeeproiq", "q": 0.006666, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesRemainDeeproiqData(results_remain)

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_remaindeeproiq].adv_list_name", "bes_remainq_advlist")
        
        remain_limit_dict = BesRemainCpaLimitDict()
        remain_limit_dict.append(**{"userid": 31111111, "cmatch": 700, "remain_cpa": 360, "limit_ratio": 1.2})
        self.t.feedas.setReloadFile(BesRemainCpaLimitDict, remain_limit_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[311] inserted into bes_remainq_advlist advlist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user_id [31111111] bes_remaindeeproiq_srcids[1249,1250,1251,1288]"\
                    " cur src_id[1288] deep_trans_type[0] remain_deep_trans_type[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_trunc_bid_by_bidtype] hit bes_remain_cpa_limit_dict, user[31111111] "\
                "cmatch[700], get remain_cpa[360] limit_ratio[1.200000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_trunc_bid_by_bidtype] user[31111111] cmatch[700], remain_cpa[3600] "\
                "limit_ratio[1.200000] remainq[6666] change old_bid[3] to new_bid[2] with limit[2]."
        
    def test_remain_bid_bagging(self):
        """
        test_remain_bid_bagging
        """
        general_trans_data = '{"data_type":"feedas",' \
                             '"trans_info_list":[{"key":"beid","value":"111111" },' \
                             '{"key":"device_id", "value":"866111038940704" },' \
                             "{\"key\":\"bid_layer_info\",\"value\":\"{'layer':[100,200,300,400],'ratio':0.55}\"},"\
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
                "req_num_0":2,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":general_trans_data,
                "shown_info":"",
                "req_print":"wadptid:555555511118888; wuid:wiaui_1309841333_7833; \
                        wosid:1; wbwsver:IE_explorer; wosver:windows; \
                        wbwsid:800; wpt:2; cuid:A377367517B4C7570DE8A5B1EB191DD2"}
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
            "general_trans_info":{\
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "trans_id":1, "is_ocpc_deep":True, \
                        "deep_trans_type":27, "deep_ocpc_bid":40000,
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000},
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 182016, "bes_boost_type": 8,
                            "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                            "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            {"idea_id":811, "bid":30, "ad_type":188, "bid_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id": 811,
                "winfo_id": 811, "match_type": 0, "mining_type": 0},
            {"idea_id":911, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id": 911,
                "winfo_id": 911, "match_type": 0, "mining_type": 0},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        #confdict = {"bes_level":6}
        #self.t.feedas.setConfsValue("imas_tester", **confdict)
        
        confdict = {"DYNC_enable_bes_remaindeeproiq_framework":"1",
                    "DYNC_bes_mvp_add_remain_suppport":"1",
                    "DYNC_enable_remainq_visit_deeproiq":"1",
                    "DYNC_get_remainq_skip_deep_limit":"1",
                    "DYNC_bes_iaa_remain_bid_bagging":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]." \
                "plugin_desc[plugin_name=bes_ocpc_iaa_remain_bid].alive", 1)
        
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
        
        results_remain = [{"instance_error_no": 0, "instance_results": \
            [{"q_error_no": 0, "q_name": "bes_remaindeeproiq", "q": 0.006666, "pv": 1, "is_pv_conf": False}]}]
        self.t.new_predictor_stub.setBesRemainDeeproiqData(results_remain)

        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
                "new_predict_phases[phase_name=unified_predict_phase]."
                "models[model_name=bes_remaindeeproiq].adv_list_name", "bes_remainq_advlist")
        
        remain_bag_dict = BesIAARemainBagBidDict()
        remain_bag_dict.append(**{"userid": 31111111, "unitid": 0, "cmatch": 700,
                "remain_cpa": 2000, "weight": 0.3})
        self.t.feedas.setReloadFile(BesIAARemainBagBidDict, remain_bag_dict)
        
        remain_limit_dict = BesRemainCpaLimitDict()
        remain_limit_dict.append(**{"userid": 31111111, "cmatch": 700, "remain_cpa": 360, "limit_ratio": 1.2})
        self.t.feedas.setReloadFile(BesRemainCpaLimitDict, remain_limit_dict)
        
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "adv[311] inserted into bes_remainq_advlist advlist"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user_id [31111111] bes_remaindeeproiq_srcids[1249,1250,1251,1288]"\
                    " cur src_id[1288] deep_trans_type[0] remain_deep_trans_type[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_ocpc_iaa_remain_bid] hit bes_iaa_remain_bag_bid_dict, user[31111111] "\
                "unit[311] cmatch[700] set remain_cpa[2000] remain_weight[0.300000]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_ocpc_iaa_remain_bid] adv[311] get remain_bag_bid[6] from weight[0.300000] "\
                "shallow_bid[3.0000] remain_bid[13.3320] obid[1500] roiq[0.0020] remaincpa[2000] "\
                "remainq[0.0067] reach_adjust_coe[1.0000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_multarget_pricesort_score] adv[311] com_idea_id[0] bid[6] pricesort_q[10000] "\
                "pricesort_score[60000] multarget_score[0.00] ue_loss[0.00] multarget_pricesort_score[60000.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        exp_str = "[bes_ocpc_iaa_remain_bid] adv[311] bid[6] pricesort_score[60000] "\
                "multarget_pricesort_score[60000.00]."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
