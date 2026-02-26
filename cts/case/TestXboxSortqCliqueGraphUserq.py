#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: wyb
@copyright: Baidu Inc
@date: 2024.06
"""
from lib.feedasmodule.feedas_import import *
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
import time
import random

class TestXboxCenterModule(FeedAsCase):
    """
    XboxCenter module
    """
    OWNER = ""
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []

    def setUp(self):
        """公用配置等可在这里写"""
        self.t.feedas.setGflag("enable_feed_user_xbox_center", "yes")
        self.t.feedas.setGflag("enable_feeduserq")
        self.t.feedas.setGflag("use_user_embedding")
        
        confdict = {
                 "DYNC_ums_srcids":"1",
                 "DYNC_add_user_xbox_center": "1",
                 "DYNC_enable_clique_graph_user_vec_from_xbox":"1",
                 "DYNC_enable_clique_graph_scene_vec_from_xbox":"1",
                 "DYNC_enable_clique_graph_user_vec_size_to_notice":"1",
                 "DYNC_add_adplus_trans_info":"1",
                 "DYNC_enable_besannq": "1",
                 "DYNC_add_bes_related_field": "1",

                "DYNC_url_willcard_original_oaid": 1,
                "DYNC_url_wildcard_oaid": 1,
                "DYNC_enable_uas": 1,
                "DYNC_uas_bes_oaid": 1,
                "DYNC_enable_bes_device_id_info": 1,
                "DYNC_enable_clique_graph_use_new_devid": 1,
                "DYNC_enable_clique_graph_use_similar_users": 1,
                "DYNC_enable_device_id_ori_type": 1,
                "DYNC_enable_clique_graph_queryq": 1,
                }
        self.t.feedas.setConfsValue("switches", **confdict)
        self.t.feedas.ModifyConfByCfmod("src_info", \
                "src_infos[src_id=1288].product_type", \
                "5")
        self.t.feedas.ModifyConfByCfmod("global_params", "sortq_clique_graph_user_vec_srcids", "1288,1301,1501")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_user_vec_xbox_key_list", 
            "{imei},{imei_md5},{oaid},{oaid_md5},{mob_cuid},{idfa},{idfa_md5},[oaid_first]," \
            "{ctm},{cmtu},{scene},{scene_clk},{scene_conv},{scene_deepconv},{cuid},{caid},{caid_md5}")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besannq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besscvrannq].enabled", 1) 
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
        self.t.tester.setQuery('cgquery')

        self.xboxDataList = []
        for xid in range(0, 5):
            random.seed(xid)
            xboxData = {
                "status":"0",
                "result_status":"0",
                "result": {"user_vector": [random.uniform(0, 1) for i in range(128)],
                            "similar_users":["similar_%d" % i for i in range(xid)], 
                            "user_tags":[i + 10000 * (xid + 1) for i in range(xid + 1)], 
                            "user_labels":["label_%d" % i for i in range(xid + 2)], 
                            "user_profiles":[i + 100000 * (xid + i) for i in range(xid + 3)]
                        }
            }
            self.xboxDataList.append(xboxData)
        # print [(idx, xboxData["result"]["user_vector"][0]) for idx, xboxData in enumerate(self.xboxDataList)]

    def testCliqueGraphUservec_Android(self):
        """测试xbox clique graph uservec"""
        self.t.feedas.ModifyConfByCfmod("global_params", "sortq_clique_graph_user_vec_xbox_tag", "A")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clique_graph_user_vec_to_bes_ann_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sortq_clique_graph_user_vec_from_xbox", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sortq_clique_graph_use_new_devid", 0)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sortq_clique_graph_use_old_devid", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "sortq_clique_graph_user_vec_xbox_key_list", 
            "{imei},{imei_md5},{oaid},{oaid_md5},{mob_cuid},{idfa},{idfa_md5},[oaid_first]," \
            "{ctm},{cmtu},{scene},{scene_clk},{scene_conv},{scene_deepconv},{cuid},{caid},{caid_md5}," \
            "{cptm},{cpt},{cp},{scene_cpt}")

        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "flow_type": 1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"dc_cuid\",\"value\":\"cuid_123\"},"
                "{\"key\":\"os_id\",\"value\":\"2\"},"
                "{\"key\":\"wosid\",\"value\":\"2\"},"
                "{\"key\":\"device_id\",\"value\":\"imei_123\"},"
                "{\"key\":\"imei_md5\",\"value\":\"imei_md5_123\"},"
                "{\"key\":\"oaid_v\",\"value\":\"oaid_123\"},"
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"passport_user_id_ums\",\"value\":\"987654321\"},"
                "{\"key\":\"dev_tp\",\"value\":\"test_bes_brand\"},"
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"dc_req_pkg\", \"value\":\"test_media_apk_name\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"wi\", \"value\":\"1251_wi\"}," \
                    "{\"key\":\"fn\", \"value\":\"1251_fn\"}," \
                    "{\"key\":\"ctk\", \"value\":\"1251_ctk\"}," \
                    "{\"key\":\"tu\", \"value\":\"6141075\"}," \
                    "{\"key\":\"tm\", \"value\":\"1251_tm\"}," \
                    "{\"key\":\"acid\", \"value\":\"1251_acid\"}," \
                    "{\"key\":\"sdk_v\", \"value\":\"1251_sdkv\"}," \
                    "{\"key\":\"ssp\", \"value\":\"1251_ssp\"}," \
                    "{\"key\":\"td\", \"value\":\"1251_td\"}," \
                    "{\"key\":\"ch\", \"value\":\"1251_ch\"}," \
                    "{\"key\":\"nttp\", \"value\":\"1251_nttp\"}," \
                    "{\"key\":\"app_sid\", \"value\":\"1251_appsid\"}"
                    "]}"
            "]}",
            "req_print":"wuid:wiaui_1309841333_7833;wosid:2;wosver:windows;wbwsid:800;"\
                    "wpt:2;cuid:cuid_A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        mapperdata = FeedAsXboxStubData()
        xboxInfo = self.xboxDataList[0:16]
        mapperdata.setCliqueGraphUservec_MapperData(len(xboxInfo), xboxInfo)
        # print xboxInfo
        self.t.xboxstub.setMapper(mapperdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str_list = [
            "sortq_clique_graph_user_vec user_xbox_center, register_request table_name:clique_graph_uservec",
            "sortq_clique_graph_user_vec clique_graph_user_vec_xbox_tag[___A]",
            "sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest " \
                "key oaid_md5 is : fbfe32f5143115b90241544500544cc4___A.",
            "sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key oaid is : oaid_123___A.",
            "sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest " \
                "key imei_md5 is : d1ce3806f32dd1a989b3f79152c55bfd___A.",
            "sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key imei is : imei_123___A.",
            "sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest " \
                "key mob_cuid is : cuid_A377367517B4C7570DE8A5B1EB191DD2___A.",
            "sortq_clique_graph_user_vec xbox CliqueGraphUserVecParllelRequest add key_size[5]",
            "sortq_clique_graph_user_vec parse, xbox CliqueGraphUserVecParllelRequest key_size[5]",
            "sortq_clique_graph_user_vec parse, xbox user_vector length [128]",
            "sortq_clique_graph_user_vec xbox response[user_vector: 0.844421864",
            "sortq_clique_graph_user_vec user vector[0]: [0.844422]",
            "sortq_clique_graph_user_vec user vector[1]: [0.757954]"
        ]
        for exp in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp))
            
        exp_str = "sortq_clique_graph_user_vec get clique_graph_uservec_128d feature[" \
            "0.844422|0.757954|0.420572|0.258917|0.511275|0.404934|0.783799|0.303313|0.476597|0.583382|" \
            "0.908113|0.504687|0.281838|0.755804|0.618369|0.250506|0.909746|0.982785|0.810217|0.902166|" \
            "0.310148|0.729832|0.898838|0.683984|0.472143|0.100701|0.434172|0.610887|0.913011|0.966606|" \
            "0.477010|0.865310|0.260492|0.805028|0.548699|0.014042|0.719705|0.398824|0.824845|0.668153|" \
            "0.001143|0.493578|0.867603|0.243911|0.325204|0.870471|0.191067|0.567511|0.238616|0.967540|" \
            "0.803179|0.447970|0.080446|0.320055|0.507941|0.932834|0.109058|0.551267|0.706561|0.547441|" \
            "0.814467|0.540284|0.963839|0.603186|0.587617|0.444989|0.596287|0.384901|0.575651|0.290330|" \
            "0.189391|0.186730|0.612773|0.656659|0.476531|0.089824|0.757604|0.876770|0.923381|0.842460|" \
            "0.898173|0.923082|0.540600|0.391296|0.705283|0.275634|0.811629|0.849486|0.895039|0.589801|" \
            "0.949765|0.579695|0.450563|0.660245|0.996258|0.916941|0.793325|0.082373|0.612783|0.486444|" \
            "0.630147|0.845078|0.243036|0.731489|0.117134|0.220461|0.794583|0.332536|0.815913|0.100608|" \
            "0.146358|0.697671|0.045234|0.573866|0.910016|0.534198|0.680589|0.026697|0.635000|0.606338|" \
            "0.575953|0.391209|0.370140|0.980517|0.036392|0.021637|0.961031|0.184972]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

    def testCliqueGraphUservec_IOS(self):
        """测试xbox clique graph uservec"""
        
        self.t.feedas.ModifyConfByCfmod("global_params", "sortq_clique_graph_user_vec_xbox_tag", "A")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clique_graph_user_vec_to_bes_ann_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sortq_clique_graph_user_vec_from_xbox", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sortq_clique_graph_use_new_devid", 0)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sortq_clique_graph_use_old_devid", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "sortq_clique_graph_user_vec_xbox_key_list", 
            "{imei},{imei_md5},{oaid},{oaid_md5},{mob_cuid},{idfa},{idfa_md5},[oaid_first]," \
            "{ctm},{cmtu},{scene},{scene_clk},{scene_conv},{scene_deepconv},{cuid},{caid},{caid_md5}," \
            "{cptm},{cpt},{cp},{scene_cpt}")
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "flow_type": 1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"409B37FD-0000-AAAA-CCCC-FD42CFAADF72", "type":1, "crypto":1, "source":1, "ori_type":5},' # device_id
                '{"id":"409B37FD-0000-AAAA-CCCC-FD42CFAADF72", "type":5, "crypto":1, "source":2},' # idfa
                '{"id":"409B37FD-3F49-4A7B-AA00-AABBCC00DDEE", "type":6, "crypto":1, "source":2},'  # caid
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"dc_cuid\",\"value\":\"cuid_123\"},"
                "{\"key\":\"os_id\",\"value\":\"1\"},"
                "{\"key\":\"wosid\",\"value\":\"2\"},"
                "{\"key\":\"device_id\",\"value\":\"idfa_123\"},"
                "{\"key\":\"imei_md5\",\"value\":\"imei_md5_123\"},"
                "{\"key\":\"oaid_v\",\"value\":\"oaid_123\"},"
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"passport_user_id_ums\",\"value\":\"987654321\"},"
                "{\"key\":\"dev_tp\",\"value\":\"test_bes_brand\"},"
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"wi\", \"value\":\"1251_wi\"}," \
                    "{\"key\":\"fn\", \"value\":\"1251_fn\"}," \
                    "{\"key\":\"ctk\", \"value\":\"1251_ctk\"}," \
                    "{\"key\":\"tu\", \"value\":\"6141075\"}," \
                    "{\"key\":\"tm\", \"value\":\"1251_tm\"}," \
                    "{\"key\":\"acid\", \"value\":\"1251_acid\"}," \
                    "{\"key\":\"sdk_v\", \"value\":\"1251_sdkv\"}," \
                    "{\"key\":\"ssp\", \"value\":\"1251_ssp\"}," \
                    "{\"key\":\"td\", \"value\":\"1251_td\"}," \
                    "{\"key\":\"ch\", \"value\":\"1251_ch\"}," \
                    "{\"key\":\"nttp\", \"value\":\"1251_nttp\"}," \
                    "{\"key\":\"app_sid\", \"value\":\"1251_appsid\"}"
                    "]}"
            "]}",
            "req_print":"wuid:wiaui_1309841333_7833;wosid:1;wosver:windows;wbwsid:800;"\
                    "wpt:2;cuid:cuid_A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        mapperdata = FeedAsXboxStubData()
        xboxInfo = self.xboxDataList[0:12]
        mapperdata.setCliqueGraphUservec_MapperData(len(xboxInfo), xboxInfo)
        # print xboxInfo
        self.t.xboxstub.setMapper(mapperdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str_list = [
            "sortq_clique_graph_user_vec user_xbox_center, register_request table_name:clique_graph_uservec",
            "sortq_clique_graph_user_vec clique_graph_user_vec_xbox_tag[___A]",
            "sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key idfa is : idfa_123___A.",
            "sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key idfa_md5" \
                " is : 1cbc4046282ee030e74052b5409d846d___A.",
            "sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key mob_cuid " \
                "is : cuid_A377367517B4C7570DE8A5B1EB191DD2___A."
        ]
        for exp in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp))
    

    def testCliqueGraphUservec_Android_v2(self):
        """测试xbox clique graph uservec"""
        self.t.feedas.ModifyConfByCfmod("global_params", "sortq_clique_graph_user_vec_xbox_tag", "A")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clique_graph_user_vec_to_bes_ann_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sortq_clique_graph_user_vec_from_xbox", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sortq_clique_graph_use_new_devid", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sortq_clique_graph_use_old_devid", 0)
        self.t.feedas.ModifyConfByCfmod("global_params", "sortq_clique_graph_user_vec_xbox_key_list", 
            "{imei},{imei_md5},{oaid},{oaid_md5},{mob_cuid},{idfa},{idfa_md5},[oaid_first]," \
            "{ctm},{cmtu},{scene},{scene_clk},{scene_conv},{scene_deepconv},{cuid},{caid},{caid_md5}," \
            "{cptm},{cpt},{cp},{scene_cpt}")

        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "flow_type": 1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"dc_cuid\",\"value\":\"cuid_123\"},"
                "{\"key\":\"os_id\",\"value\":\"2\"},"
                "{\"key\":\"wosid\",\"value\":\"2\"},"
                "{\"key\":\"device_id\",\"value\":\"imei_123\"},"
                "{\"key\":\"imei_md5\",\"value\":\"imei_md5_123\"},"
                "{\"key\":\"oaid_v\",\"value\":\"oaid_123\"},"
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"passport_user_id_ums\",\"value\":\"987654321\"},"
                "{\"key\":\"dev_tp\",\"value\":\"test_bes_brand\"},"
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"dc_req_pkg\", \"value\":\"test_media_apk_name\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"wi\", \"value\":\"1251_wi\"}," \
                    "{\"key\":\"fn\", \"value\":\"1251_fn\"}," \
                    "{\"key\":\"ctk\", \"value\":\"1251_ctk\"}," \
                    "{\"key\":\"tu\", \"value\":\"6141075\"}," \
                    "{\"key\":\"tm\", \"value\":\"1251_tm\"}," \
                    "{\"key\":\"acid\", \"value\":\"1251_acid\"}," \
                    "{\"key\":\"sdk_v\", \"value\":\"1251_sdkv\"}," \
                    "{\"key\":\"ssp\", \"value\":\"1251_ssp\"}," \
                    "{\"key\":\"td\", \"value\":\"1251_td\"}," \
                    "{\"key\":\"ch\", \"value\":\"1251_ch\"}," \
                    "{\"key\":\"nttp\", \"value\":\"1251_nttp\"}," \
                    "{\"key\":\"app_sid\", \"value\":\"1251_appsid\"}"
                    "]}"
            "]}",
            "req_print":"wuid:wiaui_1309841333_7833;wosid:2;wosver:windows;wbwsid:800;"\
                    "wpt:2;cuid:cuid_A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        mapperdata = FeedAsXboxStubData()
        xboxInfo = self.xboxDataList[0:16]
        mapperdata.setCliqueGraphUservec_MapperData(len(xboxInfo), xboxInfo)
        # print xboxInfo
        self.t.xboxstub.setMapper(mapperdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()
        exp_str_list = [
            "sortq_clique_graph_user_vec user_xbox_center, register_request table_name:clique_graph_uservec",
            "sortq_clique_graph_user_vec clique_graph_user_vec_xbox_tag[___A]",
            "sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key " \
                "oaid_md5 is : e11e2bb7d14d65f6de891a9ef6ce4597___A.",
            "sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key " \
                "oaid is : 8a1234cc-abcd-efgh-b913-cc33dd77c5d5___A.",
            "sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key " \
                "imei_md5 is : b4447b7de76e3308a244d558a802ca07___A.",
            "sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key " \
                "imei is : 898013050989898___A.",
            "sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key " \
                "cuid is : A377367517B4C7570DE8A5B1EB191DD2___A.",
            "sortq_clique_graph_user_vec xbox CliqueGraphUserVecParllelRequest add key_size[5]"
        ]
        for exp in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp))


    def testCliqueGraphUservec_IOS_v2(self):
        """测试xbox clique graph uservec"""
        
        self.t.feedas.ModifyConfByCfmod("global_params", "sortq_clique_graph_user_vec_xbox_tag", "A")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clique_graph_user_vec_to_bes_ann_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sortq_clique_graph_user_vec_from_xbox", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sortq_clique_graph_use_new_devid", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_sortq_clique_graph_use_old_devid", 0)
        self.t.feedas.ModifyConfByCfmod("global_params", "sortq_clique_graph_user_vec_xbox_key_list", 
            "{imei},{imei_md5},{oaid},{oaid_md5},{mob_cuid},{idfa},{idfa_md5},[oaid_first]," \
            "{ctm},{cmtu},{scene},{scene_clk},{scene_conv},{scene_deepconv},{cuid},{caid},{caid_md5}," \
            "{cptm},{cpt},{cp},{scene_cpt}")
        confdict = {
            "src_num": 1,
            "src_id_0": 1288,
            "req_num_0": 3,
            "flow_type": 1,
            "passport":987654321,
            "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
            "bes_device_id_list":
                '[{"id":"409B37FD-0000-AAAA-CCCC-FD42CFAADF72", "type":1, "crypto":1, "source":1, "ori_type":5},' # device_id
                '{"id":"409B37FD-0000-AAAA-CCCC-FD42CFAADF72", "type":5, "crypto":1, "source":2},' # idfa
                '{"id":"409B37FD-3F49-4A7B-AA00-AABBCC00DDEE", "type":6, "crypto":1, "source":2},'  # caid
                '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}]',  # cuid
            "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"dc_cuid\",\"value\":\"cuid_123\"},"
                "{\"key\":\"os_id\",\"value\":\"1\"},"
                "{\"key\":\"wosid\",\"value\":\"2\"},"
                "{\"key\":\"device_id\",\"value\":\"idfa_123\"},"
                "{\"key\":\"imei_md5\",\"value\":\"imei_md5_123\"},"
                "{\"key\":\"oaid_v\",\"value\":\"oaid_123\"},"
                "{\"key\":\"forum_id\",\"value\":\"3243258759843\"},"
                "{\"key\":\"forum_name\",\"value\":\"test1\"},"
                "{\"key\":\"forum_dir\",\"value\":\"test2\"},"
                "{\"key\":\"forum_second_dir\",\"value\":\"test21\"},"
                "{\"key\":\"page_name\", \"value\":\"FRS\"},"
                "{\"key\":\"thread_title\",\"value\":\"test4\"},"
                "{\"key\":\"forum_idfa\",\"value\":\"test5\"},"
                "{\"key\":\"passport_user_id_ums\",\"value\":\"987654321\"},"
                "{\"key\":\"dev_tp\",\"value\":\"test_bes_brand\"},"
                "{\"key\":\"tu\", \"value\":\"test_tu\"},"
                "{\"key\":\"fenrun_1288\",\"value_list\":["
                    "{\"key\":\"wi\", \"value\":\"1251_wi\"}," \
                    "{\"key\":\"fn\", \"value\":\"1251_fn\"}," \
                    "{\"key\":\"ctk\", \"value\":\"1251_ctk\"}," \
                    "{\"key\":\"tu\", \"value\":\"6141075\"}," \
                    "{\"key\":\"tm\", \"value\":\"1251_tm\"}," \
                    "{\"key\":\"acid\", \"value\":\"1251_acid\"}," \
                    "{\"key\":\"sdk_v\", \"value\":\"1251_sdkv\"}," \
                    "{\"key\":\"ssp\", \"value\":\"1251_ssp\"}," \
                    "{\"key\":\"td\", \"value\":\"1251_td\"}," \
                    "{\"key\":\"ch\", \"value\":\"1251_ch\"}," \
                    "{\"key\":\"nttp\", \"value\":\"1251_nttp\"}," \
                    "{\"key\":\"app_sid\", \"value\":\"1251_appsid\"}"
                    "]}"
            "]}",
            "req_print":"wuid:wiaui_1309841333_7833;wosid:1;wosver:windows;wbwsid:800;"\
                    "wpt:2;cuid:cuid_A377367517B4C7570DE8A5B1EB191DD2"
        }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        mapperdata = FeedAsXboxStubData()
        xboxInfo = self.xboxDataList[0:12]
        mapperdata.setCliqueGraphUservec_MapperData(len(xboxInfo), xboxInfo)
        # print xboxInfo
        self.t.xboxstub.setMapper(mapperdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str_list = [
            "sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key " \
                "idfa_md5 is : bf04834c21a99431ec2bf17a204a8165___A.",
            "sortq_clique_graph_user_vec CliqueGraphUserVecParllelRequest key " \
                "idfa is : 409B37FD-0000-AAAA-CCCC-FD42CFAADF72___A."
        ]
        for exp in exp_str_list:
            AssertTrue(self.t.checker.checkWfLogfromStr(exp))
