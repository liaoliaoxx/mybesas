#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wangjingwen02
@copyright: Baidu Inc
@date: 2022.07.19
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesRtaBucketSupport(FeedAsCase):
    """
    TestBesRtaBucketSupport
    """
    OWNER = "wangjingwen02"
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
            "DYNC_rta_status_into_asplog":1,
            "DYNC_enable_rta_obid_value":1,
            "DYNC_bes_asp_add_rta_obid":1,
            "DYNC_bes_proxy_add_rta_obid":1,
            "DYNC_ignore_provider":"1",
            "DYNC_add_eshop_type": "1",
            "DYNC_add_bes_related_field":"1",
            "DYNC_add_ecom_store_type_to_k_field": "1",
            "DYNC_bes_thr_filter_pass_miningtype": "1",
            "DYNC_add_adx_trans": "1",
            "DYNC_adx_dmp_info":"1",
            "DYNC_close_old_dmp":"1",
            "DYNC_add_adx_dmp_location":"1",
            "DYNC_url_wildcard_rta_convs_control":"1",
            "DYNC_url_wildcard_add_rta_cache_qid":"1",
            "DYNC_support_rta_cpc_bid":"1",
            "DYNC_besroiq_monitor": "1",
            "DYNC_bes_update_rta_bid_rise":'1',
            "DYNC_bes_rta_bid_adv_adjust":'1',
            "DYNC_enable_bes_rta_adjust_ratio":'1',
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        # set upin pid, cid, age_id
        #region_info = 'pid:1 cid:0 tag:0 ip_loc {gps: "12956208_4832164_20_222_1234567", \
        #        gps_src:1,business: "zhongguancun", geo {city_id:1, city_name: "beijin", \
        #        district_id:100204, district_name:"haidian",range_id:4498,range_name: "xierqi"}}'
        #self.t.usergatestub.setRegion_Info(region_info)
        #cookieid =  "age_id:4 age_weight:100 gender_id:1 gender_weight:100"
        #self.t.usergatestub.setDirectionalCrowd_Info(cookieid)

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
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=set_bes_rta_adjust_ratio].alive", 1)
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
                "plugin_desc[plugin_name=ocpc_bid].alive", 0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_ocpc_bid_ratio_support].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=43].stra_desc[name=smart_bid]."\
                "plugin_desc[plugin_name=bes_ocpc_bid_ratio_support]."\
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
                "plugin_desc[plugin_name=besroiq_smart_bid].alive", 1)
        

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

        ### 助攻q相关配置
        self.t.feedas.ModifyConfByCfmod("global_params", "assistq_num", "3")

        ## UserCenter桩
        #ucdata = FeedAsUserCenterStubData()
        #offline_xbox_dicts = {"bes_user_tags": [98881, 11002, 11001]}## todo:
        #ucdata.setOfflineXboxDicts(offline_xbox_dicts)
        #self.t.usercenterstub.setUCData(ucdata)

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
                "DYNC_bes_mvp_trade_dianshang": "1",
        }
        self.t.feedas.setConfsValue("switches", **confdict)

        ### boost->global_params
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_support_need_customercenter", "8")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_strong_support_remark_mining_type_list", "77")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_pv_limit", "5")
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_remark_adcpm_ratio", 10.0)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_boost_type_bit_list", "0,1,2,3,4,6,8") ##加上电商rta的bit
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_support_pass_thr_filter", 255)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_support_pass_deeproiq_filter", 255)
        self.t.feedas.ModifyConfByCfmod("global_params", "bes_support_pass_dup_filter", 255)

    def test_1(self):
        """
        1. 流量: 分层流量(属于保价流量), 最终广告无填充，走补余策略
        2. 广告有: 正常top1广告、冷启动(type=4)、行业boost(type=8)、行业刷次扶持(type=16), 助攻boost(type=64)、mvp补余(type=128)、mvp已填充(type=256);
        3. 访问CC: 行业boost, 获得累积扶持损失数据;
        4. 退场: 行业boost->预算退场、助攻boost->助攻门槛退场、mvp补余-q门槛退场、mvp已填充-q门槛退场;
        5. 补余逻辑生效, 补余后超底价，会被压到底价附近, 由于补余后为top1, 无需cpm扶持;
        """

        ### 访问CC的boost_type
        #ccdata = FeedAsCustomerCenterStubData()
        '''
        shows = [
        {"unit": 111, "trans": 1, "shows": 40000, "clicks": 500, "convs": 2,
                "day_shows":20000, "day_clicks": 300, "day_convs":2,
                "cold_boot_cpm_decay": 2000, "day_cold_boot_cpm_decay": 100},
        {"unit": 211, "trans": 1, "shows": 4, "clicks": 500, "convs": 15,
                "day_shows":20000, "day_clicks": 300, "day_convs":5,
                "cold_boot_cpm_decay": 0, "day_cold_boot_cpm_decay": 0},
        {"unit": 311, "trans": 1, "shows": 4, "clicks": 500, "convs": 15,
                "day_shows":2000000, "day_clicks": 300, "day_convs":15,
                "cold_boot_cpm_decay": 100, "day_cold_boot_cpm_decay": 3000},
        {"unit": 411, "trans": 1, "shows": 10000000, "clicks": 100000, "convs": 2,
                "day_shows":60000, "day_clicks": 720, "day_convs":0,
                "cold_boot_cpm_decay": 2000, "day_cold_boot_cpm_decay": 5000},
        {"unit": 711, "trans": 1, "shows": 10000000, "clicks": 100000, "convs": 2,
                "day_shows":60000, "day_clicks": 720, "day_convs":0,
                "cold_boot_cpm_decay": 2000, "day_cold_boot_cpm_decay": 500000}]
        ccdata.setShows(shows)
        self.t.customercenterstub.setData(ccdata)
        '''

        ### 流量配置
        # 带价格标签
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

        ### 广告
        ###### 广告桩
        feedbsdata = FeedAsFeedProxyStubData()
        update = [\
            ### ocpc广告(老boost广告 & 刷次扶持广告)
            {"idea_id":111, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":11111111, "plan_id": 111, "unit_id": 111,
                "winfo_id": 111, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "rta_bid_type":1, "ori_ocpc_bid":2000, "rta_status":19, 
                "rta_bid_rise": 1.0, "rta_cache_qid": 12345, "ori_bid": 123,
            "general_trans_info":{\
                    "bes_boost_info": {"bes_boost_id": 28416, "bes_boost_type": 8,
                        "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & 补余被退场)
            {"idea_id":211, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":21111111, "plan_id": 211, "unit_id": 211,
                "winfo_id": 211, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "rta_bid_type":2, "ori_ocpc_bid":0, "rta_status":19, 
                "rta_bid_rise": 1.5, "rta_cache_qid": 12345, "ori_bid": 0,
                "general_trans_info":{\
                        "trans_id":1, "is_ocpc_deep":True, \
                        "deep_trans_type":27, "deep_ocpc_bid":40000,
                        "bes_boost_info": {"bes_boost_id": 54016, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-assitq筛选-查询key=unitid & mining_type)
            {"idea_id":311, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":31111111, "plan_id": 311, "unit_id": 311,
                "winfo_id": 311, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "rta_bid_type":2, "ori_ocpc_bid":0, "rta_status":19, 
                "rta_bid_rise": 2.5, "rta_cache_qid": 12345, "ori_bid": 0,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 79616, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(助攻广告 & mvp补余/已填充广告-deeproiq筛选-查询key=userid & mining_type)
            {"idea_id":411, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":41111111, "plan_id": 411, "unit_id":411,
                "winfo_id": 411, "match_type": 14, "mining_type": 1,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "rta_bid_type":1, "ori_ocpc_bid":200, "rta_status":19, 
                "rta_bid_rise":1.0, "rta_cache_qid": 12345, "ori_bid": 500,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 105216, "bes_boost_type": 64,
                        "bes_boost_target_budget": 0, "bes_boost_spend_budget": 0,
                        "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### ocpc广告(mvp补余/已填充广告-roiq筛选-查询key=unitid)
            {"idea_id":511, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":51111111, "plan_id": 511, "unit_id": 511,
                "winfo_id": 511, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "rta_bid_type":1, "ori_ocpc_bid":200, "rta_status":19, 
                "rta_bid_rise":1.0, "rta_cache_qid": 12345, "ori_bid": 500},
            ### ocpc广告(mvp补余/已填充广告-ctrq筛选-查询key=userid)
            {"idea_id":611, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":61111111, "plan_id": 611, "unit_id": 611,
                "winfo_id": 611, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "rta_bid_type":2, "ori_ocpc_bid":200, "rta_status":19, 
                "rta_bid_rise":1.5, "rta_cache_qid": 12345, "ori_bid": 500},
            ### ocpc广告(冷启动广告 & 补余广告-被退场)
            {"idea_id":711, "bid":20, "ad_type":188, "bid_type": 3, "trans_type": 1,
                "user_id":71111111, "plan_id": 711, "unit_id": 711,
                "winfo_id": 711, "match_type": 14, "mining_type": 0,
                "ocpc_level":2, "ocpc_bid":1500, "roi_q_value":1000,
                "general_trans_info":{\
                        "bes_boost_info": {"bes_boost_id": 182016, "bes_boost_type": 8,
                            "bes_boost_target_budget": 80000, "bes_boost_spend_budget": 50000,
                            "bes_boost_cpm_delta": 10000, "bes_boost_exit_status": 0}}},
            ### cpc广告(冷启动广告扶持)
            {"idea_id":811, "bid":30, "ad_type":188, "bid_type": 1,
                "user_id":81111111, "plan_id": 811, "unit_id": 811,
                "winfo_id": 811, "match_type": 0, "mining_type": 0},
            ### cpc广告(普通广告，预计top1)
            {"idea_id":911, "bid":32, "ad_type":188, "bid_type": 1,
                "user_id":91111111, "plan_id": 911, "unit_id": 911,
                "winfo_id": 911, "match_type": 0, "mining_type": 0},]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        #confdict = {"bes_level":6}
        #self.t.feedas.setConfsValue("imas_tester", **confdict)

        confdict = {"DYNC_enable_bes_remaindeeproiq_framework":"1",
                    "DYNC_bes_mvp_add_remain_suppport":"1",
                    "DYNC_bes_remain_q_filter":"1"}
        self.t.feedas.setConfsValue("switches", **confdict)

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
        # 兴趣id
        '''
        data = FeedAsGoldenGateStubData()
        data.data = {
                "interest_list": [\
                        {"id": 50002, "weight": 1000, "source": 3, "intentq": 0.0, "behavior": 'game'},
                        {"id": 50003, "weight": 200000, "source": 4, "intentq": 0.0, "behavior": 'edu'},
                        ]
                }
        self.t.goldengatestub.setGoldenGateData(data)
        '''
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
        ### roiq筛选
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
                "ctrq_bucket_cpm": "[\t20000\t1000\t]"})
        self.t.feedas.setReloadFile(BesMvpAllocateDict, bes_mvp_allocate_dict)

        ### mvp_bank
        bes_mvp_bank_dict = BesMvpBankDict()
        bes_mvp_bank_dict.append(**{"userid": 91111111, "tu": "1288_tu", \
                "push_ratio": 0.95, "user_bank_ratio": 0.8, "tu_bank_ratio": 0.2})
        self.t.feedas.setReloadFile(BesMvpBankDict, bes_mvp_bank_dict)

        ### rta bucket
        bes_rta_adjust_ratio_dict = BesRtaAdjustRatioDict()
        bes_rta_adjust_ratio_dict.append(**{"user_id": 11111111, "tu": "1288_tu", "rta_type": 1, "rta_thr": 100, \
                "rta_bucket_ratio": "[\t1000\t0.8\t2000\t1.5\t3000\t2.0\t]"})
        bes_rta_adjust_ratio_dict.append(**{"user_id": 11111111, "tu": "0", "rta_type": 1, "rta_thr": 100, \
                "rta_bucket_ratio": "[\t1000\t1.2\t2000\t1.5\t]"})
        bes_rta_adjust_ratio_dict.append(**{"user_id": 21111111, "tu": "1288_tu", "rta_type": 2, "rta_thr": 1.5, \
                "rta_bucket_ratio": "[\t1\t1.2\t1.5\t2\t]"})
        bes_rta_adjust_ratio_dict.append(**{"user_id": 41111111, "tu": "0", "rta_type": 1, "rta_thr": 5000, \
                "rta_bucket_ratio": "[\t1000\t2.15\t2000\t2.3\t5000\t3.8\t]"}) 
        bes_rta_adjust_ratio_dict.append(**{"user_id": 51111111, "tu": "1288_tu", "rta_type": 1, "rta_thr": 1000, \
                "rta_bucket_ratio": "[\t500\t0.5\t800\t1.0\t1000\t2.5\t2000\t0.8\t]"})
        bes_rta_adjust_ratio_dict.append(**{"user_id": 61111111, "tu": "1288_tu", "rta_type": 2, "rta_thr": 0.6, \
                "rta_bucket_ratio": "[\t0\t0.1\t0.4\t0.5\t0.8\t0.8\t1.8\t1.2\t1.5\t1.8\t]"})
        self.t.feedas.setReloadFile(BesRtaAdjustRatioDict, bes_rta_adjust_ratio_dict)

        ### rta bucket
        bes_dianshang_rta_adjust_dict = BesDianshangRtaAdjustDict()
        bes_dianshang_rta_adjust_dict.append(**{"user_id": 11111111, "tu": "1288_tu", "rta_type": 1, "obid_thr": 100, \
                "rta_bucket_bid": "[\t1000\t1\t2000\t2\t]", \
                "rta_bucket_cpm": "[\t1000\t500000\t2000\t800000\t]"})
        bes_dianshang_rta_adjust_dict.append(**{"user_id": 11111111, "tu": "0", "rta_type": 1, "obid_thr": 100, \
                "rta_bucket_bid": "[\t1000\t18\t2000\t28\t]", \
                "rta_bucket_cpm": "[\t1000\t500000\t2000\t800000\t]"})
        bes_dianshang_rta_adjust_dict.append(**{"user_id": 21111111, "tu": "1288_tu", "rta_type": 2, "obid_thr": 1500, \
                "rta_bucket_bid": "[\t1000\t15\t2000\t20\t]", \
                "rta_bucket_cpm": "[\t1000\t500000\t2000\t800000\t]"})
        bes_dianshang_rta_adjust_dict.append(**{"user_id": 41111111, "tu": "0", "rta_type": 1, "obid_thr": 500, \
                "rta_bucket_bid": "[\t2000\t8\t3000\t20\t]", \
                "rta_bucket_cpm": "[\t1000\t50000\t2000\t1000000\t5000\t2000000\t]"}) 
        bes_dianshang_rta_adjust_dict.append(**{"user_id": 51111111, "tu": "1288_tu", "rta_type": 1, "obid_thr": 2000, \
                "rta_bucket_bid": "[\t2000\t10\t5000\t20\t]", \
                "rta_bucket_cpm": "[\t2000\t0\t3000\t500000\t]"})
        bes_dianshang_rta_adjust_dict.append(**{"user_id": 61111111, "tu": "1288_tu", "rta_type": 2, "obid_thr": 200, \
                "rta_bucket_bid": "[\t]", \
                "rta_bucket_cpm": "[\t1000\t500000\t]"})
        self.t.feedas.setReloadFile(BesDianshangRtaAdjustDict, bes_dianshang_rta_adjust_dict)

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

        ### 发送请求
        self.t.feedas.restart()
        self.t.tester.sendReq()

        ### tu属于分层保价流量
        exp_str = "tu[1288_tu] mincpm[0] bes_flow_adcpm_type[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ### rta分档调biratio
        exp_str = "enable_bes_rta_adjust_ratio"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        ### adv1
        exp_str = "adv[11111111] rta_bid_type[1] tu[1288_tu] seek data in bes_rta_adjust_ratio_dict, hit_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "rta_key[1500] rta_ratio_vec.size: 3"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "rta_ratio_vec: i: 0, key: 1000.00, value: 0.80"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "rta_ratio_vec: i: 1, key: 2000.00, value: 1.50"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[11111111] tu[1288_tu] rta_bid_type[1] use ocpc_bid[1500] rta_bid_rise[1.00] "\
                "rta_thr[100.00] set is_need_rta_adjust[1] bes_rta_adjust_ratio[1.50]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[11111111] rta_bid_type[1] adjust ocpc_bid_ratio[1.500] with bes_rta_adjust_ratio[1.500]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        ### adv2
        exp_str = "adv[21111111] rta_bid_type[2] tu[1288_tu] seek data in bes_rta_adjust_ratio_dict, hit_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "rta_key[1.50] rta_ratio_vec.size: 2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "rta_ratio_vec: i: 0, key: 1.00, value: 1.20"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "rta_ratio_vec: i: 1, key: 1.50, value: 2.00"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[21111111] tu[1288_tu] rta_bid_type[2] use ocpc_bid[1500] rta_bid_rise[1.50] "\
                "rta_thr[1.50] set is_need_rta_adjust[0] bes_rta_adjust_ratio[1.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))     
        ### adv3
        exp_str = "adv[31111111] rta_bid_type[2] tu[1288_tu] not found in bes_rta_adjust_ratio_dict, hit_flag[0]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))   
        ### adv4
        exp_str = "adv[41111111] rta_bid_type[1] seek data in bes_rta_adjust_ratio_dict, hit_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))   
        exp_str = "adv[41111111] tu[1288_tu] rta_bid_type[1] use ocpc_bid[1500] rta_bid_rise[1.00] "\
                "rta_thr[5000.00] set is_need_rta_adjust[0] bes_rta_adjust_ratio[1.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        ### adv5
        exp_str = "adv[51111111] rta_bid_type[1] tu[1288_tu] seek data in bes_rta_adjust_ratio_dict, hit_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "rta_key[1500] rta_ratio_vec.size: 4"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "rta_ratio_vec: i: 0, key: 500.00, value: 0.50"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "rta_ratio_vec: i: 1, key: 800.00, value: 1.00"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "rta_ratio_vec: i: 2, key: 1000.00, value: 2.50"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "rta_ratio_vec: i: 3, key: 2000.00, value: 0.80"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "adv[51111111] tu[1288_tu] rta_bid_type[1] use ocpc_bid[1500] rta_bid_rise[1.00] "\
                "rta_thr[1000.00] set is_need_rta_adjust[1] bes_rta_adjust_ratio[0.80]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "adv[51111111] rta_bid_type[1] adjust ocpc_bid_ratio[0.800] with bes_rta_adjust_ratio[0.800]"  
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))   

        ### adv6
        exp_str = "adv[61111111] rta_bid_type[2] tu[1288_tu] seek data in bes_rta_adjust_ratio_dict, hit_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "rta_key[1.50] rta_ratio_vec.size: 5"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "rta_ratio_vec: i: 0, key: 0.00, value: 0.10"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "rta_ratio_vec: i: 1, key: 0.40, value: 0.50"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "rta_ratio_vec: i: 2, key: 0.80, value: 0.80"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "rta_ratio_vec: i: 3, key: 1.80, value: 1.20"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))  
        exp_str = "adv[61111111] tu[1288_tu] rta_bid_type[2] use ocpc_bid[1500] rta_bid_rise[1.50] "\
                "rta_thr[0.60] set is_need_rta_adjust[1] bes_rta_adjust_ratio[1.20]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))      
        exp_str = "adv[61111111] rta_bid_type[2] adjust ocpc_bid_ratio[1.200] with bes_rta_adjust_ratio[1.200]"  
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))   
        ### adv1(老boost通路标记)
        exp_str = "bes_boost_support: adv[111], bes_pv_need_cpm_support[1] is_need_cpm_support[1], "\
                "is_bes_boost_adv[1] bes_boost_type[8] bes_support_type[8], "\
                "bes_boost_cpm_delta[1000] bes_boost_cpm_delta_vector->[1000], "\
                "bes_boost_cpm_ratio[1.00] bes_boost_cpm_ratio_vector->[1.00], "\
                "bes_boost_price_ratio[1.00] bes_boost_price_ratio_vector->[1.00], "\
                "bes_boost_adcpm_ratio[1.00] bes_boost_adcpm_ratio_vector->[1.00]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        ## adv1(boost刷次通路标记)
        exp_str = "bes_pv_support: adv[111] deviceid_pv[3], bes_pv_need_cpm_support[1] is_need_cpm_support[1], "\
                "bes_support_type[24] bes_boost_type[24], cpm_delta[10000] bes_boost_cpm_delta_vector->[10000], "\
                "cpm_ratio[1.10] bes_boost_cpm_ratio_vector->[1.10]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        ## adv1(电商rta扶持)命中词典，rta_bid_type=1读取bid_ratio和cpmdelta
        exp_str = "adv[11111111] rta_bid_type[1] tu[1288_tu] seek data in dianshang_rta_adjust_dict, hit_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bucket_bid_vec.size: 2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bucket_bid_vec: i: 0, key: 1000, value: 1"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bucket_bid_vec: i: 1, key: 2000, value: 2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bucket_cpm_vec.size: 2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bucket_cpm_vec: i: 0, key: 1000, value: 500000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bucket_cpm_vec: i: 1, key: 2000, value: 800000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[11111111] rta_bid_type[1] ocpc_bid[1500] obid_thr[100] seek dianshang_rta_adjust_dict: "\
                "is_bes_boost_adv[1] bes_boost_type[26] bes_support_type[26] bes_pv_need_cpm_support[1] "\
                "is_need_cpm_support[1] bes_boost_bid_delta[2] bes_boost_cpm_delta[800000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ### adv2(boost刷次通路标记)
        exp_str = "bes_pv_support: adv[211] deviceid_pv[3], bes_pv_need_cpm_support[1] is_need_cpm_support[1], "\
                "bes_support_type[16] bes_boost_type[80], cpm_delta[10000] bes_boost_cpm_delta_vector->[10000], "\
                "cpm_ratio[1.50] bes_boost_cpm_ratio_vector->[1.50]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        ### adv2(助攻通路标记)
        exp_str = "bes_boost_assitq: adv[211], bes_pv_need_cpm_support[1] is_need_cpm_support[1], "\
                "is_bes_boost_adv[1] bes_boost_type[80] bes_support_type[80], "\
                "bes_boost_cpm_delta[1000] bes_boost_cpm_delta_vector->[1000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        ## adv2(电商rta扶持)命中词典，rta_bid_type=2 读取bid_ratio和cpmdelta
        exp_str = "adv[21111111] rta_bid_type[2] tu[1288_tu] seek data in dianshang_rta_adjust_dict, hit_flag[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bucket_bid_vec.size: 2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bucket_bid_vec: i: 0, key: 1000, value: 15"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bucket_bid_vec: i: 1, key: 2000, value: 20"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bucket_cpm_vec.size: 2"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bucket_cpm_vec: i: 0, key: 1000, value: 500000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "bucket_cpm_vec: i: 1, key: 2000, value: 800000"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "adv[21111111] rta_bid_type[2] ocpc_bid[1500] obid_thr[1500] seek dianshang_rta_adjust_dict: "\
                "is_bes_boost_adv[1] bes_boost_type[82] bes_support_type[82] bes_pv_need_cpm_support[1] "\
                "is_need_cpm_support[1] bes_boost_bid_delta[20] bes_boost_cpm_delta[800000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))


        ### adv3(助攻通路标记)
        exp_str = "bes_boost_assitq: adv[311], bes_pv_need_cpm_support[1] is_need_cpm_support[1], "\
                "is_bes_boost_adv[1] bes_boost_type[64] bes_support_type[64], "\
                "bes_boost_cpm_delta[1000] bes_boost_cpm_delta_vector->[1000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ## adv1(电商rta扶持)未命中词典
        exp_str = "adv[31111111] rta_bid_type[2] tu[1288_tu] not found in dianshang_rta_adjust_dict, hit_flag[0]"

        ### adv4(助攻通路标记)
        exp_str = "bes_boost_assitq: adv[411], bes_pv_need_cpm_support[1] is_need_cpm_support[1], "\
                "is_bes_boost_adv[1] bes_boost_type[64] bes_support_type[64], "\
                "bes_boost_cpm_delta[1000] bes_boost_cpm_delta_vector->[1000]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        ###k域
        exp_str = "kfield add adv[51111111] rta_adjust_ratio[0.800]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
