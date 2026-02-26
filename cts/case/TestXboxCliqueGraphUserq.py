#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: zhijun
@copyright: Baidu Inc
@date: 2022.07.01
"""
from lib.feedasmodule.feedas_import import *
from lib.feedasmodule.feedas_xboxstub import FeedAsXboxStubData
import time
import random

class TestXboxCenterModule(FeedAsCase):
    """
    XboxCenter module
    """
    OWNER = "zhijun"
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
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_user_vec_srcids", "1288,1301,1501")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_user_vec_xbox_tag", "")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_userkey_random_size", "16")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_user_vec_xbox_key_list", 
            "{imei},{imei_md5},{oaid},{oaid_md5},{mob_cuid},{idfa},{idfa_md5},[oaid_first]," \
            "{ctm},{cmtu},{scene},{scene_clk},{scene_conv},{scene_deepconv},{cuid},{caid},{caid_md5}")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_shangdian_queryq_tu_list", 
            "b796c8553e,6141075,19e08f6c9")
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_query_cliquetype_name", "fcqry")
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besannq].enabled", 1)
        self.t.feedas.ModifyConfByCfmod("new_predictor_models",
            "new_predict_phases[phase_name=user_embedding_phase].models[model_name=besscvrannq].enabled", 1) 
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_gst_predictor", 1)
        self.t.tester.setQuery('cgquery')

        self.xboxDataList = []
        for xid in range(0, 20):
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
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_user_vec_xbox_tag", "A")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clique_graph_user_vec_to_bes_ann_info", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_enable_clique_graph_attn_xbox_key", 1)
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_user_vec_xbox_key_list", 
            "{imei},{imei_md5},{oaid},{oaid_md5},{mob_cuid},{idfa},{idfa_md5},[oaid_first]," \
            "{ctm},{cmtu},{scene},{scene_clk},{scene_conv},{scene_deepconv},{cuid},{caid},{caid_md5}," \
            "{cptm},{cpt},{cp},{scene_cpt},{scenek_cpt}")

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
        xboxInfo.insert(15, self.xboxDataList[16]) # scenek_cpt
        mapperdata.setCliqueGraphUservec_MapperData(len(xboxInfo), xboxInfo)
        # print xboxInfo
        self.t.xboxstub.setMapper(mapperdata)
        self.t.feedas.restart()
        self.t.tester.sendReq()

        # 注册xbox请求
        exp_str = "user_xbox_center, register_request table_name:clique_graph_uservec"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 填写key
        exp_str = "CliqueGraphUserVecParllelRequest key imei_md5 is : b4447b7de76e3308a244d558a802ca07___A."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key imei is : 898013050989898___A."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key oaid_md5 is : e11e2bb7d14d65f6de891a9ef6ce4597___A."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key oaid is : 8a1234cc-abcd-efgh-b913-cc33dd77c5d5___A."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key cuid is : A377367517B4C7570DE8A5B1EB191DD2___A."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "CliqueGraphUserVecParllelRequest key cmatch_pkgname_tu_model is : " \
            "cptm:700:test_media_apk_name:6141075:test_bes_brand___A."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key cmatch_pkgname_tu is : " \
            "cpt\d*:700:test_media_apk_name:6141075___A"
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key cmatch_pkgname is : cp\d*:700:test_media_apk_name___A."
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key cmatch_tu_model is : ctm:700_6141075_test_bes_brand___A."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key cmatch_tu is : cm_tu\d*:700_6141075___A."
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key scene is : scene\d*:700_6141075___A."
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key scene_clk is : scene_clk\d*:700_6141075___A."
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key scene_conv is : scene_conv\d*:700_6141075___A."
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key scene_deepconv is : scene_deepconv\d*:700_6141075___A."
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key scene_cmatch_pkgname_tu is : " \
            "scene_cpt\d*:700:test_media_apk_name:6141075___A"
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key is : fcqry:cgquery___A."
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        # 解析xbox返回结果 uservec
        exp_str = "user vector[0]: [0.844422]"                          # res0[0] 0.8444218515250481    imei_md5
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user vector[0]: [0.134364]"                          # res1[0] 0.13436424411240122   imei
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user vector[0]: [0.956034]"                          # res2[0] 0.9560342718892494    oaid_md5
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user vector[0]: [0.237965]"                          # res3[0] 0.23796462709189137   oaid
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user vector[0]: [0.236048]"                          # res4[0] 0.23604808973743452   cuid
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user vector[0]: [0.622902]"                          # res5[0] 0.6229016948897019    cptm
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user vector[0]: [0.793340]"                          # res6[0] 0.793340083761663     cpt
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user vector[0]: [0.323833]"                          # res7[0] 0.32383276483316237   cp
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user vector[0]: [0.226706]"                          # res8[0] 0.2267058593810488    ctm
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user vector[0]: [0.463007]"                          # res9[0] 0.46300735781502145   cmtu
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # 解析xbox返回结果 scenevec
        exp_str = "res vector[0], scene[scene]: [0.571403]"             # res10[0] 0.571403   scene
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "res vector[0], scene[scene_clk]: [0.452380]"         # res11[0] 0.452380   scene_clk
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "res vector[0], scene[scene_conv]: [0.474571]"        # res12[0] 0.474571   scene_clk
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "res vector[0], scene[scene_deepconv]: [0.259008]"    # res13[0] 0.259008   scene_conv
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "res vector[0], scene[scene_cpt]: [0.106829]"         # res14[0] 0.106829   scene_cpt
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "res vector[0], scene[scenek_cpt]: [0.361523]"        # res15[0] 0.106829   scenek_cpt
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "res vector[0], scene[queryq]: [0.965242]"            # res16[0] 0.965242   queryq
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # 解析xbox返回结果 profiles
        exp_str = 'clique_graph_user_info[user_tags: 10000 user_labels: "label_0" user_labels: "label_1" '\
                'user_profiles: 0 user_profiles: 100001 user_profiles: 200002]'
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 下发给adplus
        # exp_str = "size of clique graph user vector for adplus is [128]"
        # AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        # exp_str = "clique graph user vector for adplus is.*\(0, 0.844422\)"
        # AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        # 测试通过通用字段下发
        exp_str = "size of clique graph user vector for adplus in bes_ann_res is [128]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "clique graph user vector for adplus in bes_ann_res is.*\(0, 0.844422\)"
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))
        exp_str = "user_and_scene qname[clique_graph_scenevec] user_and_scene_vec[0]=1.415824, " \
            "scenevec0[0]=0.571403" # 0.844422 + 0.571403 = 1.415824
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user_and_scene qname[clique_graph_scenevec_clk] user_and_scene_vec[0]=1.415824, " \
            "scenevec0[0]=0.571403" # 0.844422 + 0.571403 = 1.415824
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user_and_scene qname[clique_graph_scenevec_clk] user_and_scene_vec[0]=1.868204, " \
            "scenevec1[0]=0.452380" # 0.844422 + 0.571403 + 0.452380 = 1.868204
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user_and_scene qname[clique_graph_scenevec_conv] user_and_scene_vec[0]=1.890395, " \
            "scenevec1[0]=0.474571" # 0.844422 + 0.571403 + 0.474571 = 1.890395
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user_and_scene qname[clique_graph_scenevec_deepconv] user_and_scene_vec[0]=1.674833, " \
            "scenevec1[0]=0.259008" # 0.844422 + 0.571403 + 0.259008 = 1.674833
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user_and_scene qname[clique_graph_scenevec_cpt] user_and_scene_vec[0]=0.412106, " \
            "scenevec0[0]=0.106829" # 0.844422 * 0.361523 + 0.106829 = 0.951250
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "clique graph queryq for adplus in bes_ann_res is [bes_ann_q_name: \"clique_graph_queryq\" " \
            "user_vec { vec_len: 128 user_vector { idx: 0 weight: 0.965242147 }"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 传给观星
        exp_str = "get clique_graph_uservec_128d feature[" \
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
        self.t.feedas.ModifyConfByCfmod("global_params", "clique_graph_user_vec_xbox_tag", "A")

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

        # 注册xbox请求
        exp_str = "user_xbox_center, register_request table_name:clique_graph_uservec"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # ori_type
        exp_str = \
            '''device_id { id: "409B37FD-0000-AAAA-CCCC-FD42CFAADF72" id_md5: "bf04834c21a99431ec2bf17a204a8165" ''' \
            '''type: IDTYPE_IDFA crypto: IDCRYPTOTYPE_PLAIN source: IDSOURCE_UPSTREAM }'''
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 填写key
        exp_str = "CliqueGraphUserVecParllelRequest key idfa is : 409B37FD-0000-AAAA-CCCC-FD42CFAADF72___A."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key idfa_md5 is : bf04834c21a99431ec2bf17a204a8165___A."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key caid is : 409B37FD-3F49-4A7B-AA00-AABBCC00DDEE___A."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key caid_md5 is : 0d27bdbbb283f4f545d89ff260ff1f78___A."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key cuid is : A377367517B4C7570DE8A5B1EB191DD2___A."
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "CliqueGraphUserVecParllelRequest key is : fcqry:cgquery___A."
        AssertTrue(self.t.checker.checkWfLogfromRe(exp_str))

        # 解析xbox返回结果
        exp_str = "user vector[0]: [0.844422]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user vector[0]: [0.134364]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "user vector[0]: [0.956034]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 下发给adplus
        exp_str = "size of clique graph user vector for adplus is [128]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        exp_str = "(0, 0.844422)"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        # 传给观星
        exp_str = "get clique_graph_uservec_128d feature[" \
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
