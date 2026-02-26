#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
@author: gaoyinglei
@copyright: Baidu Inc
@date: 2022.08.11
"""
from lib.feedasmodule.feedas_import import *
import time

class TestBesMinpriceAdjust(FeedAsCase):
    """
    test bes minprice adjust
    """

    OWNER = "gaoyinglei"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 44)
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1301].product_type",
                "5")
        self.t.feedas.ModifyConfByCfmod("src_info",
                "src_infos[src_id=1301].gid",
                "44")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=prepare]."\
                "plugin_desc[plugin_name=transfer_ratio]."\
                "plugin_params.transfer_ratio", 1.0)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=thr_filter].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=thr_filter]."\
                "plugin_params.bes_appsid_skip_minbid_filter", "d09479c2,c757fe0a,d6396a13,f7c0cb76")
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=deeproiq_filter].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=deeproiq_filter]."\
                "plugin_params.bes_appsid_skip_deeproiq_filter", "d09479c2,c757fe0a,d6396a13,f7c0cb76")


        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.is_set_minprice", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_new].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status_new]."\
                "plugin_params.is_set_minprice", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=price]."\
                "plugin_desc[plugin_name=calc_gsp_bes].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=price]."\
                "plugin_desc[plugin_name=calc_gsp_bes]."\
                "plugin_params.is_set_minprice", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=thr_filter].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
                "gid_conf[gid=44].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=thr_filter]."\
                "plugin_params.is_skip_bes_appsid_tu_minbid_filter", 1) 
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=thr_filter]."\
                "plugin_params.recall_advs_from_minbid_filter", 1)

        confdict = {
            "DYNC_notice_add_tu_appsid_fix": "1",
            "DYNC_ocpc_feedback": "1",
            "DYNC_bes_shop_skip_minbid_filter": "1",
            "DYNC_bes_shop_skip_deeproiq_filter": "1",
            "DYNC_bes_appsid_entityid_filter": "1",
            "DYNC_get_enetity_id_from_proxy": "1",
            "DYNC_bes_multarget_score": "1",
            "DYNC_component_mt": 1,
            "DYNC_add_bes_cache": 1,
            "DYNC_add_bes_cache_by_tu": 1,
            "DYNC_enable_redis": 1,
            "DYNC_notice_add_tu_appsid_fix": 1,
            "DYNC_add_litesearch_redis_module": 1,
            "DYNC_bes_feedas_log_update_cache": 1,
            "DYNC_fix_qimao_cache": 1,
            "DYNC_tu_ignore_feedas_module": 1,
            "DYNC_enable_skip_cache": 1,
            "DYNC_rta_session_cache": 1,
            "DYNC_rta_nores_skip_process": 0,
            "DYNC_enable_cache_pa": 1,
            "DYNC_enable_cache_multi_product": 1,
            "DYNC_pa_flow_control_fix": 1,
            }

        self.t.feedas.setConfsValue("switches", **confdict)

    def test_recall(self):
        """test_recall"""
        # minbid 设置
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.is_set_minbid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.minbid", 2)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.bid_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=thr_filter]."\
                "plugin_params.recall_advs_min_thr", 3)

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1301", "value_list":[' \
                    '{"key":"wi","value":"1301_wi"},' \
                    '{"key":"fn","value":"1301_fn"},' \
                    '{"key":"ctk","value":"1301_ctk"},' \
                    '{"key":"tu","value":"713_tu_2"},' \
                    '{"key":"adclass", "value":"1301_adclass"},' \
                    '{"key":"tm","value":"1301_tm"},' \
                    '{"key":"acid","value":"1301_acid"},' \
                    '{"key":"sdk_v","value":"1301_sdkv"},' \
                    '{"key":"ssp","value":"1301_ssp"},' \
                    '{"key":"td","value":"1301_td"},' \
                    '{"key":"ch","value":"1301_ch"},' \
                    '{"key":"nttp","value":"1301_nttp"},' \
                    '{"key":"app_sid","value":"713_app_sid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":4,
            "passport":987654421,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C444A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"entity_id": 1, "user_id": 11, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 1, "bid_type": 1},
                {"entity_id": 2, "user_id": 22, "plan_id": 2, "unit_id": 2, "winfo_id": 2,
                    "idea_id": 2, "bid": 30, "bid_type": 1},
		        {"entity_id": 3, "user_id": 33, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 4, "bid_type": 3, "ocpc_level":1},
                {"entity_id": 4, "user_id": 44, "plan_id": 4, "unit_id": 4, "winfo_id": 4,
                "idea_id": 4, "bid": 2, "bid_type": 3, "ocpc_level":2,
                "ocpc_bid":15000, "roi_q_value":10000,},
                {"entity_id": 5, "user_id": 55, "plan_id": 5, "unit_id": 5, "winfo_id": 5,
                "idea_id": 5, "bid": 1, "bid_type": 3, "ocpc_level":2,
                "ocpc_bid":15000, "roi_q_value":10000,}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "recall_advs_from_minbid_filter src_id[1301] adv[4] for bid[2] < minbid[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv_list->size[1] minbid_flt_advlist.size[4] recall_advs_min_thr[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "recall ideaid[3] bid[4] minbid[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "recall ideaid[4] bid[2] minbid[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "recall ideaid[5] bid[1] minbid[1]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "advlist->size[4] recall_advs_min_thr[3]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "minbid_filter ideaid[1] bid[1] minbid[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def test_recall_once(self):
        """test_recall_once"""
        # minbid 设置
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.is_set_minbid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.minbid", 2)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=data_prepare]."\
                "plugin_desc[plugin_name=set_status]."\
                "plugin_params.bid_ratio", 1.0)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",\
                "gid_conf[gid=44].stra_desc[name=filter]."\
                "plugin_desc[plugin_name=thr_filter]."\
                "plugin_params.recall_once", 3)

        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=44].stra_desc[name=truncate].plugin_desc[plugin_name=cache_and_filter_advs].alive", 1)

        confdict = {
            "DYNC_recall_adv_set_bid_as_minbid": "1",
            "DYNC_recall_from_minbid_filter_not_cache": "1"
            }

        self.t.feedas.setConfsValue("switches", **confdict)

        general_trans_data = '{"data_type":"feedas",' \
                '"trans_info_list":[{"key":"refresh_state","value":"2"}, ' \
                '{"key":"refresh_count","value":"5"},' \
                '{"key":"app_sid", "value":"test_appsid"},' \
                '{"key":"device_id", "value":"idfa_test_123" },'\
                '{"key":"tu", "value":"test_tu"}, {"key": "fenrun_1301", "value_list":[' \
                    '{"key":"wi","value":"1301_wi"},' \
                    '{"key":"fn","value":"1301_fn"},' \
                    '{"key":"ctk","value":"1301_ctk"},' \
                    '{"key":"tu","value":"713_tu_2"},' \
                    '{"key":"adclass", "value":"1301_adclass"},' \
                    '{"key":"tm","value":"1301_tm"},' \
                    '{"key":"acid","value":"1301_acid"},' \
                    '{"key":"sdk_v","value":"1301_sdkv"},' \
                    '{"key":"ssp","value":"1301_ssp"},' \
                    '{"key":"td","value":"1301_td"},' \
                    '{"key":"ch","value":"1301_ch"},' \
                    '{"key":"nttp","value":"1301_nttp"},' \
                    '{"key":"app_sid","value":"713_app_sid"}]}]}'
        confdict = {
            "src_num":1,
            "src_id_0":1301,
            "req_num_0":4,
            "passport":987654421,
            "refer":"https://xianzhao.refer",
            "baidu_id":"9EE5CDEAA29D10B31F940C444A447B9D",
            "general_trans_data":general_trans_data,
            "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;" \
                    "wnettype:2;ua:hewu_ua_11;" \
                    "wosid:1;wbwsver:IE_explorer;wosver:windows;wbwsid:800;" \
                    "wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        # set feedbs stub
        feedbsdata = FeedAsFeedProxyStubData()
        update = [{"entity_id": 1, "user_id": 11, "plan_id": 1, "unit_id": 1, "winfo_id": 1,
                "idea_id": 1, "bid": 4, "bid_type": 1},
                {"entity_id": 2, "user_id": 22, "plan_id": 2, "unit_id": 2, "winfo_id": 2,
                    "idea_id": 2, "bid": 1, "bid_type": 1},
		        {"entity_id": 3, "user_id": 33, "plan_id": 3, "unit_id": 3, "winfo_id": 3,
                "idea_id": 3, "bid": 2, "bid_type": 3, "ocpc_level":1},
                {"entity_id": 4, "user_id": 44, "plan_id": 4, "unit_id": 4, "winfo_id": 4,
                "idea_id": 4, "bid": 2, "bid_type": 3, "ocpc_level":2,
                "ocpc_bid":15000, "roi_q_value":10000,},
                {"entity_id": 5, "user_id": 55, "plan_id": 5, "unit_id": 5, "winfo_id": 5,
                "idea_id": 5, "bid": 1, "bid_type": 3, "ocpc_level":2,
                "ocpc_bid":15000, "roi_q_value":10000,}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "minbid[4], ocpc_minbid[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "ideaid[1] set bid[4] as minbid"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "recall ideaid[1] bid[4] minbid[4]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "recall ideaid[4] bid[2] minbid[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "recall once, advlist->size[2]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "minbid_filter ideaid[2] bid[1] minbid[30]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "adv[4] is recall from minbid filter, skip into cache"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
